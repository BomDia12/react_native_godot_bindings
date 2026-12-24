#include "rn_http_service.h"

#include "../godot_compat.h"
#include "../interop/rn_resource_path.h"
#include "rn_blob_service.h"
#include "rn_parsed_url.h"

#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/http_client.hpp>
#include <godot_cpp/classes/stream_peer_gzip.hpp>
#include <godot_cpp/classes/time.hpp>
#include <godot_cpp/classes/x509_certificate.hpp>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstring>

namespace {
// HTTPRequest's default.
constexpr int MAX_REDIRECTS = 8;
// How long the worker sleeps when no connection has anything to read or send. The sleep doubles
// until something arrives, so a fast server isn't kept waiting and a slow one costs little.
constexpr std::chrono::microseconds SHORTEST_SLEEP(50);
constexpr std::chrono::microseconds LONGEST_SLEEP(1000);
constexpr int DECOMPRESSION_BYTES = 64 * 1024;

RNError http_error(const String &p_message, const String &p_code = RNErrorCode::NATIVE) {
	return RNError::make(p_code, p_message, "HTTP");
}
String header_value(const PackedStringArray &p_headers, const String &p_name) {
	for (const auto &header : p_headers) {
		const int colon = header.find(":");
		if (colon >= 0 && header.substr(0, colon).to_lower() == p_name) {
			return header.substr(colon + 1).strip_edges();
		}
	}
	return String();
}
bool has_header(const PackedStringArray &p_headers, const String &p_name) {
	for (const auto &header : p_headers) {
		if (header.get_slice(":", 0).to_lower() == p_name) {
			return true;
		}
	}
	return false;
}
HTTPClient::Method method_of(const String &p_name) {
	for (int method = 0; method < HTTPClient::METHOD_MAX; ++method) {
		if (p_name == String(PackedStringArray({ "GET", "HEAD", "POST", "PUT", "DELETE", "OPTIONS", "TRACE", "CONNECT", "PATCH" })[method])) {
			return HTTPClient::Method(method);
		}
	}
	return HTTPClient::METHOD_MAX;
}
bool header_valid(const String &p_header) {
	const int colon = p_header.find(":");
	if (colon <= 0 || p_header.contains("\r") || p_header.contains("\n")) {
		return false;
	}
	const String name = p_header.substr(0, colon);
	for (int i = 0; i < name.length(); ++i) {
		const char32_t value = name[i];
		if (value <= 32 || value >= 127 || String("()<>@,;:\\[]?={}\"").contains(String::chr(value))) {
			return false;
		}
	}
	return true;
}
bool is_redirect(const RNHTTPResponse &p_response) {
	const int status = p_response.status;
	return (status == 301 || status == 302 || status == 303 || status == 307 || status == 308) && !header_value(p_response.headers, "location").is_empty();
}
PackedStringArray without_headers(const PackedStringArray &p_headers, const PackedStringArray &p_names) {
	PackedStringArray retained;
	for (const auto &header : p_headers) {
		if (!p_names.has(header.get_slice(":", 0).to_lower())) {
			retained.push_back(header);
		}
	}
	return retained;
}
} //namespace

// One request on the wire. It belongs to the worker until that hands it back finished; the main
// thread only cancels it.
struct RNHTTPService::Transfer {
	uint64_t request = 0;
	RNHTTPRequest spec;
	Ref<TLSOptions> tls_options;
	RNHTTPResponse response;
	// Its share of the buffer budget apart from the request body.
	uint64_t reserved = 0;
	std::atomic<bool> cancelled = false;

	// Takes the next step without waiting for the server. Returns whether the transfer has finished.
	bool step(bool &r_progressed);
	void disconnect();

private:
	Ref<HTTPClient> client;
	Ref<StreamPeerGZIP> decompressor;
	bool requested = false;
	bool answered = false;
	bool ends_with_connection = false;

	bool fail(const String &p_message, const String &p_code = RNErrorCode::NATIVE);
	bool connect();
	bool send();
	bool receive_headers();
	bool receive_body(bool &r_progressed);
	bool store(const PackedByteArray &p_bytes);
	bool exceeds_limit(uint64_t p_size) const { return !spec.tooling && p_size > spec.response_limit; }
};
bool RNHTTPService::Transfer::fail(const String &p_message, const String &p_code) {
	response.error = http_error(p_message, p_code);
	response.body = PackedByteArray();
	return true;
}
bool RNHTTPService::Transfer::step(bool &r_progressed) {
	if (client.is_null()) {
		r_progressed = true;
		return connect();
	}
	const HTTPClient::Status status = client->get_status();
	switch (status) {
		case HTTPClient::STATUS_RESOLVING:
		case HTTPClient::STATUS_CONNECTING:
		case HTTPClient::STATUS_REQUESTING:
			client->poll();
			r_progressed |= client->get_status() != status;
			return false;
		case HTTPClient::STATUS_CONNECTED:
			r_progressed = true;
			return requested ? receive_headers() : send();
		// Polling the client here would report a connection that the server closed after its last
		// bytes as an error, so this only reads.
		case HTTPClient::STATUS_BODY:
			return (!answered && receive_headers()) || receive_body(r_progressed);
		case HTTPClient::STATUS_CANT_RESOLVE:
			return fail("The HTTP host name could not be resolved");
		case HTTPClient::STATUS_CANT_CONNECT:
			return fail("The HTTP host could not be reached");
		case HTTPClient::STATUS_TLS_HANDSHAKE_ERROR:
			return fail("The TLS handshake failed");
		default:
			return fail("The HTTP connection was lost");
	}
}
void RNHTTPService::Transfer::disconnect() {
	client.unref();
	decompressor.unref();
}
bool RNHTTPService::Transfer::connect() {
	RNParsedURL url;
	RNParsedURL::parse(spec.url, url);
	client.instantiate();
	return client->connect_to_host(url.host, url.port, url.scheme == "https" ? tls_options : Ref<TLSOptions>()) != OK && fail("The HTTP host could not be reached");
}
bool RNHTTPService::Transfer::send() {
	RNParsedURL url;
	RNParsedURL::parse(spec.url, url);
	PackedStringArray headers = spec.headers;
	if (!has_header(headers, "accept-encoding")) {
		headers.push_back("Accept-Encoding: gzip, deflate");
	}
	requested = true;
	return client->request_raw(method_of(spec.method), url.path, headers, spec.body) != OK && fail("The HTTP request could not be sent");
}
bool RNHTTPService::Transfer::receive_headers() {
	if (!client->has_response()) {
		return fail("The HTTP response has no headers");
	}
	answered = true;
	response.status = client->get_response_code();
	response.headers = client->get_response_headers();
	const bool has_body = client->get_status() == HTTPClient::STATUS_BODY && spec.method != "HEAD" && response.status != 204 && response.status != 304;
	if (!has_body || is_redirect(response)) {
		return true;
	}
	const int64_t length = client->get_response_body_length();
	if (length < -1) {
		return fail("The HTTP response has an invalid length");
	}
	if (length > 0 && exceeds_limit(length)) {
		return fail("HTTP body exceeds configured limit", RNErrorCode::LIMIT);
	}
	ends_with_connection = length == -1 && !client->is_response_chunked();
	const String encoding = header_value(response.headers, "content-encoding").to_lower();
	if (encoding == "gzip" || encoding == "deflate") {
		decompressor.instantiate();
		decompressor->start_decompression(encoding == "deflate", DECOMPRESSION_BYTES);
	}
	return false;
}
bool RNHTTPService::Transfer::receive_body(bool &r_progressed) {
	const PackedByteArray bytes = client->read_response_body_chunk();
	r_progressed |= !bytes.is_empty();
	if (store(bytes)) {
		return true;
	}
	switch (client->get_status()) {
		case HTTPClient::STATUS_BODY:
			return false;
		case HTTPClient::STATUS_CONNECTED:
			return true;
		case HTTPClient::STATUS_DISCONNECTED:
			return ends_with_connection || fail("The HTTP connection closed before the response ended");
		default:
			return fail("The HTTP connection was lost");
	}
}
// Returns whether the transfer has failed. The limit bounds the decompressed size too, and every
// round is small, so a few compressed bytes can't expand into gigabytes first.
bool RNHTTPService::Transfer::store(const PackedByteArray &p_bytes) {
	if (decompressor.is_null()) {
		response.body.append_array(p_bytes);
		return exceeds_limit(response.body.size()) && fail("HTTP body exceeds configured limit", RNErrorCode::LIMIT);
	}
	for (int64_t offset = 0; offset < p_bytes.size();) {
		const Array written = decompressor->put_partial_data(p_bytes.slice(offset, offset + DECOMPRESSION_BYTES));
		if (int(written[0]) != OK) {
			return fail("The HTTP body could not be decompressed");
		}
		const int available = decompressor->get_available_bytes();
		// The compressed stream has ended, and what follows it isn't part of the body.
		if (int(written[1]) == 0 && available == 0) {
			return false;
		}
		offset += int(written[1]);
		response.body.append_array(Array(decompressor->get_partial_data(available))[1]);
		if (exceeds_limit(response.body.size())) {
			return fail("HTTP body exceeds configured limit", RNErrorCode::LIMIT);
		}
	}
	return false;
}
bool RNHTTPService::can_start_next() const {
	return !waiting.empty() && active < settings.max_active_requests && buffered + waiting.front()->spec.response_limit <= buffer_budget();
}
void RNHTTPService::run_worker() {
	std::vector<std::shared_ptr<Transfer>> transfers;
	std::chrono::microseconds sleep = SHORTEST_SLEEP;
	bool progressed = false;
	std::unique_lock lock(mutex);
	while (true) {
		const auto has_news = [this] { return closed || can_start_next(); };
		if (transfers.empty()) {
			worker_wake.wait(lock, has_news);
		} else if (!progressed) {
			worker_wake.wait_for(lock, sleep, has_news);
		}
		if (closed) {
			return;
		}
		while (can_start_next()) {
			const std::shared_ptr<Transfer> &transfer = transfers.emplace_back(std::move(waiting.front()));
			waiting.pop_front();
			transfer->reserved = transfer->spec.response_limit;
			buffered += transfer->reserved;
			++active;
			++started;
		}
		lock.unlock();
		sleep = progressed ? SHORTEST_SLEEP : std::min(sleep * 2, LONGEST_SLEEP);
		progressed = false;
		std::vector<std::shared_ptr<Transfer>> ended;
		for (auto it = transfers.begin(); it != transfers.end();) {
			if (!(*it)->cancelled && !(*it)->step(progressed)) {
				++it;
				continue;
			}
			(*it)->disconnect();
			ended.push_back(std::move(*it));
			it = transfers.erase(it);
		}
		lock.lock();
		for (std::shared_ptr<Transfer> &transfer : ended) {
			--active;
			buffered -= transfer->reserved;
			if (!transfer->cancelled) {
				transfer->reserved = transfer->spec.tooling ? 0 : transfer->response.body.size();
				buffered += transfer->reserved;
				finished.push_back(std::move(transfer));
			}
		}
	}
}

double RNHTTPService::now() {
	return double(Time::get_singleton()->get_ticks_usec()) / 1000;
}
RNHTTPService::RNHTTPService(const RNServiceSettings &p_settings) :
		settings(p_settings) {
	RNError error;
	if (!set_trust_resource(settings.trusted_certificates, error)) {
		ERR_PRINT(error.describe());
		set_trust_resource(String(), error);
	}
}
RNHTTPService::~RNHTTPService() {
	shutdown();
}
bool RNHTTPService::set_trust_resource(const String &p_path, RNError &r_error) {
	if (p_path.is_empty()) {
		tls_options = TLSOptions::client();
		return true;
	}
	String normalized;
	if (!rn_normalize_local_resource_path(p_path, normalized, r_error)) {
		return false;
	}
	Ref<X509Certificate> certificate = Ref<X509Certificate>(memnew(X509Certificate));
	if (certificate.is_null() || certificate->load(normalized) != OK) {
		r_error = http_error("TLS trust resource failed to load", RNErrorCode::VALIDATION);
		return false;
	}
	tls_options = TLSOptions::client(certificate);
	return true;
}
uint64_t RNHTTPService::submit(const RNHTTPRequest &p_request, std::function<void(RNHTTPResponse)> p_completion, RNError &r_error) {
	RNParsedURL url;
	if (closed) {
		r_error = http_error("HTTP service is closed");
		return 0;
	}
	if (!RNParsedURL::parse(p_request.url, url) || (url.scheme != "http" && url.scheme != "https") || method_of(p_request.method) == HTTPClient::METHOD_MAX || !std::isfinite(p_request.timeout_ms) || p_request.timeout_ms < 0) {
		r_error = http_error("Invalid HTTP URL, method or timeout", RNErrorCode::VALIDATION);
		return 0;
	}
	for (const auto &header : p_request.headers) {
		if (!header_valid(header)) {
			r_error = http_error("Invalid HTTP header", RNErrorCode::VALIDATION);
			return 0;
		}
	}
	const uint64_t body_size = p_request.body.size();
	const uint64_t max_body = settings.max_body_bytes;
	const uint64_t requested_limit = p_request.response_limit ? std::min(p_request.response_limit, max_body) : max_body;
	Request request;
	request.spec = p_request;
	request.spec.response_limit = p_request.tooling ? 0 : requested_limit;
	request.deadline = p_request.timeout_ms > 0 ? now() + p_request.timeout_ms : 0;
	request.completion = std::move(p_completion);
	if (body_size + request.spec.response_limit > buffer_budget()) {
		r_error = http_error("Upload and response reservation exceed the buffer ceiling", RNErrorCode::LIMIT);
		return 0;
	}
	const uint64_t id = next_id++;
	request.transfer = make_transfer(id, request.spec);
	{
		std::lock_guard lock(mutex);
		if (buffered + body_size > buffer_budget()) {
			r_error = http_error("HTTP upload budget exceeded", RNErrorCode::LIMIT);
			return 0;
		}
		buffered += body_size;
		waiting.push_back(request.transfer);
	}
	requests.emplace(id, std::move(request));
	if (!worker.joinable()) {
		worker = std::thread([this] { run_worker(); });
	}
	worker_wake.notify_one();
	return id;
}
std::shared_ptr<RNHTTPService::Transfer> RNHTTPService::make_transfer(uint64_t p_request, const RNHTTPRequest &p_spec) const {
	auto transfer = std::make_shared<Transfer>();
	transfer->request = p_request;
	transfer->spec = p_spec;
	transfer->tls_options = tls_options;
	return transfer;
}
void RNHTTPService::settle(uint64_t p_request, RNHTTPResponse p_response) {
	auto found = requests.find(p_request);
	if (found == requests.end()) {
		return;
	}
	auto callback = std::move(found->second.completion);
	{
		std::lock_guard lock(mutex);
		buffered -= found->second.spec.body.size();
	}
	worker_wake.notify_one();
	requests.erase(found);
	if (callback) {
		callback(std::move(p_response));
	}
}
// Takes a request out of the queue, or off the wire at the worker's next poll. Returns whether it was queued.
bool RNHTTPService::withdraw(const Request &p_request) {
	p_request.transfer->cancelled = true;
	std::lock_guard lock(mutex);
	const auto queued = std::find(waiting.begin(), waiting.end(), p_request.transfer);
	if (queued == waiting.end()) {
		return false;
	}
	waiting.erase(queued);
	return true;
}
bool RNHTTPService::cancel(uint64_t p_request) {
	auto found = requests.find(p_request);
	if (found == requests.end()) {
		return true;
	}
	found->second.cancelled = true;
	if (!withdraw(found->second)) {
		return false;
	}
	found->second.completion = nullptr;
	settle(p_request, RNHTTPResponse());
	return true;
}
void RNHTTPService::process_requests() {
	std::vector<std::shared_ptr<Transfer>> answered;
	{
		std::lock_guard lock(mutex);
		answered.swap(finished);
		for (const auto &transfer : answered) {
			buffered -= transfer->reserved;
		}
	}
	if (!answered.empty()) {
		worker_wake.notify_one();
	}
	for (const auto &transfer : answered) {
		if (!transfer->cancelled) {
			complete(transfer->request, std::move(transfer->response));
		}
	}
	std::vector<uint64_t> ended;
	for (const auto &[id, request] : requests) {
		if (request.cancelled || (request.deadline > 0 && now() >= request.deadline)) {
			ended.push_back(id);
		}
	}
	for (uint64_t id : ended) {
		auto found = requests.find(id);
		if (found == requests.end()) {
			continue;
		}
		RNHTTPResponse response;
		response.error = found->second.cancelled ? http_error("HTTP request cancelled", RNErrorCode::CANCELLED) : http_error("HTTP request timed out", "E_TIMEOUT");
		withdraw(found->second);
		settle(id, std::move(response));
	}
}
void RNHTTPService::complete(uint64_t p_request, RNHTTPResponse p_response) {
	auto found = requests.find(p_request);
	if (found == requests.end()) {
		return;
	}
	Request &request = found->second;
	p_response.url = request.spec.url;
	if (p_response.error.is_set() || !is_redirect(p_response) || !follow_redirect(p_request, request, p_response, p_response.error)) {
		settle(p_request, std::move(p_response));
	}
}
bool RNHTTPService::follow_redirect(uint64_t p_request, Request &r_request, const RNHTTPResponse &p_response, RNError &r_error) {
	RNHTTPRequest &spec = r_request.spec;
	String next;
	RNParsedURL old_url;
	RNParsedURL new_url;
	RNParsedURL::parse(spec.url, old_url);
	if (r_request.redirects >= MAX_REDIRECTS) {
		r_error = http_error("HTTP redirect limit exceeded");
		return false;
	}
	if (!RNParsedURL::resolve(spec.url, header_value(p_response.headers, "location"), next) || !RNParsedURL::parse(next, new_url) || (new_url.scheme != "http" && new_url.scheme != "https")) {
		r_error = http_error("Invalid redirect URL");
		return false;
	}
	if (old_url.origin() != new_url.origin()) {
		spec.headers = without_headers(spec.headers, { "authorization", "cookie", "proxy-authorization" });
	}
	const int status = p_response.status;
	uint64_t dropped = 0;
	if ((status == 303 && spec.method != "HEAD") || ((status == 301 || status == 302) && spec.method == "POST")) {
		spec.method = "GET";
		spec.headers = without_headers(spec.headers, { "content-type", "content-length" });
		dropped = spec.body.size();
		spec.body = PackedByteArray();
	}
	spec.url = next;
	++r_request.redirects;
	r_request.transfer = make_transfer(p_request, spec);
	{
		std::lock_guard lock(mutex);
		buffered -= dropped;
		waiting.push_front(r_request.transfer);
	}
	worker_wake.notify_one();
	return true;
}
void RNHTTPService::shutdown() {
	{
		std::lock_guard lock(mutex);
		if (closed) {
			return;
		}
		closed = true;
	}
	worker_wake.notify_one();
	if (worker.joinable()) {
		worker.join();
	}
	requests.clear();
	waiting.clear();
	finished.clear();
	buffered = 0;
	active = 0;
}
Dictionary RNHTTPService::stats() const {
	std::lock_guard lock(mutex);
	Dictionary value;
	value["active"] = active;
	value["queued"] = int(waiting.size());
	value["bufferedBytes"] = int64_t(buffered);
	value["started"] = int64_t(started);
	return value;
}

namespace {
class HTTPImageTransport : public RNImageTransport {
	std::weak_ptr<RNHTTPService> service;

public:
	explicit HTTPImageTransport(const std::shared_ptr<RNHTTPService> &p_service) :
			service(p_service) {}
	uint64_t start(const RNImageSource &p_source, uint64_t p_limit, std::function<void(RNImageTransportResponse)> p_completion) override {
		auto owner = service.lock();
		if (!owner) {
			RNImageTransportResponse response;
			response.error = http_error("Image transport closed");
			p_completion(std::move(response));
			return 0;
		}
		RNHTTPRequest request;
		request.url = p_source.uri;
		request.response_limit = p_limit;
		for (const Variant &key : p_source.headers.keys()) {
			request.headers.push_back(String(key) + ": " + String(p_source.headers[key]));
		}
		RNError error;
		const uint64_t id = owner->submit(request, [p_completion](RNHTTPResponse p_response) {RNImageTransportResponse response;response.bytes=p_response.body;response.error=p_response.error;if(!response.error.is_set() && (p_response.status<200 || p_response.status>=300)){response.error=http_error("Image HTTP status is not successful");}const String cache=header_value(p_response.headers,"cache-control").to_lower();response.cacheable=!cache.contains("no-store") && !cache.contains("no-cache");p_completion(std::move(response)); }, error);
		if (error.is_set()) {
			RNImageTransportResponse response;
			response.error = error;
			p_completion(std::move(response));
		}
		return id;
	}
	bool cancel(uint64_t p_request) override {
		auto owner = service.lock();
		return !owner || owner->cancel(p_request);
	}
};
} //namespace
std::shared_ptr<RNImageTransport> rn_http_image_transport(const std::shared_ptr<RNHTTPService> &p_service) {
	return std::make_shared<HTTPImageTransport>(p_service);
}

namespace {
bool append_bytes(PackedByteArray &r_body, const PackedByteArray &p_bytes, uint64_t p_limit, RNError &r_error) {
	if (uint64_t(p_bytes.size()) > p_limit - uint64_t(r_body.size())) {
		r_error = http_error("Upload exceeds configured buffer limit", RNErrorCode::LIMIT);
		return false;
	}
	const int64_t offset = r_body.size();
	r_body.resize(offset + p_bytes.size());
	if (p_bytes.size()) {
		std::memcpy(r_body.ptrw() + offset, p_bytes.ptr(), p_bytes.size());
	}
	return true;
}
bool append_blob(PackedByteArray &r_body, const Dictionary &p_data, const std::shared_ptr<RNBlobService> &p_blobs, uint64_t p_limit, RNError &r_error) {
	if (!p_blobs->pin(p_data, r_error)) {
		return false;
	}
	const String id = p_data["blobId"];
	struct Guard {
		std::shared_ptr<RNBlobService> blobs;
		String id;
		~Guard() { blobs->unpin(id); }
	} guard{ p_blobs, id };
	const int64_t size = p_data.get("size", 0);
	for (int64_t offset = 0; offset < size; offset += 1024 * 1024) {
		PackedByteArray bytes;
		if (!p_blobs->read(p_data, offset, std::min<int64_t>(1024 * 1024, size - offset), bytes, r_error) || !append_bytes(r_body, bytes, p_limit, r_error)) {
			return false;
		}
	}
	return true;
}
} //namespace

bool rn_build_http_request(const Variant &p_data, const std::shared_ptr<RNBlobService> &p_blobs, uint64_t p_upload_limit, const String &p_boundary, RNHTTPRequest &r_request, RNError &r_error) {
	if (p_data.get_type() != Variant::DICTIONARY) {
		r_error = http_error("HTTP request requires a record", RNErrorCode::VALIDATION);
		return false;
	}
	const Dictionary data = p_data;
	if (data.get("url", Variant()).get_type() != Variant::STRING || data.get("method", Variant()).get_type() != Variant::STRING || (data.get("timeout", Variant()).get_type() != Variant::FLOAT && data.get("timeout", Variant()).get_type() != Variant::INT)) {
		r_error = http_error("Invalid HTTP request fields", RNErrorCode::VALIDATION);
		return false;
	}
	r_request.url = data.get("url", String());
	r_request.method = String(data.get("method", "GET")).to_upper();
	r_request.timeout_ms = data.get("timeout", 0.0);
	if (data.get("headers", Variant()).get_type() != Variant::DICTIONARY) {
		r_error = http_error("HTTP headers require a record", RNErrorCode::VALIDATION);
		return false;
	}
	const Dictionary headers = data["headers"];
	for (const Variant &key : headers.keys()) {
		if (headers[key].get_type() != Variant::STRING) {
			r_error = http_error("HTTP header values must be strings", RNErrorCode::VALIDATION);
			return false;
		}
		r_request.headers.push_back(String(key) + ": " + String(headers[key]));
	}
	const uint64_t upload_limit = p_upload_limit;
	const Variant body = data.get("body", Variant());
	if (body.get_type() == Variant::PACKED_BYTE_ARRAY) {
		r_request.body = body;
	} else if (body.get_type() == Variant::DICTIONARY) {
		const Dictionary descriptor = body;
		bool loaded = false;
		if (descriptor.has("uri") && descriptor["uri"].get_type() == Variant::STRING) {
			String path;
			if (rn_normalize_local_resource_path(descriptor["uri"], path, r_error)) {
				Ref<FileAccess> file = FileAccess::open(path, FileAccess::READ);
				if (file.is_valid() && file->get_length() <= upload_limit) {
					r_request.body = file->get_buffer(file->get_length());
					loaded = true;
				} else {
					r_error = http_error("Upload file is unavailable or too large", RNErrorCode::LIMIT);
				}
			}
		} else {
			loaded = append_blob(r_request.body, body, p_blobs, upload_limit, r_error);
		}
		if (!loaded) {
			return false;
		}
	} else if (body.get_type() != Variant::NIL) {
		r_error = http_error("HTTP body must be bytes or a Blob descriptor", RNErrorCode::VALIDATION);
		return false;
	}
	if (data.has("formData")) {
		if (data["formData"].get_type() != Variant::ARRAY) {
			r_error = http_error("Multipart requires an array", RNErrorCode::VALIDATION);
			return false;
		}
		const String boundary = p_boundary;
		const Array parts = data["formData"];
		for (const Variant &part_value : parts) {
			if (part_value.get_type() != Variant::DICTIONARY) {
				r_error = http_error("Invalid multipart part", RNErrorCode::VALIDATION);
				return false;
			}
			const Dictionary part = part_value;
			if (part.get("headers", Variant()).get_type() != Variant::DICTIONARY) {
				r_error = http_error("Multipart headers require a record", RNErrorCode::VALIDATION);
				return false;
			}
			const Dictionary part_headers = part["headers"];
			String prefix = "--" + boundary + "\r\n";
			for (const Variant &key : part_headers.keys()) {
				if (key.get_type() != Variant::STRING || part_headers[key].get_type() != Variant::STRING) {
					r_error = http_error("Multipart header names and values must be strings", RNErrorCode::VALIDATION);
					return false;
				}
				const String header = String(key) + ": " + String(part_headers[key]);
				if (!header_valid(header)) {
					r_error = http_error("Invalid multipart header", RNErrorCode::VALIDATION);
					return false;
				}
				prefix += header + "\r\n";
			}
			prefix += "\r\n";
			if (!append_bytes(r_request.body, prefix.to_utf8_buffer(), upload_limit, r_error)) {
				return false;
			}
			if (part.has("blob")) {
				if (!append_blob(r_request.body, part["blob"], p_blobs, upload_limit, r_error)) {
					return false;
				}
			} else if (part.has("uri")) {
				String path;
				if (!rn_normalize_local_resource_path(part["uri"], path, r_error)) {
					return false;
				}
				Ref<FileAccess> file = FileAccess::open(path, FileAccess::READ);
				if (file.is_null() || file->get_length() > upload_limit) {
					r_error = http_error("Multipart file is unavailable or exceeds limit", RNErrorCode::LIMIT);
					return false;
				}
				while (file->get_position() < file->get_length()) {
					if (!append_bytes(r_request.body, file->get_buffer(std::min<uint64_t>(1024 * 1024, file->get_length() - file->get_position())), upload_limit, r_error)) {
						return false;
					}
				}
			} else if (part.has("bytes")) {
				if (!append_bytes(r_request.body, part["bytes"], upload_limit, r_error)) {
					return false;
				}
			} else {
				r_error = http_error("Multipart part has no body", RNErrorCode::VALIDATION);
				return false;
			}
			if (!append_bytes(r_request.body, String("\r\n").to_utf8_buffer(), upload_limit, r_error)) {
				return false;
			}
		}
		if (!append_bytes(r_request.body, ("--" + boundary + "--\r\n").to_utf8_buffer(), upload_limit, r_error)) {
			return false;
		}
		PackedStringArray retained;
		for (const auto &header : r_request.headers) {
			if (header.get_slice(":", 0).to_lower() != "content-type") {
				retained.push_back(header);
			}
		}
		retained.push_back("Content-Type: multipart/form-data; boundary=" + boundary);
		r_request.headers = retained;
	}
	return true;
}

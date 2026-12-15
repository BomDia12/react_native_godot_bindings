#include "rn_image_service.h"

#include "../godot_compat.h"
#include "rn_image_probe.h"

#include "core/config/project_settings.h"
#include "core/crypto/hashing_context.h"
#include "core/io/config_file.h"
#include "core/io/file_access.h"
#include "core/io/resource_loader.h"
#include "core/math/math_funcs.h"
#include "core/os/os.h"
#include "core/os/thread.h"
#include "core/profiling/profiling.h"
#include "scene/resources/image_texture.h"

#include <react/renderer/imagemanager/primitives.h>

#include <algorithm>
#include <cstring>

namespace {
constexpr uint64_t WORKSPACE_BYTES = 32 * 1024 * 1024;
RNImageResult failure(const String &p_code, const String &p_message) {
	RNImageResult result;
	result.error = RNError::make(p_code, p_message, "image.load");
	return result;
}
// The file Godot imported p_path into, read from its .import file as
// ResourceFormatImporter reads it, or p_path when it isn't imported.
String imported_path(const String &p_path) {
	Ref<ConfigFile> config;
	config.instantiate();
	if (config->load(p_path + ".import") != OK) {
		return p_path;
	}
	for (const String &key : config->get_section_keys("remap")) {
		if (key.begins_with("path.") && OS::get_singleton()->has_feature(key.get_slicec('.', 1))) {
			return config->get_value("remap", key);
		}
	}
	return config->get_value("remap", "path", p_path);
}
} //namespace
bool RNImageLimits::valid() const {
	return encoded_bytes > 0 && encoded_bytes <= 16 * 1024 * 1024 && decoded_bytes > 0 && decoded_bytes <= INT32_MAX && total_bytes > 0 && total_bytes <= INT32_MAX && cache_bytes <= total_bytes && concurrent_decodes > 0 && concurrent_decodes <= 32;
}
bool RNImageBudget::reserve(uint64_t p_bytes) {
	if (p_bytes > maximum - MIN(used, maximum)) {
		return false;
	}
	used += p_bytes;
	return true;
}
void RNImageBudget::release(uint64_t p_bytes) {
	used -= MIN(used, p_bytes);
}
RNImageReservation::~RNImageReservation() {
	if (budget) {
		budget->release(bytes);
	}
}
bool RNImageReservation::resize(uint64_t p_bytes) {
	if (p_bytes > bytes && !budget->reserve(p_bytes - bytes)) {
		return false;
	}
	if (p_bytes < bytes) {
		budget->release(bytes - p_bytes);
	}
	bytes = p_bytes;
	return true;
}
RNImageService::RNImageService(const RNImageLimits &p_limits) :
		limits(p_limits), budget(std::make_shared<RNImageBudget>()) {
	budget->maximum = limits.valid() ? limits.total_bytes : 0;
}
// No worker or threaded load outlives the service.
RNImageService::~RNImageService() {
	if (transport) {
		for (const auto &entry : pending) {
			transport->cancel(entry.second.transport_id);
		}
	}
	for (const std::shared_ptr<Decode> &decode : running_decodes) {
		WorkerThreadPool::get_singleton()->wait_for_task_completion(decode->task);
	}
	for (const ImportedLoad &load : imported_loads) {
		rn_load_threaded_get(load.path);
	}
}
std::shared_ptr<RNImageService> RNImageService::for_generation(uint64_t p_generation) {
	static std::map<uint64_t, std::weak_ptr<RNImageService>> services;
	for (auto it = services.begin(); it != services.end();) {
		if (it->second.expired()) {
			it = services.erase(it);
		} else {
			++it;
		}
	}
	auto service = services[p_generation].lock();
	if (service) {
		return service;
	}
	RNImageLimits config;
	config.cache_bytes = GLOBAL_GET("react_native/images/cache_bytes");
	config.encoded_bytes = GLOBAL_GET("react_native/images/max_encoded_bytes");
	config.decoded_bytes = GLOBAL_GET("react_native/images/max_decoded_bytes");
	config.total_bytes = GLOBAL_GET("react_native/images/total_bytes");
	config.concurrent_decodes = GLOBAL_GET("react_native/images/max_concurrent_decodes");
	service = std::make_shared<RNImageService>(config);
	services[p_generation] = service;
	return service;
}
bool RNImageService::normalize(const Dictionary &p_source, RNImageSource &r_source, RNError &r_error) {
	r_source = RNImageSource();
	if (p_source.get("uri", Variant()).get_type() != Variant::STRING) {
		r_error = RNError::make(RNErrorCode::VALIDATION, "Image source requires a URI", "image.source");
		return false;
	}
	r_source.uri = p_source["uri"];
	r_source.scale = p_source.get("scale", 1.0);
	if (r_source.uri.is_empty() || rn_has_char(r_source.uri, '\0') || r_source.uri.contains("\\") || !Math::is_finite(r_source.scale) || r_source.scale <= 0 || r_source.scale > 64) {
		r_error = RNError::make(RNErrorCode::VALIDATION, "Invalid image URI or scale", "image.source");
		return false;
	}
	r_source.remote = r_source.uri.begins_with("http://") || r_source.uri.begins_with("https://");
	if (!r_source.remote && !r_source.uri.begins_with("res://") && !r_source.uri.begins_with("user://") && !r_source.uri.begins_with("data:image/")) {
		r_error = RNError::make(RNErrorCode::UNSUPPORTED, "Unsupported image URI scheme", "image.source");
		return false;
	}
	if (r_source.uri.begins_with("res://") || r_source.uri.begins_with("user://")) {
		const String path = r_source.uri.substr(r_source.uri.find("://") + 3);
		if (path.is_empty() || path.split("/").has("..")) {
			r_error = RNError::make(RNErrorCode::VALIDATION, "Invalid local image path", "image.source");
			return false;
		}
		r_source.uri = r_source.uri.simplify_path();
	}
	if (p_source.has("headers") && p_source["headers"].get_type() != Variant::DICTIONARY) {
		r_error = RNError::make(RNErrorCode::VALIDATION, "Image headers require a record", "image.source");
		return false;
	}
	r_source.headers = Dictionary(p_source.get("headers", Dictionary())).duplicate(true);
	const String credentials = p_source.get("credentials", "include");
	if (credentials != "omit" && credentials != "include") {
		r_error = RNError::make(RNErrorCode::VALIDATION, "Image credentials must be include or omit", "image.source");
		return false;
	}
	r_source.stateless = credentials == "omit";
	if (r_source.headers.size() > 128) {
		r_error = RNError::make(RNErrorCode::LIMIT, "Too many image headers", "image.source");
		return false;
	}
	Array keys = r_source.headers.keys();
	keys.sort();
	PackedByteArray identity;
	auto hash_part = [&identity](const String &part) {
		const uint64_t length = part.length();
		const int64_t start = identity.size();
		identity.resize(start + sizeof(length) + length * sizeof(char32_t));
		memcpy(identity.ptrw() + start, &length, sizeof(length));
		memcpy(identity.ptrw() + start + sizeof(length), part.ptr(), length * sizeof(char32_t));
	};
	hash_part(r_source.uri);
	for (const Variant &key : keys) {
		if (key.get_type() != Variant::STRING || r_source.headers[key].get_type() != Variant::STRING) {
			r_error = RNError::make(RNErrorCode::VALIDATION, "Image headers must contain strings", "image.source");
			return false;
		}
		String name = key;
		String value = r_source.headers[key];
		if (name.length() > 256 || value.length() > 8192) {
			r_error = RNError::make(RNErrorCode::LIMIT, "Image header exceeds limit", "image.source");
			return false;
		}
		if (name.is_empty() || name.contains("\n") || name.contains("\r") || value.contains("\n") || value.contains("\r")) {
			r_error = RNError::make(RNErrorCode::VALIDATION, "Invalid image header", "image.source");
			return false;
		}
		if (name.to_lower() == "authorization" || name.to_lower() == "cookie") {
			r_source.stateless = false;
		}
		hash_part(name.to_lower());
		hash_part(value);
	}
	for (const char *key : { "method", "body" }) {
		if (p_source.has(key)) {
			r_error = RNError::make(RNErrorCode::UNSUPPORTED, "Image method/body options are unavailable", "image.source", key);
			return false;
		}
	}
	r_source.shared = !r_source.remote || r_source.stateless;
	const String imported = r_source.remote || r_source.uri.begins_with("data:") ? String() : imported_path(r_source.uri);
	if (!imported.is_empty() && rn_file_exists(imported)) {
		hash_part(String::num_uint64(FileAccess::get_modified_time(imported)));
		hash_part(String::num_uint64(FileAccess::get_size(imported)));
	}
	Ref<HashingContext> hashing;
	hashing.instantiate();
	hashing->start(HashingContext::HASH_SHA256);
	hashing->update(identity);
	r_source.key = rn_hex_encode(hashing->finish());
	return true;
}
bool RNImageService::evict(uint64_t p_required) {
	while (!cache.empty() && (p_required > budget->maximum - MIN(budget->used, budget->maximum) || cached_bytes > limits.cache_bytes)) {
		auto oldest = cache.begin();
		for (auto it = cache.begin(); it != cache.end(); ++it) {
			if (it->second.accessed < oldest->second.accessed) {
				oldest = it;
			}
		}
		cached_bytes -= oldest->second.resource->reservation->bytes;
		cache.erase(oldest);
	}
	return p_required <= budget->maximum - MIN(budget->used, budget->maximum);
}
std::shared_ptr<RNImageReservation> RNImageService::reserve(uint64_t p_bytes) {
	if (!evict(p_bytes)) {
		return {};
	}
	auto reservation = std::make_shared<RNImageReservation>();
	reservation->budget = budget;
	if (!reservation->resize(p_bytes)) {
		return {};
	}
	return reservation;
}
std::shared_ptr<const RNImageResource> RNImageService::cached(const RNImageSource &p_source) {
	if (!p_source.shared) {
		return {};
	}
	auto found = cache.find(p_source.key);
	if (found == cache.end()) {
		auto active = live.find(p_source.key);
		return active == live.end() ? std::shared_ptr<const RNImageResource>() : active->second.lock();
	}
	found->second.accessed = ++sequence;
	return found->second.resource;
}
void RNImageService::remember(const RNImageSource &p_source, const RNImageResult &p_result, bool p_cacheable) {
	for (auto it = live.begin(); it != live.end();) {
		if (it->second.expired()) {
			it = live.erase(it);
		} else {
			++it;
		}
	}
	if (p_source.shared && p_cacheable && p_result.resource) {
		live[p_source.key] = p_result.resource;
	}
	if (!p_source.shared || !p_cacheable || !p_result.resource || !limits.cache_bytes || p_result.resource->reservation->bytes > limits.cache_bytes) {
		return;
	}
	auto previous = cache.find(p_source.key);
	if (previous != cache.end()) {
		cached_bytes -= previous->second.resource->reservation->bytes;
	}
	cache[p_source.key] = { p_result.resource, ++sequence };
	cached_bytes += p_result.resource->reservation->bytes;
	evict(0);
}
void RNImageService::decode_task(void *p_decode) {
	Decode *decode = static_cast<Decode *>(p_decode);
	decode->image.instantiate();
	switch (decode->format) {
		case RNImageFormat::PNG:
			decode->error = decode->image->load_png_from_buffer(decode->bytes);
			break;
		case RNImageFormat::JPEG:
			decode->error = decode->image->load_jpg_from_buffer(decode->bytes);
			break;
		default:
			decode->error = decode->image->load_webp_from_buffer(decode->bytes);
			break;
	}
}

// Checks the encoded image against the limits and queues its decode. The
// decode's working memory is reserved only when it starts.
RNError RNImageService::queue_decode(uint64_t p_pending, PackedByteArray p_bytes, std::shared_ptr<RNImageReservation> p_reservation, bool p_cacheable) {
	if (p_bytes.size() <= 0 || uint64_t(p_bytes.size()) > limits.encoded_bytes) {
		return failure(RNErrorCode::LIMIT, "Image encoded limit exceeded").error;
	}
	RNImageHeader header;
	if (!rn_probe_image(p_bytes.ptr(), p_bytes.size(), header) || uint64_t(header.size.x) * uint64_t(header.size.y) * 4 > limits.decoded_bytes) {
		return failure(RNErrorCode::LIMIT, "Unsupported, corrupt or oversized image header").error;
	}
	auto decode = std::make_shared<Decode>();
	decode->pending = p_pending;
	decode->format = header.format;
	decode->bytes = std::move(p_bytes);
	decode->dimensions = header.size;
	decode->cacheable = p_cacheable;
	decode->reservation = std::move(p_reservation);
	queued_decodes.push_back(decode);
	start_decodes();
	return RNError();
}

// Starts queued decodes, oldest first, while fewer than the limit run and the
// next one's working memory fits. One that can't fit even alone fails.
void RNImageService::start_decodes() {
	while (!queued_decodes.empty() && int(running_decodes.size()) < limits.concurrent_decodes) {
		const std::shared_ptr<Decode> decode = queued_decodes.front();
		const uint64_t pixels = uint64_t(decode->dimensions.x) * uint64_t(decode->dimensions.y);
		const uint64_t required = WORKSPACE_BYTES + uint64_t(decode->bytes.size()) * 3 + pixels * 64 + 1024;
		const uint64_t reserved = decode->reservation ? decode->reservation->bytes : 0;
		if (!decode->reservation) {
			decode->reservation = std::make_shared<RNImageReservation>();
			decode->reservation->budget = budget;
		}
		if (!evict(required > reserved ? required - reserved : 0) || !decode->reservation->resize(required)) {
			if (!running_decodes.empty()) {
				return;
			}
			queued_decodes.pop_front();
			complete(decode->pending, failure(RNErrorCode::LIMIT, "Live images leave insufficient decode/upload memory"));
			continue;
		}
		queued_decodes.pop_front();
		decode->task = WorkerThreadPool::get_singleton()->add_native_task(&RNImageService::decode_task, decode.get(), false, "React Native image decode");
		running_decodes.push_back(decode);
		peak_decodes = MAX(peak_decodes, running_decodes.size());
	}
}

// Textures upload on the main thread, where the decoded image becomes one.
RNImageResult RNImageService::finish_decode(const Decode &p_decode) {
	if (p_decode.error != OK || p_decode.image.is_null() || p_decode.image->get_size() != p_decode.dimensions) {
		return failure(RNErrorCode::NATIVE, "Native image decoding failed");
	}
	auto resource = std::make_shared<RNImageResource>();
	resource->pixels = p_decode.dimensions;
	resource->texture = ImageTexture::create_from_image(p_decode.image);
	if (resource->texture.is_null()) {
		return failure(RNErrorCode::NATIVE, "Texture upload failed");
	}
	const uint64_t pixels = uint64_t(p_decode.dimensions.x) * uint64_t(p_decode.dimensions.y);
	resource->reservation = std::make_shared<RNImageReservation>();
	resource->reservation->budget = budget;
	resource->reservation->bytes = pixels * 32 + 1024;
	p_decode.reservation->bytes -= MIN(p_decode.reservation->bytes, resource->reservation->bytes);
	RNImageResult result;
	result.resource = resource;
	return result;
}

RNImageResult RNImageService::finish_imported(const String &p_path) {
	Ref<Texture2D> texture = rn_load_threaded_get(p_path);
	if (texture.is_null()) {
		return failure(RNErrorCode::NATIVE, "Native imported texture load failed");
	}
	// Imported textures may be VRAM-compressed; RGBA8 is the upper bound.
	auto reservation = reserve(uint64_t(texture->get_width()) * uint64_t(texture->get_height()) * 4);
	if (!reservation) {
		return failure(RNErrorCode::LIMIT, "Image total memory limit exceeded");
	}
	auto resource = std::make_shared<RNImageResource>();
	resource->texture = texture;
	resource->pixels = texture->get_size();
	resource->reservation = reservation;
	RNImageResult result;
	result.resource = resource;
	return result;
}

RNError RNImageService::load_local(uint64_t p_pending, const RNImageSource &p_source) {
	if (!limits.valid()) {
		return failure(RNErrorCode::VALIDATION, "Invalid react_native/images ProjectSettings").error;
	}
	PackedByteArray bytes;
	std::shared_ptr<RNImageReservation> reservation;
	if (p_source.uri.begins_with("data:")) {
		const int comma = p_source.uri.find(",");
		if (comma < 0 || !p_source.uri.substr(0, comma).ends_with(";base64")) {
			return failure(RNErrorCode::UNSUPPORTED, "Only base64 image data URLs are supported").error;
		}
		const uint64_t characters = p_source.uri.length() - comma - 1;
		const uint64_t bound = ((characters + 3) / 4) * 3;
		if (bound > limits.encoded_bytes) {
			return failure(RNErrorCode::LIMIT, "Image data URL exceeds encoded limit").error;
		}
		reservation = reserve(bound * 3 + characters * 4);
		if (!reservation) {
			return failure(RNErrorCode::LIMIT, "Image data URL exceeds aggregate memory").error;
		}
		const CharString base64 = p_source.uri.substr(comma + 1).ascii();
		if (!rn_base64_decode(base64.get_data(), base64.length(), bytes)) {
			return failure(RNErrorCode::VALIDATION, "Invalid image base64").error;
		}
	} else {
		const String path = imported_path(p_source.uri);
		if (path != p_source.uri) {
			if (rn_load_threaded_request(p_source.uri, "Texture2D", ResourceLoader::CACHE_MODE_IGNORE) != OK) {
				return failure(RNErrorCode::NATIVE, "Native imported texture load failed").error;
			}
			imported_loads.push_back({ p_pending, p_source.uri });
			return RNError();
		}
		Ref<FileAccess> file = FileAccess::open(path, FileAccess::READ);
		if (file.is_null()) {
			return failure(RNErrorCode::NATIVE, "Image file cannot be opened").error;
		}
		const uint64_t size = file->get_length();
		if (!size || size > limits.encoded_bytes) {
			return failure(RNErrorCode::LIMIT, "Image file exceeds encoded limit").error;
		}
		reservation = reserve(size * 3);
		if (!reservation) {
			return failure(RNErrorCode::LIMIT, "Insufficient image input memory").error;
		}
		bytes.resize(size);
		if (file->get_buffer(bytes.ptrw(), size) != size) {
			return failure(RNErrorCode::NATIVE, "Truncated image file").error;
		}
	}
	return queue_decode(p_pending, std::move(bytes), std::move(reservation), true);
}

// Cached images complete at once. Everything else completes from process(),
// and requests for one shared image join while it loads.
uint64_t RNImageService::request(const RNImageSource &p_source, std::function<void(RNImageResult)> p_completion) {
	if (auto resource = cached(p_source)) {
		RNImageResult result;
		result.resource = resource;
		p_completion(result);
		return 0;
	}
	const uint64_t subscription = ++sequence;
	if (p_source.shared) {
		for (auto &entry : pending) {
			if (entry.second.source.shared && entry.second.source.key == p_source.key) {
				entry.second.subscribers[subscription] = std::move(p_completion);
				return subscription;
			}
		}
	}
	if (p_source.remote && !transport) {
		p_completion(failure(RNErrorCode::UNSUPPORTED, "Image HTTP transport is not installed"));
		return 0;
	}
	std::shared_ptr<RNImageReservation> reservation;
	if (p_source.remote) {
		reservation = reserve(limits.encoded_bytes * 3 + WORKSPACE_BYTES);
		if (!reservation) {
			p_completion(failure(RNErrorCode::LIMIT, "Image request exceeds aggregate memory"));
			return 0;
		}
	}
	Pending work;
	work.source = p_source;
	work.reservation = reservation;
	work.subscribers[subscription] = std::move(p_completion);
	pending[subscription] = std::move(work);
	if (!p_source.remote) {
		const RNError error = load_local(subscription, p_source);
		if (error.is_set()) {
			complete(subscription, RNImageResult{ {}, error });
			return 0;
		}
		return pending.contains(subscription) ? subscription : 0;
	}
	std::weak_ptr<RNImageService> weak = shared_from_this();
	const auto held_reservation = reservation;
	uint64_t transport_id = transport->start(p_source, limits.encoded_bytes, [weak, subscription, held_reservation](RNImageTransportResponse response) { if (auto service = weak.lock()) { service->finish(subscription, std::move(response)); } });
	auto found = pending.find(subscription);
	if (found != pending.end()) {
		found->second.transport_id = transport_id;
	}
	return subscription;
}

void RNImageService::finish(uint64_t p_id, RNImageTransportResponse p_response) {
	auto found = pending.find(p_id);
	if (found == pending.end()) {
		return;
	}
	if (found->second.subscribers.empty()) {
		pending.erase(found);
		return;
	}
	if (p_response.error.is_set()) {
		complete(p_id, RNImageResult{ {}, p_response.error }, p_response.cacheable);
		return;
	}
	std::shared_ptr<RNImageReservation> reservation = found->second.reservation;
	found->second.reservation.reset();
	const RNError error = queue_decode(p_id, std::move(p_response.bytes), std::move(reservation), p_response.cacheable);
	if (error.is_set()) {
		complete(p_id, RNImageResult{ {}, error });
	}
}

void RNImageService::complete(uint64_t p_pending, const RNImageResult &p_result, bool p_cacheable) {
	auto found = pending.find(p_pending);
	if (found == pending.end()) {
		return;
	}
	Pending work = std::move(found->second);
	pending.erase(found);
	remember(work.source, p_result, p_cacheable);
	for (const auto &subscriber : work.subscribers) {
		subscriber.second(p_result);
	}
}

void RNImageService::process() {
	GodotProfileZone("RNImageService::process");
	for (size_t i = 0; i < running_decodes.size();) {
		const std::shared_ptr<Decode> decode = running_decodes[i];
		if (!WorkerThreadPool::get_singleton()->is_task_completed(decode->task)) {
			++i;
			continue;
		}
		WorkerThreadPool::get_singleton()->wait_for_task_completion(decode->task);
		running_decodes.erase(running_decodes.begin() + i);
		complete(decode->pending, finish_decode(*decode), decode->cacheable);
	}
	for (size_t i = 0; i < imported_loads.size();) {
		const ImportedLoad load = imported_loads[i];
		const ResourceLoader::ThreadLoadStatus status = rn_load_threaded_get_status(load.path);
		if (status == ResourceLoader::THREAD_LOAD_IN_PROGRESS) {
			++i;
			continue;
		}
		imported_loads.erase(imported_loads.begin() + i);
		complete(load.pending, status == ResourceLoader::THREAD_LOAD_LOADED ? finish_imported(load.path) : failure(RNErrorCode::NATIVE, "Native imported texture load failed"));
	}
	start_decodes();
}

// A cancelled image that is still queued stops; one that is decoding or loading
// finishes into the cache with no one told.
void RNImageService::cancel(uint64_t p_subscription) {
	for (auto it = pending.begin(); it != pending.end(); ++it) {
		if (!it->second.subscribers.erase(p_subscription)) {
			continue;
		}
		if (!it->second.subscribers.empty()) {
			return;
		}
		const uint64_t id = it->first;
		if (it->second.source.remote && transport->cancel(it->second.transport_id)) {
			pending.erase(it);
			return;
		}
		auto queued = std::find_if(queued_decodes.begin(), queued_decodes.end(), [id](const std::shared_ptr<Decode> &p_decode) { return p_decode->pending == id; });
		if (queued != queued_decodes.end()) {
			queued_decodes.erase(queued);
			pending.erase(it);
		}
		return;
	}
}
void RNImageService::trim() {
	cache.clear();
	cached_bytes = 0;
}
void RNImageService::clear_cache() {
	cache.clear();
	live.clear();
	cached_bytes = 0;
}
bool rn_normalize_image_source(const facebook::react::ImageSource &p_source, RNImageSource &r_source, RNError &r_error) {
	Dictionary source;
	source["uri"] = String::utf8(p_source.uri.c_str());
	source["scale"] = p_source.scale;
	Dictionary headers;
	for (const auto &[name, value] : p_source.headers) {
		headers[String::utf8(name.c_str())] = String::utf8(value.c_str());
	}
	source["headers"] = headers;
	return RNImageService::normalize(source, r_source, r_error);
}

void rn_register_image_settings() {
	for (const auto &entry : { std::pair<const char *, int64_t>("cache_bytes", 64 * 1024 * 1024), { "max_encoded_bytes", 8 * 1024 * 1024 }, { "max_decoded_bytes", 64 * 1024 * 1024 }, { "total_bytes", 256 * 1024 * 1024 }, { "max_concurrent_decodes", 2 } }) {
		rn_global_def(PropertyInfo(Variant::INT, String("react_native/images/") + entry.first, PROPERTY_HINT_RANGE, String(entry.first) == "max_concurrent_decodes" ? "1,32,1" : "0,2147483647,1"), entry.second);
	}
}

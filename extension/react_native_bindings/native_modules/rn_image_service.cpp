#include "rn_image_service.h"

#include "../godot_compat.h"
#include "rn_image_probe.h"
#include "rn_parsed_url.h"

#include <godot_cpp/classes/config_file.hpp>
#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/hashing_context.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/os.hpp>
#include <react/renderer/imagemanager/primitives.h>

#include <algorithm>
#include <cstring>

namespace {
// Images decode to RGBA8 at most.
constexpr uint64_t TEXTURE_BYTES_PER_PIXEL = 4;
// A decode peaks at its upload, which holds the decoded image, its conversion to
// the texture's format and the texture.
constexpr uint64_t DECODE_BYTES_PER_PIXEL = 3 * TEXTURE_BYTES_PER_PIXEL;
// The part of the total that encoded images can hold before more are read or
// downloaded.
constexpr uint64_t ENCODED_SHARE = 4;
uint64_t pixels_of(const Size2i &p_size) {
	return uint64_t(p_size.x) * uint64_t(p_size.y);
}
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
RNImageService::RNImageService(const RNImageLimits &p_limits) :
		limits(p_limits) {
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
		ResourceLoader::get_singleton()->load_threaded_get(load.path);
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
	config.cache_bytes = rn_global_get("react_native/images/cache_bytes");
	config.encoded_bytes = rn_global_get("react_native/images/max_encoded_bytes");
	config.decoded_bytes = rn_global_get("react_native/images/max_decoded_bytes");
	config.total_bytes = rn_global_get("react_native/images/total_bytes");
	config.concurrent_decodes = rn_global_get("react_native/images/max_concurrent_decodes");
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
	if (r_source.uri.is_empty() || r_source.uri.contains("\\") || !Math::is_finite(r_source.scale) || r_source.scale <= 0 || r_source.scale > 64) {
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
			r_source.shared = false;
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
	const String imported = r_source.remote || r_source.uri.begins_with("data:") ? String() : imported_path(r_source.uri);
	r_source.imported = !imported.is_empty() && imported != r_source.uri;
	if (!imported.is_empty() && FileAccess::file_exists(imported)) {
		hash_part(String::num_uint64(FileAccess::get_modified_time(imported)));
		hash_part(String::num_uint64(FileAccess::get_size(imported)));
	}
	Ref<HashingContext> hashing;
	hashing.instantiate();
	hashing->start(HashingContext::HASH_SHA256);
	hashing->update(identity);
	r_source.key = hashing->finish().hex_encode();
	return true;
}
void RNImageService::evict_oldest() {
	const auto oldest = std::min_element(cache.begin(), cache.end(), [](const auto &p_a, const auto &p_b) { return p_a.second.accessed < p_b.second.accessed; });
	cached_bytes -= oldest->second.resource->charge->bytes;
	cache.erase(oldest);
}

// Whether the bytes fit once the cache has given up the images that only it holds.
bool RNImageService::can_make_room(uint64_t p_bytes) const {
	uint64_t reclaimable = 0;
	for (const auto &entry : cache) {
		reclaimable += entry.second.resource.use_count() == 1 ? entry.second.resource->charge->bytes : 0;
	}
	return *memory + p_bytes <= limits.total_bytes + reclaimable;
}

// Drops cached images until the bytes fit beside what is in use. Those that are
// displayed stay in memory.
void RNImageService::make_room(uint64_t p_bytes) {
	while (*memory + p_bytes > limits.total_bytes && !cache.empty()) {
		evict_oldest();
	}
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
	if (!p_source.shared || !p_cacheable || !p_result.resource || !limits.cache_bytes || p_result.resource->charge->bytes > limits.cache_bytes) {
		return;
	}
	auto previous = cache.find(p_source.key);
	if (previous != cache.end()) {
		cached_bytes -= previous->second.resource->charge->bytes;
	}
	cache[p_source.key] = { p_result.resource, ++sequence };
	cached_bytes += p_result.resource->charge->bytes;
	while (cached_bytes > limits.cache_bytes) {
		evict_oldest();
	}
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

// Checks the encoded image against the limits and queues its decode.
RNError RNImageService::queue_decode(uint64_t p_pending, PackedByteArray p_bytes, bool p_cacheable) {
	if (p_bytes.size() <= 0 || uint64_t(p_bytes.size()) > limits.encoded_bytes) {
		return failure(RNErrorCode::LIMIT, "Image encoded limit exceeded").error;
	}
	RNImageHeader header;
	if (!rn_probe_image(p_bytes.ptr(), p_bytes.size(), header) || pixels_of(header.size) * TEXTURE_BYTES_PER_PIXEL > MIN(limits.decoded_bytes, limits.total_bytes)) {
		return failure(RNErrorCode::LIMIT, "Unsupported, corrupt or oversized image header").error;
	}
	auto decode = std::make_shared<Decode>();
	decode->pending = p_pending;
	decode->format = header.format;
	decode->bytes = std::move(p_bytes);
	decode->dimensions = header.size;
	decode->cacheable = p_cacheable;
	queued_decodes.push_back(decode);
	start_decodes();
	return RNError();
}

// A download counts as the largest encoded image until its size is known.
uint64_t RNImageService::encoded_bytes() const {
	const auto downloading = std::count_if(pending.begin(), pending.end(), [](const auto &p_entry) { return p_entry.second.transport_id != 0; });
	return queued_decode_bytes() + uint64_t(downloading) * limits.encoded_bytes;
}

uint64_t RNImageService::queued_decode_bytes() const {
	uint64_t bytes = 0;
	for (const std::shared_ptr<Decode> &decode : queued_decodes) {
		bytes += decode->bytes.size();
	}
	return bytes;
}

// Starts queued decodes, oldest first, while fewer than the limit run and the
// next one fits. With no other running, only its texture has to fit, so the
// memory that decoding takes for a moment never keeps an image out.
void RNImageService::start_decodes() {
	while (!queued_decodes.empty() && int(running_decodes.size()) < limits.concurrent_decodes) {
		const std::shared_ptr<Decode> decode = queued_decodes.front();
		const uint64_t pixels = pixels_of(decode->dimensions);
		uint64_t required = queued_decode_bytes() + pixels * DECODE_BYTES_PER_PIXEL;
		if (running_decodes.empty() && !can_make_room(required)) {
			required = pixels * TEXTURE_BYTES_PER_PIXEL;
		}
		if (!can_make_room(required)) {
			if (!running_decodes.empty()) {
				return;
			}
			refuse_undisplayed();
			if (queued_decodes.empty() || queued_decodes.front() != decode) {
				continue;
			}
			if (!reported_full) {
				reported_full = true;
				WARN_PRINT(vformat("Displayed images fill react_native/images/total_bytes, so %d more wait until some are removed.", int64_t(pending.size())));
			}
			return;
		}
		make_room(required);
		reported_full = false;
		queued_decodes.pop_front();
		decode->charge = std::make_unique<RNImageCharge>(memory, decode->bytes.size() + pixels * DECODE_BYTES_PER_PIXEL);
		decode->task = WorkerThreadPool::get_singleton()->add_native_task(&RNImageService::decode_task, decode.get(), false, "React Native image decode");
		running_decodes.push_back(decode);
		peak_decodes = MAX(peak_decodes, running_decodes.size());
	}
}

// No Image shows what a prefetch or a size waits for, so they fail instead of
// waiting for displayed images to go, which may never happen.
void RNImageService::refuse_undisplayed() {
	std::map<uint64_t, std::function<void(RNImageResult)>> refused;
	for (const auto &[id, work] : pending) {
		for (const auto &[subscription, subscriber] : work.subscribers) {
			if (!work.source.imported && !subscriber.displayed) {
				refused[subscription] = subscriber.completion;
			}
		}
	}
	for (const auto &[subscription, completion] : refused) {
		cancel(subscription);
		completion(failure(RNErrorCode::LIMIT, "An image is waiting for room in react_native/images/total_bytes"));
	}
}

// Textures upload on the main thread, where the decoded image becomes one.
RNImageResult RNImageService::finish_decode(Decode &p_decode) {
	if (p_decode.error != OK || p_decode.image.is_null() || p_decode.image->get_size() != p_decode.dimensions) {
		return failure(RNErrorCode::NATIVE, "Native image decoding failed");
	}
	auto resource = std::make_shared<RNImageResource>();
	resource->pixels = p_decode.dimensions;
	resource->texture = ImageTexture::create_from_image(p_decode.image);
	if (resource->texture.is_null()) {
		return failure(RNErrorCode::NATIVE, "Texture upload failed");
	}
	p_decode.charge.reset();
	resource->charge = std::make_unique<RNImageCharge>(memory, pixels_of(p_decode.dimensions) * TEXTURE_BYTES_PER_PIXEL);
	RNImageResult result;
	result.resource = resource;
	return result;
}

RNImageResult RNImageService::finish_imported(const String &p_path) {
	Ref<Texture2D> texture = ResourceLoader::get_singleton()->load_threaded_get(p_path);
	if (texture.is_null()) {
		return failure(RNErrorCode::NATIVE, "Native imported texture load failed");
	}
	auto resource = std::make_shared<RNImageResource>();
	resource->texture = texture;
	resource->pixels = texture->get_size();
	// Imported textures may be VRAM-compressed; RGBA8 is the upper bound. They are
	// in memory by now, so they count even when they don't fit.
	const uint64_t bytes = pixels_of(resource->pixels) * TEXTURE_BYTES_PER_PIXEL;
	make_room(bytes);
	resource->charge = std::make_unique<RNImageCharge>(memory, bytes);
	RNImageResult result;
	result.resource = resource;
	return result;
}

RNError RNImageService::load_file(uint64_t p_pending, const RNImageSource &p_source) {
	PackedByteArray bytes;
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
		const CharString base64 = p_source.uri.substr(comma + 1).ascii();
		if (!rn_base64_decode(base64.get_data(), base64.length(), bytes)) {
			return failure(RNErrorCode::VALIDATION, "Invalid image base64").error;
		}
	} else {
		Ref<FileAccess> file = FileAccess::open(p_source.uri, FileAccess::READ);
		if (file.is_null()) {
			return failure(RNErrorCode::NATIVE, "Image file cannot be opened").error;
		}
		const uint64_t size = file->get_length();
		if (!size || size > limits.encoded_bytes) {
			return failure(RNErrorCode::LIMIT, "Image file exceeds encoded limit").error;
		}
		bytes.resize(size);
		if (file->get_buffer(bytes.ptrw(), size) != size) {
			return failure(RNErrorCode::NATIVE, "Truncated image file").error;
		}
	}
	return queue_decode(p_pending, std::move(bytes), true);
}

// Cached images complete at once. Everything else completes from process(),
// and requests for one shared image join while it loads.
uint64_t RNImageService::request(const RNImageSource &p_source, std::function<void(RNImageResult)> p_completion, bool p_displayed) {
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
				entry.second.subscribers[subscription] = { std::move(p_completion), p_displayed };
				return subscription;
			}
		}
	}
	if (p_source.remote && !transport) {
		p_completion(failure(RNErrorCode::UNSUPPORTED, "Image HTTP transport is not installed"));
		return 0;
	}
	if (!limits.valid()) {
		p_completion(failure(RNErrorCode::VALIDATION, "Invalid react_native/images ProjectSettings"));
		return 0;
	}
	Pending work;
	work.source = p_source;
	if (p_source.remote) {
		RNParsedURL url;
		RNParsedURL::parse(p_source.uri, url);
		work.host = url.origin();
	}
	work.subscribers[subscription] = { std::move(p_completion), p_displayed };
	pending[subscription] = std::move(work);
	if (p_source.imported) {
		load_imported(subscription);
	} else {
		(p_source.remote ? queued_downloads[pending[subscription].host] : queued_files).push_back(subscription);
		start_loads();
	}
	return pending.contains(subscription) ? subscription : 0;
}

void RNImageService::load_imported(uint64_t p_pending) {
	const String path = pending.at(p_pending).source.uri;
	if (ResourceLoader::get_singleton()->load_threaded_request(path, "Texture2D", false, ResourceLoader::CACHE_MODE_IGNORE) != OK) {
		complete(p_pending, failure(RNErrorCode::NATIVE, "Native imported texture load failed"));
		return;
	}
	imported_loads.push_back({ p_pending, path });
}

int64_t RNImageService::downloads_from(const String &p_host) const {
	return std::count_if(pending.begin(), pending.end(), [&](const auto &p_entry) { return p_entry.second.transport_id != 0 && p_entry.second.host == p_host; });
}

// Reads and downloads queued images, oldest first, while the encoded ones in
// memory are few. A slow server only holds back downloads, and one host gets
// at most three quarters of them, so a server that stalls leaves room for others.
void RNImageService::start_loads() {
	const uint64_t maximum = limits.total_bytes / ENCODED_SHARE;
	while (!queued_files.empty() && queued_decode_bytes() < maximum) {
		const uint64_t id = queued_files.front();
		queued_files.pop_front();
		const RNError error = load_file(id, pending.at(id).source);
		if (error.is_set()) {
			complete(id, RNImageResult{ {}, error });
		}
	}
	if (queued_downloads.empty()) {
		return;
	}
	const int64_t host_share = MAX(1, MIN(transport->get_max_downloads(), int64_t(maximum / limits.encoded_bytes)) * 3 / 4);
	while (encoded_bytes() < maximum) {
		auto next = queued_downloads.end();
		for (auto it = queued_downloads.begin(); it != queued_downloads.end(); ++it) {
			if (downloads_from(it->first) < host_share && (next == queued_downloads.end() || it->second.front() < next->second.front())) {
				next = it;
			}
		}
		if (next == queued_downloads.end()) {
			return;
		}
		const uint64_t id = next->second.front();
		next->second.pop_front();
		if (next->second.empty()) {
			queued_downloads.erase(next);
		}
		download(id);
	}
}

void RNImageService::download(uint64_t p_pending) {
	const uint64_t transport_id = transport->start(pending.at(p_pending).source, limits.encoded_bytes, [weak = weak_from_this(), p_pending](RNImageTransportResponse p_response) {
		if (auto service = weak.lock()) {
			service->finish(p_pending, std::move(p_response));
		}
	});
	auto found = pending.find(p_pending);
	if (found != pending.end()) {
		found->second.transport_id = transport_id;
	}
}

void RNImageService::finish(uint64_t p_id, RNImageTransportResponse p_response) {
	auto found = pending.find(p_id);
	if (found == pending.end()) {
		return;
	}
	found->second.transport_id = 0;
	const RNError error = p_response.error.is_set() ? p_response.error : queue_decode(p_id, std::move(p_response.bytes), p_response.cacheable);
	if (error.is_set()) {
		complete(p_id, RNImageResult{ {}, error }, p_response.cacheable);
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
		subscriber.second.completion(p_result);
	}
}

void RNImageService::process() {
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
		const ResourceLoader::ThreadLoadStatus status = ResourceLoader::get_singleton()->load_threaded_get_status(load.path);
		if (status == ResourceLoader::THREAD_LOAD_IN_PROGRESS) {
			++i;
			continue;
		}
		imported_loads.erase(imported_loads.begin() + i);
		complete(load.pending, status == ResourceLoader::THREAD_LOAD_LOADED ? finish_imported(load.path) : failure(RNErrorCode::NATIVE, "Native imported texture load failed"));
	}
	start_decodes();
	start_loads();
}

// A cancelled image that is queued or downloading stops; one that is decoding or
// loading finishes into the cache with no one told.
void RNImageService::cancel(uint64_t p_subscription) {
	for (auto it = pending.begin(); it != pending.end(); ++it) {
		if (!it->second.subscribers.erase(p_subscription)) {
			continue;
		}
		if (!it->second.subscribers.empty()) {
			return;
		}
		const uint64_t id = it->first;
		if (it->second.transport_id) {
			transport->cancel(it->second.transport_id);
			pending.erase(it);
			return;
		}
		if (auto downloads = queued_downloads.find(it->second.host); downloads != queued_downloads.end() && std::erase(downloads->second, id)) {
			if (downloads->second.empty()) {
				queued_downloads.erase(downloads);
			}
			pending.erase(it);
			return;
		}
		if (std::erase(queued_files, id)) {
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
	if (p_source.uri.find('\0') != std::string::npos) {
		r_error = RNError::make(RNErrorCode::VALIDATION, "Image URIs cannot contain an embedded NUL", "image.source");
		return false;
	}
	Dictionary source;
	source["uri"] = rn_string(p_source.uri);
	source["scale"] = p_source.scale;
	Dictionary headers;
	for (const auto &[name, value] : p_source.headers) {
		headers[rn_string(name)] = rn_string(value);
	}
	source["headers"] = headers;
	return RNImageService::normalize(source, r_source, r_error);
}

void rn_register_image_settings() {
	for (const auto &entry : { std::pair<const char *, int64_t>("cache_bytes", 64 * 1024 * 1024), { "max_encoded_bytes", 8 * 1024 * 1024 }, { "max_decoded_bytes", 64 * 1024 * 1024 }, { "total_bytes", 256 * 1024 * 1024 }, { "max_concurrent_decodes", 2 } }) {
		rn_global_def(PropertyInfo(Variant::INT, String("react_native/images/") + entry.first, PROPERTY_HINT_RANGE, String(entry.first) == "max_concurrent_decodes" ? "1,32,1" : "0,2147483647,1"), entry.second);
	}
}

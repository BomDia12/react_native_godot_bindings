#pragma once

#include "../interop/rn_error.h"
#include "../rn_godot.h"
#include "rn_image_probe.h"

#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include <godot_cpp/classes/worker_thread_pool.hpp>

#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <vector>

namespace facebook::react {
class ImageSource;
} // namespace facebook::react

struct RNImageSource {
	String uri;
	Dictionary headers;
	double scale = 1;
	bool remote = false;
	// Requests that carry credentials are neither cached nor deduplicated.
	bool shared = true;
	String key;
};
struct RNImageLimits {
	uint64_t cache_bytes = 64 * 1024 * 1024;
	uint64_t encoded_bytes = 8 * 1024 * 1024;
	uint64_t decoded_bytes = 64 * 1024 * 1024;
	uint64_t total_bytes = 256 * 1024 * 1024;
	int concurrent_decodes = 2;
	bool valid() const;
};
struct RNImageBudget {
	uint64_t used = 0;
	uint64_t maximum = 0;
	bool reserve(uint64_t p_bytes);
	void release(uint64_t p_bytes);
};
struct RNImageReservation {
	std::shared_ptr<RNImageBudget> budget;
	uint64_t bytes = 0;
	~RNImageReservation();
	bool resize(uint64_t p_bytes);
};
struct RNImageResource {
	Ref<Texture2D> texture;
	Size2i pixels;
	std::shared_ptr<RNImageReservation> reservation;
};
struct RNImageResult {
	std::shared_ptr<const RNImageResource> resource;
	RNError error;
};
struct RNImageTransportResponse {
	PackedByteArray bytes;
	RNError error;
	bool cacheable = true;
};
class RNImageTransport {
public:
	virtual ~RNImageTransport() = default;
	virtual uint64_t start(const RNImageSource &p_source, uint64_t p_encoded_limit, std::function<void(RNImageTransportResponse)> p_completion) = 0;
	virtual bool cancel(uint64_t p_request) = 0;
};
// Loads and caches images for one runtime generation, on the main thread.
// Decoding runs on Godot's worker pool and imported textures load through
// threaded resource loads; process() finishes both each frame.
class RNImageService : public std::enable_shared_from_this<RNImageService> {
	struct CacheEntry {
		std::shared_ptr<const RNImageResource> resource;
		uint64_t accessed = 0;
	};
	struct Pending {
		RNImageSource source;
		uint64_t transport_id = 0;
		std::map<uint64_t, std::function<void(RNImageResult)>> subscribers;
		std::shared_ptr<RNImageReservation> reservation;
	};
	// One image's decode. A worker writes only image and error, and the main
	// thread reads them once the task completes.
	struct Decode {
		uint64_t pending = 0;
		RNImageFormat format;
		PackedByteArray bytes;
		Size2i dimensions;
		bool cacheable = true;
		std::shared_ptr<RNImageReservation> reservation;
		WorkerThreadPool::TaskID task = WorkerThreadPool::INVALID_TASK_ID;
		Ref<Image> image;
		Error error = OK;
	};
	struct ImportedLoad {
		uint64_t pending = 0;
		String path;
	};
	RNImageLimits limits;
	std::shared_ptr<RNImageBudget> budget;
	std::shared_ptr<RNImageTransport> transport;
	std::map<String, CacheEntry> cache;
	std::map<String, std::weak_ptr<const RNImageResource>> live;
	std::map<uint64_t, Pending> pending;
	std::deque<std::shared_ptr<Decode>> queued_decodes;
	std::vector<std::shared_ptr<Decode>> running_decodes;
	size_t peak_decodes = 0;
	std::vector<ImportedLoad> imported_loads;
	uint64_t sequence = 0;
	uint64_t cached_bytes = 0;
	bool evict(uint64_t p_required);
	std::shared_ptr<RNImageReservation> reserve(uint64_t p_bytes);
	static void decode_task(void *p_decode);
	RNError queue_decode(uint64_t p_pending, PackedByteArray p_bytes, std::shared_ptr<RNImageReservation> p_reservation, bool p_cacheable);
	void start_decodes();
	RNImageResult finish_decode(const Decode &p_decode);
	RNImageResult finish_imported(const String &p_path);
	RNError load_local(uint64_t p_pending, const RNImageSource &p_source);
	void finish(uint64_t p_id, RNImageTransportResponse p_response);
	void complete(uint64_t p_pending, const RNImageResult &p_result, bool p_cacheable = true);
	void remember(const RNImageSource &p_source, const RNImageResult &p_result, bool p_cacheable = true);

public:
	explicit RNImageService(const RNImageLimits &p_limits);
	~RNImageService();
	static std::shared_ptr<RNImageService> for_generation(uint64_t p_generation);
	static bool normalize(const Dictionary &p_source, RNImageSource &r_source, RNError &r_error);
	void set_transport(std::shared_ptr<RNImageTransport> p_transport) { transport = std::move(p_transport); }
	uint64_t request(const RNImageSource &p_source, std::function<void(RNImageResult)> p_completion);
	void cancel(uint64_t p_subscription);
	std::shared_ptr<const RNImageResource> cached(const RNImageSource &p_source);
	// Finishes the decodes and imported loads that completed, then starts the
	// queued decodes that fit.
	void process();
	uint64_t used_bytes() const { return budget->used; }
	size_t pending_count() const { return pending.size(); }
	size_t decoding_count() const { return running_decodes.size(); }
	// The most decodes handed to the worker pool at once.
	size_t most_decoding() const { return peak_decodes; }
	void clear_cache();
	// Drops cached images that nothing displays, for memory pressure.
	void trim();
};
// Normalizes an upstream image source, its URI and headers, for the service.
bool rn_normalize_image_source(const facebook::react::ImageSource &p_source, RNImageSource &r_source, RNError &r_error);
void rn_register_image_settings();

#pragma once

#include "../interop/rn_error.h"
#include "../rn_godot.h"
#include "rn_image_probe.h"

#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include <godot_cpp/classes/worker_thread_pool.hpp>

#include <atomic>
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
	bool imported = false;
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
// The bytes that decodes, the cache and displayed images hold. React Native can
// drop an image on any thread.
using RNImageMemory = std::shared_ptr<std::atomic<uint64_t>>;
// Counts bytes in an RNImageMemory for as long as it lives.
class RNImageCharge {
	RNImageMemory memory;

public:
	const uint64_t bytes;
	RNImageCharge(RNImageMemory p_memory, uint64_t p_bytes) :
			memory(std::move(p_memory)), bytes(p_bytes) { *memory += bytes; }
	~RNImageCharge() { *memory -= bytes; }
	RNImageCharge(const RNImageCharge &) = delete;
	RNImageCharge &operator=(const RNImageCharge &) = delete;
};
struct RNImageResource {
	Ref<Texture2D> texture;
	Size2i pixels;
	std::unique_ptr<RNImageCharge> charge;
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
	virtual void cancel(uint64_t p_request) = 0;
	virtual int64_t get_max_downloads() const = 0;
};
// Loads and caches images for one runtime generation, on the main thread.
// Decoding runs on Godot's worker pool and imported textures load through
// threaded resource loads; process() finishes both each frame.
//
// Images that don't fit in the limits wait in order for others to go. Encoded
// images are read or downloaded only while few of them are held, and decodes
// start only while they fit in what the cache and the displayed images leave.
// Imported textures don't wait.
class RNImageService : public std::enable_shared_from_this<RNImageService> {
	struct CacheEntry {
		std::shared_ptr<const RNImageResource> resource;
		uint64_t accessed = 0;
	};
	struct Subscriber {
		std::function<void(RNImageResult)> completion;
		bool displayed = true;
	};
	struct Pending {
		RNImageSource source;
		// Where it downloads from.
		String host;
		// Set while the image downloads.
		uint64_t transport_id = 0;
		std::map<uint64_t, Subscriber> subscribers;
	};
	// One image's decode. A worker writes only image and error, and the main
	// thread reads them once the task completes.
	struct Decode {
		uint64_t pending = 0;
		RNImageFormat format;
		PackedByteArray bytes;
		Size2i dimensions;
		bool cacheable = true;
		std::unique_ptr<RNImageCharge> charge;
		WorkerThreadPool::TaskID task = WorkerThreadPool::INVALID_TASK_ID;
		Ref<Image> image;
		Error error = OK;
	};
	struct ImportedLoad {
		uint64_t pending = 0;
		String path;
	};
	RNImageLimits limits;
	RNImageMemory memory = std::make_shared<std::atomic<uint64_t>>(0);
	std::shared_ptr<RNImageTransport> transport;
	std::map<String, CacheEntry> cache;
	std::map<String, std::weak_ptr<const RNImageResource>> live;
	std::map<uint64_t, Pending> pending;
	std::deque<uint64_t> queued_files;
	std::map<String, std::deque<uint64_t>> queued_downloads;
	std::deque<std::shared_ptr<Decode>> queued_decodes;
	std::vector<std::shared_ptr<Decode>> running_decodes;
	size_t peak_decodes = 0;
	std::vector<ImportedLoad> imported_loads;
	uint64_t sequence = 0;
	uint64_t cached_bytes = 0;
	bool reported_full = false;
	void evict_oldest();
	bool can_make_room(uint64_t p_bytes) const;
	void make_room(uint64_t p_bytes);
	void refuse_undisplayed();
	uint64_t encoded_bytes() const;
	uint64_t queued_decode_bytes() const;
	int64_t downloads_from(const String &p_host) const;
	void start_loads();
	void load_imported(uint64_t p_pending);
	void download(uint64_t p_pending);
	static void decode_task(void *p_decode);
	RNError queue_decode(uint64_t p_pending, PackedByteArray p_bytes, bool p_cacheable);
	void start_decodes();
	RNImageResult finish_decode(Decode &p_decode);
	RNImageResult finish_imported(const String &p_path);
	RNError load_file(uint64_t p_pending, const RNImageSource &p_source);
	void finish(uint64_t p_id, RNImageTransportResponse p_response);
	void complete(uint64_t p_pending, const RNImageResult &p_result, bool p_cacheable = true);
	void remember(const RNImageSource &p_source, const RNImageResult &p_result, bool p_cacheable = true);

public:
	explicit RNImageService(const RNImageLimits &p_limits);
	~RNImageService();
	static std::shared_ptr<RNImageService> for_generation(uint64_t p_generation);
	static bool normalize(const Dictionary &p_source, RNImageSource &r_source, RNError &r_error);
	void set_transport(std::shared_ptr<RNImageTransport> p_transport) { transport = std::move(p_transport); }
	// An image that isn't loaded to be displayed fails, instead of waiting, while the memory has no room for the next one.
	uint64_t request(const RNImageSource &p_source, std::function<void(RNImageResult)> p_completion, bool p_displayed = true);
	void cancel(uint64_t p_subscription);
	std::shared_ptr<const RNImageResource> cached(const RNImageSource &p_source);
	// Finishes the decodes and imported loads that completed, then starts the
	// queued work that fits.
	void process();
	uint64_t used_bytes() const { return *memory; }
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

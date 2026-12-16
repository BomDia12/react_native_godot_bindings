#pragma once

#include "../host/rn_service_settings.h"
#include "rn_image_service.h"

#include "core/templates/hash_map.h"
#include "scene/main/http_request.h"

#include <deque>
#include <map>

struct RNHTTPRequest {
	String url;
	String method = "GET";
	PackedStringArray headers;
	PackedByteArray body;
	double timeout_ms = 0;
	uint64_t response_limit = 0;
	bool credentials = true;
	// Developer tools download bundles of any size, outside max_body_bytes and the buffer budget.
	bool tooling = false;
};
struct RNHTTPResponse {
	String url;
	int status = 0;
	PackedStringArray headers;
	PackedByteArray body;
	RNError error;
};
class RNHTTPService : public Node {
	GDCLASS(RNHTTPService, Node);
	struct Request {
		uint64_t id = 0;
		RNHTTPRequest spec;
		double deadline = 0;
		int redirects = 0;
		bool cancelled = false;
		std::function<void(RNHTTPResponse)> completion;
	};
	enum class State { FREE,
		LEASED,
		DRAINING };
	struct Slot {
		ObjectID node;
		State state = State::FREE;
		uint64_t sequence = 0;
		uint64_t request = 0;
		uint64_t reservation = 0;
		Callable callback;
	};
	RNServiceSettings settings;
	std::map<uint64_t, Request> requests;
	std::deque<uint64_t> waiting;
	std::vector<Slot> slots;
	// Nodes of cancelled requests, which free themselves once their thread ends,
	// and the response bytes each still holds of the buffer budget.
	HashMap<ObjectID, uint64_t> retired;
	uint64_t next_id = 1;
	uint64_t buffered = 0;
	uint64_t started = 0;
	bool closed = false;
	Ref<TLSOptions> tls_options;
	static double now();
	void lease(size_t p_slot, uint64_t p_request);
	void settle(uint64_t p_request, RNHTTPResponse p_response);
	void quarantine(size_t p_slot, bool p_in_flight);
	void _completed(int p_result, int p_status, const PackedStringArray &p_headers, const PackedByteArray &p_body, int p_slot, int64_t p_sequence);
	uint64_t _available_budget() const;
	void _drained(int p_slot, int64_t p_sequence);
	void _retired_completed(int p_result, int p_status, const PackedStringArray &p_headers, const PackedByteArray &p_body, uint64_t p_node_id);

protected:
	static void _bind_methods();

public:
	explicit RNHTTPService(const RNServiceSettings &p_settings = RNServiceSettings());
	~RNHTTPService() override;
	uint64_t submit(const RNHTTPRequest &p_request, std::function<void(RNHTTPResponse)> p_completion, RNError &r_error);
	bool cancel(uint64_t p_request);
	void process_requests();
	bool has_pending_work() const;
	void shutdown();
	Dictionary stats() const;
	// Every active request can buffer a response of the largest size at once.
	uint64_t buffer_budget() const { return uint64_t(settings.max_active_requests) * uint64_t(settings.max_body_bytes); }
	bool set_trust_resource(const String &p_path, RNError &r_error);
};
std::shared_ptr<RNImageTransport> rn_http_image_transport(const std::shared_ptr<RNHTTPService> &p_service);
class RNBlobService;
bool rn_build_http_request(const Variant &p_data, const std::shared_ptr<RNBlobService> &p_blobs, uint64_t p_upload_limit, const String &p_boundary, RNHTTPRequest &r_request, RNError &r_error);

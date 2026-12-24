#pragma once

#include "../host/rn_service_settings.h"
#include "../rn_godot.h"
#include "rn_image_service.h"

#include <godot_cpp/classes/tls_options.hpp>

#include <condition_variable>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

struct RNHTTPRequest {
	String url;
	String method = "GET";
	PackedStringArray headers;
	PackedByteArray body;
	double timeout_ms = 0;
	uint64_t response_limit = 0;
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
// Runs requests on Godot's HTTPClient. One thread polls every connection and never waits for a
// server, so cancelling a request or shutting down never does either. Everything else, completions
// included, happens on the main thread.
class RNHTTPService {
	struct Transfer;
	struct Request {
		RNHTTPRequest spec;
		double deadline = 0;
		int redirects = 0;
		bool cancelled = false;
		std::shared_ptr<Transfer> transfer;
		std::function<void(RNHTTPResponse)> completion;
	};
	const RNServiceSettings settings;
	std::map<uint64_t, Request> requests;
	uint64_t next_id = 1;
	Ref<TLSOptions> tls_options;

	std::thread worker;
	// Guards the members below, which the worker shares.
	mutable std::mutex mutex;
	std::condition_variable worker_wake;
	std::deque<std::shared_ptr<Transfer>> waiting;
	std::vector<std::shared_ptr<Transfer>> finished;
	// The bytes of every request body, of every response the main thread hasn't taken yet, and of the
	// largest response each active request can receive.
	uint64_t buffered = 0;
	uint64_t started = 0;
	int active = 0;
	bool closed = false;

	static double now();
	std::shared_ptr<Transfer> make_transfer(uint64_t p_request, const RNHTTPRequest &p_spec) const;
	bool withdraw(const Request &p_request);
	void complete(uint64_t p_request, RNHTTPResponse p_response);
	void settle(uint64_t p_request, RNHTTPResponse p_response);
	bool follow_redirect(uint64_t p_request, Request &r_request, const RNHTTPResponse &p_response, RNError &r_error);
	bool can_start_next() const;
	void run_worker();

public:
	explicit RNHTTPService(const RNServiceSettings &p_settings = RNServiceSettings());
	~RNHTTPService();
	uint64_t submit(const RNHTTPRequest &p_request, std::function<void(RNHTTPResponse)> p_completion, RNError &r_error);
	// Returns whether the request is gone. One on the wire completes with E_CANCELLED at the next frame instead.
	bool cancel(uint64_t p_request);
	void process_requests();
	bool has_pending_work() const { return !requests.empty(); }
	void shutdown();
	Dictionary stats() const;
	// Every active request can buffer a response of the largest size at once.
	uint64_t buffer_budget() const { return uint64_t(settings.max_active_requests) * uint64_t(settings.max_body_bytes); }
	bool set_trust_resource(const String &p_path, RNError &r_error);
};
std::shared_ptr<RNImageTransport> rn_http_image_transport(const std::shared_ptr<RNHTTPService> &p_service);
class RNBlobService;
bool rn_build_http_request(const Variant &p_data, const std::shared_ptr<RNBlobService> &p_blobs, uint64_t p_upload_limit, const String &p_boundary, RNHTTPRequest &r_request, RNError &r_error);

#include "../host/rn_dev_server.h"
#include "../host/rn_inspector_socket.h"
#include "../host/rn_service_settings.h"
#include "../interop/rn_scene_binding.h"
#include "../native_modules/rn_blob_service.h"
#include "../native_modules/rn_cookie_jar.h"
#include "../native_modules/rn_http_service.h"
#include "../react_platform/openssl/sha.h"
#include "../root_view/react_native_root_view.h"
#include "../turbomodules/rn_godot_alerts.h"
#include "../turbomodules/rn_godot_application.h"
#include "../turbomodules/rn_godot_scene_module.h"
#include "../turbomodules/rn_network_modules.h"
#include "support/rn_test_runtime.h"
#include "support/rn_upstream_test_macros.h"

#include "core/config/project_settings.h"
#include "core/io/dir_access.h"
#include "core/io/file_access.h"
#include "core/io/json.h"
#include "core/io/tcp_server.h"
#include "core/object/callable_mp.h"
#include "core/object/class_db.h"
#include "core/object/message_queue.h"
#include "scene/2d/node_2d.h"
#include "scene/main/scene_tree.h"
#include "scene/main/window.h"

#include "modules/websocket/websocket_peer.h"

#include <cxxreact/JSBigString.h>
#include <folly/json.h>
#include <react/io/ResourceLoader.h>

#include <algorithm>
#include <string>
#include <vector>

namespace TestRNServices {

using namespace facebook;
using facebook::react::RNWebSocketHub;

class SocketFixturePeer : public WebSocketPeer {
	State state = STATE_CONNECTING;
	bool packet_available = true;

public:
	static inline int failure_mode = 0;
	using Factory = WebSocketPeer *(*)(bool);
	static Factory exchange_factory(Factory p_factory) {
		const Factory previous = _create;
		_create = p_factory;
		return previous;
	}
	static WebSocketPeer *create_fixture(bool p_notify) {
		return static_cast<WebSocketPeer *>(ClassDB::creator<SocketFixturePeer>(p_notify));
	}
	Error connect_to_url(const String &, const Ref<TLSOptions> &) override {
		if (failure_mode == 1 || failure_mode == 2) {
			state = STATE_CLOSED;
		}
		return failure_mode == 2 ? ERR_CANT_CONNECT : OK;
	}
	Error accept_stream(const Ref<StreamPeer> &) override { return ERR_UNAVAILABLE; }
	Error send(const uint8_t *, int, WriteMode) override { return OK; }
	void close(int = 1000, const String & = "") override { state = STATE_CLOSED; }
	IPAddress get_connected_host() const override { return IPAddress(); }
	uint16_t get_connected_port() const override { return 0; }
	bool was_string_packet() const override { return true; }
	void set_no_delay(bool) override {}
	int get_current_outbound_buffered_amount() const override { return 0; }
	String get_selected_protocol() const override { return "fixture"; }
	String get_requested_url() const override { return "ws://localhost/test"; }
	void poll() override {
		if (state == STATE_CONNECTING) {
			state = STATE_OPEN;
		}
	}
	State get_ready_state() const override { return state; }
	int get_close_code() const override { return 1000; }
	String get_close_reason() const override { return String(); }
	Error get_packet(const uint8_t **r_buffer, int &r_size) override {
		if (failure_mode == 3) {
			return ERR_CANT_CONNECT;
		}
		static const uint8_t packet[] = { 'h', 'i' };
		*r_buffer = packet;
		r_size = 2;
		packet_available = false;
		return OK;
	}
	Error put_packet(const uint8_t *, int) override { return OK; }
	int get_available_packet_count() const override { return state == STATE_OPEN && packet_available ? 1 : 0; }
	int get_max_packet_size() const override { return 2; }
};
struct SocketFactoryGuard {
	SocketFixturePeer::Factory previous = SocketFixturePeer::exchange_factory(SocketFixturePeer::create_fixture);
	~SocketFactoryGuard() {
		SocketFixturePeer::exchange_factory(previous);
		SocketFixturePeer::failure_mode = 0;
	}
};
Dictionary schema(const String &p_name) {
	Dictionary result;
	result["type"] = p_name;
	return result;
}
TEST_CASE("[ReactNativeBindings][SceneBinding] native signatures remain generic and reject incompatible command types") {
	Node2D *target = memnew(Node2D);
	Ref<RNSceneBinding> resource;
	resource.instantiate();
	resource->set_capability("TransformProbe");
	resource->set_snapshot_method("get_position");
	resource->set_snapshot_schema(schema("Vector2"));
	Dictionary argument;
	argument["name"] = "position";
	argument["value"] = schema("Vector2");
	Array arguments;
	arguments.push_back(argument);
	Dictionary command;
	command["method"] = "set_position";
	command["mode"] = "sync";
	command["arguments"] = arguments;
	command["result"] = schema("void");
	Dictionary commands;
	commands["move"] = command;
	resource->set_commands(commands);
	RNSceneAttachment attachment;
	RNError error;
	CHECK(resource->compile(target, attachment, error));
	argument["value"] = schema("string");
	CHECK_FALSE(resource->compile(target, attachment, error));
	memdelete(target);
}
TEST_CASE("[ReactNativeBindings][Blob] slices pins and bounded reads preserve zero bytes") {
	auto service = std::make_shared<RNBlobService>(32 * 1024 * 1024);
	PackedByteArray bytes;
	bytes.resize(17 * 1024 * 1024 + 3);
	bytes.set(0, 65);
	bytes.set(1, 0);
	bytes.set(bytes.size() - 1, 255);
	RNError error;
	Dictionary descriptor = service->store(bytes, error);
	REQUIRE_FALSE(error.is_set());
	CHECK(service->used_bytes() == uint64_t(bytes.size()));
	PackedByteArray chunk;
	CHECK_FALSE(service->read(descriptor, 0, 1024 * 1024 + 1, chunk, error));
	REQUIRE(service->read(descriptor, 0, 3, chunk, error));
	CHECK(chunk[0] == 65);
	CHECK(chunk[1] == 0);
	REQUIRE(service->pin(descriptor, error));
	Dictionary slice = descriptor.duplicate();
	slice["offset"] = bytes.size() - 2;
	slice["size"] = 2;
	const String id = descriptor["blobId"];
	service->release(id);
	service->release(id);
	REQUIRE(service->read(slice, 0, 2, chunk, error));
	CHECK(chunk[1] == 255);
	CHECK(service->count() == 1);
	service->unpin(id);
	CHECK(service->count() == 0);
	CHECK(service->used_bytes() == 0);
	CHECK_FALSE(service->read(descriptor, 0, 1, chunk, error));
}
TEST_CASE("[ReactNativeBindings][Blob] creation collector reset and zero-size allocation limits") {
	auto service = std::make_shared<RNBlobService>(1024);
	RNError error;
	PackedByteArray bytes;
	bytes.resize(2048);
	CHECK_FALSE(service->create("oversized", bytes, error));
	bytes.resize(4);
	REQUIRE(service->create("small", bytes, error));
	CHECK_FALSE(service->create("small", bytes, error));
	service->release("small");
	CHECK(service->used_bytes() == 0);
	REQUIRE(service->create("collected", PackedByteArray(), error));
	RNTestRuntime runtime;
	runtime.global().setProperty(runtime, "__collectors", jsi::Object::createFromHostObject(runtime, service->collector_provider()));
	runtime.evaluate("globalThis.collector=__collectors.create('collected');");
	runtime.evaluate("collector=null;");
	runtime.collect_garbage();
	service->drain_releases();
	CHECK(service->count() == 0);
	for (int i = 0; i < 4096; ++i) {
		REQUIRE(service->create(String::num_int64(i), PackedByteArray(), error));
	}
	CHECK_FALSE(service->create("overflow", PackedByteArray(), error));
	service->shutdown();
	CHECK(service->count() == 0);
	CHECK_FALSE(service->create("stale", PackedByteArray(), error));
}
TEST_CASE("[ReactNativeBindings][Cookies] host path secure expiry repeated headers and replacement bounds") {
	RNCookieJar jar(4, 1024);
	PackedStringArray headers;
	headers.push_back("Set-Cookie: a=one; Path=/");
	headers.push_back("Set-Cookie: b=two; Path=/inner; Secure");
	headers.push_back("Set-Cookie: expires=soon; Max-Age=2");
	jar.receive("https://example.test/inner/start", headers, 100);
	CHECK(jar.header("https://example.test/inner/a", 101).contains("a=one"));
	CHECK(jar.header("https://example.test/inner/a", 101).begins_with("b=two"));
	CHECK_FALSE(jar.header("http://example.test/inner/a", 101).contains("b=two"));
	CHECK_FALSE(jar.header("https://other.test/inner/a", 101).contains("a=one"));
	CHECK_FALSE(jar.header("https://example.test/inner/a", 103).contains("expires="));
	headers.clear();
	headers.push_back("Set-Cookie: a=replaced; Path=/");
	jar.receive("https://example.test/", headers, 104);
	CHECK(jar.header("https://example.test/", 104) == "a=replaced");
	CHECK(jar.clear());
	CHECK_FALSE(jar.clear());
}
TEST_CASE("[ReactNativeBindings][Settings] immutable snapshots reject bad limits and allow documented zero values") {
	auto project = ProjectSettings::get_singleton();
	const String key = "react_native/network/http/max_queued_requests";
	const Variant previous = project->get_setting(key, 128);
	RNServiceSettings settings;
	RNError error;
	project->set_setting(key, 0);
	REQUIRE(RNServiceSettings::snapshot(settings, error));
	CHECK(settings.limit("network/http/max_queued_requests") == 0);
	project->set_setting(key, 5);
	CHECK(settings.limit("network/http/max_queued_requests") == 0);
	project->set_setting(key, -1);
	CHECK_FALSE(RNServiceSettings::snapshot(settings, error));
	project->set_setting(key, previous);
	const String scale = "react_native/text/font_scale";
	const Variant old_scale = project->get_setting(scale, 1.0);
	project->set_setting(scale, 0.0);
	CHECK_FALSE(RNServiceSettings::snapshot(settings, error));
	project->set_setting(scale, old_scale);
	const String wait = "react_native/rendering/max_frame_wait";
	const Variant old_wait = project->get_setting(wait, 0.5);
	for (const Variant &rejected : { Variant(-0.1), Variant(0.95), Variant("0.5") }) {
		project->set_setting(wait, rejected);
		CHECK_FALSE(RNServiceSettings::snapshot(settings, error));
	}
	project->set_setting(wait, 0.9);
	REQUIRE(RNServiceSettings::snapshot(settings, error));
	CHECK(settings.max_frame_wait == doctest::Approx(0.9));
	project->set_setting(wait, old_wait);
}
TEST_CASE("[ReactNativeBindings][Settings] the application snapshot takes a changed setting before Godot signals the change") {
	ProjectSettings *project = ProjectSettings::get_singleton();
	const String scheme = "react_native/appearance/color_scheme";
	const String follow_system = "react_native/appearance/follow_system";
	const Variant old_scheme = project->get_setting(scheme, "light");
	const Variant old_follow_system = project->get_setting(follow_system, false);
	project->set_setting(follow_system, false);
	project->set_setting(scheme, "light");
	RNGodotApplication application(std::make_shared<RNDisplayReadings>([] { return RNDisplayReadings::Values(); }));
	std::vector<std::string> schemes;
	application.set_event_emitter([&schemes](const std::string &p_name, folly::dynamic p_payload) {
		if (p_name == "appearanceChanged") {
			schemes.push_back(p_payload["colorScheme"].asString());
		}
	});
	application.poll();
	CHECK(application.get_snapshot().color_scheme == "light");
	project->set_setting(scheme, "dark");
	application.poll();
	CHECK(application.get_snapshot().color_scheme == "dark");
	CHECK(schemes == std::vector<std::string>{ "dark" });
	project->set_setting(scheme, old_scheme);
	project->set_setting(follow_system, old_follow_system);
}

TEST_CASE("[ReactNativeBindings][Settings] developer server settings validate and stay off by default") {
	auto project = ProjectSettings::get_singleton();
	RNServiceSettings settings;
	RNError error;
	REQUIRE(RNServiceSettings::snapshot(settings, error));
	CHECK_FALSE(settings.dev_server.enabled);
	CHECK(settings.dev_server.host == "localhost");
	CHECK(settings.dev_server.port == 8081);
	CHECK(settings.dev_server.entry == "index");
	project->set_setting("react_native/dev_server/enabled", true);
	project->set_setting("react_native/dev_server/port", 19000);
	REQUIRE(RNServiceSettings::snapshot(settings, error));
	CHECK(settings.dev_server.enabled);
	CHECK(settings.dev_server.port == 19000);
	project->set_setting("react_native/dev_server/port", 0);
	CHECK_FALSE(RNServiceSettings::snapshot(settings, error));
	CHECK(error.path == "react_native/dev_server");
	project->set_setting("react_native/dev_server/port", 8081);
	project->set_setting("react_native/dev_server/entry", "");
	CHECK_FALSE(RNServiceSettings::snapshot(settings, error));
	project->set_setting("react_native/dev_server/entry", "index");
	project->set_setting("react_native/dev_server/enabled", false);
}

TEST_CASE("[ReactNativeBindings][DevServer] the device identity's SHA-256 accepts an empty update, as OpenSSL does") {
	SHA256_CTX context;
	REQUIRE(SHA256_Init(&context));
	CHECK(SHA256_Update(&context, "", 0) == 1);
	unsigned char digest[SHA256_DIGEST_LENGTH];
	REQUIRE(SHA256_Final(digest, &context));
	CHECK(String::hex_encode_buffer(digest, SHA256_DIGEST_LENGTH) == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
}

TEST_CASE("[ReactNativeBindings][DevServer] Metro bundles are requested for the Godot platform and load from their download") {
	RNDevServerSettings settings;
	settings.host = "127.0.0.1";
	settings.port = 19000;
	settings.entry = "app/index";
	const std::string url = RNDevServer(settings).bundle_url();
	CHECK(String::utf8(url.c_str()).begins_with("http://127.0.0.1:19000/app/index.bundle?platform=godot&dev=true&"));

	const String path = rn_downloaded_resource_path(url);
	DirAccess::make_dir_recursive_absolute(path.get_base_dir());
	Ref<FileAccess> file = FileAccess::open(path, FileAccess::WRITE);
	REQUIRE(file.is_valid());
	file->store_string("globalThis.__downloaded = 1;");
	file.unref();
	CHECK(facebook::react::ResourceLoader::isFile(url));
	CHECK(facebook::react::ResourceLoader::getFileContents(url)->c_str() == std::string("globalThis.__downloaded = 1;"));
	DirAccess::remove_absolute(path);
	CHECK_FALSE(facebook::react::ResourceLoader::isFile(url));
}

namespace {

class RecordingWebSocket : public facebook::react::IWebSocketClient {
public:
	OnMessageCallback on_message;
	std::vector<std::string> sent;
	void setOnClosedCallback(OnClosedCallback &&) noexcept override {}
	void setOnMessageCallback(OnMessageCallback &&p_callback) noexcept override { on_message = std::move(p_callback); }
	void connect(const std::string &, OnConnectCallback &&) override {}
	void close(const std::string &) override {}
	void send(const std::string &p_message) override { sent.push_back(p_message); }
	void ping() override {}
};

} // namespace

TEST_CASE("[ReactNativeBindings][DevServer] DevTools page reloads go to the host and other inspector messages pass through") {
	const std::string reload = R"({"event":"wrappedEvent","payload":{"pageId":"1","wrappedEvent":"{\"id\":7,\"method\":\"Page.reload\",\"params\":{\"ignoreCache\":true}}"}})";
	const std::string evaluate = R"({"event":"wrappedEvent","payload":{"pageId":"1","wrappedEvent":"{\"id\":8,\"method\":\"Runtime.evaluate\"}"}})";
	const std::optional<std::string> reply = facebook::react::rn_inspector_reload_reply(reload);
	REQUIRE(reply.has_value());
	const folly::dynamic message = folly::parseJson(*reply);
	CHECK(message["event"] == "wrappedEvent");
	CHECK(message["payload"]["pageId"] == "1");
	CHECK(folly::parseJson(message["payload"]["wrappedEvent"].getString()) == folly::parseJson(R"({"id":7,"result":{}})"));
	CHECK_FALSE(facebook::react::rn_inspector_reload_reply(evaluate).has_value());
	CHECK_FALSE(facebook::react::rn_inspector_reload_reply(R"({"event":"getPages"})").has_value());
	CHECK_FALSE(facebook::react::rn_inspector_reload_reply("not json").has_value());

	RecordingWebSocket *socket = nullptr;
	int reloads = 0;
	auto factory = facebook::react::rn_inspector_web_socket_client_factory([&socket] {
		auto created = std::make_unique<RecordingWebSocket>();
		socket = created.get();
		return created; },
			[&reloads] { ++reloads; });
	std::unique_ptr<facebook::react::IWebSocketClient> client = factory();
	std::vector<std::string> received;
	client->setOnMessageCallback([&received](const std::string &p_message) { received.push_back(p_message); });
	REQUIRE(socket != nullptr);
	socket->on_message(evaluate);
	socket->on_message(reload);
	CHECK(received == std::vector<std::string>{ evaluate });
	CHECK(socket->sent == std::vector<std::string>{ *reply });
	CHECK(reloads == 1);
}

TEST_CASE("[ReactNativeBindings][HTTP] redirects resolve query fragment relative paths and dot segments") {
	const String base = "https://example.test/foo/bar?old=1";
	const std::pair<const char *, const char *> cases[] = {
		{ "?page=2", "/foo/bar?page=2" },
		{ "#section", "/foo/bar?old=1#section" },
		{ "", "/foo/bar?old=1" },
		{ "next", "/foo/next" },
		{ "../next", "/next" },
		{ "./next?query=/../value", "/foo/next?query=/../value" },
		{ "/a/../b//c", "/b//c" },
		{ "/.", "/" },
		{ "/..", "/" },
		{ "%2e%2e/next", "/foo/%2e%2e/next" },
	};
	String resolved;
	for (const auto &entry : cases) {
		REQUIRE(RNParsedURL::resolve(base, entry.first, resolved));
		CHECK(resolved == "https://example.test:443" + String(entry.second));
	}
	REQUIRE(RNParsedURL::resolve("https://example.test/", "next", resolved));
	CHECK(resolved == "https://example.test:443/next");
	REQUIRE(RNParsedURL::resolve(base, "//other.test/a", resolved));
	CHECK(resolved == "https://other.test:443/a");
	REQUIRE(RNParsedURL::resolve(base, "http://other.test?x=1", resolved));
	CHECK(resolved == "http://other.test:80/?x=1");
	REQUIRE(RNParsedURL::resolve("http://[::1]/a", "b", resolved));
	CHECK(resolved == "http://[::1]:80/b");
	CHECK_FALSE(RNParsedURL::resolve(base, "mailto:other.test", resolved));
}
TEST_CASE("[ReactNativeBindings][Settings] HTTP response reservations fit the aggregate buffer ceiling") {
	auto project = ProjectSettings::get_singleton();
	const String key = "react_native/network/http/max_buffered_bytes";
	const Variant previous = project->get_setting(key, 32 * 1024 * 1024);
	const int64_t body_limit = project->get_setting("react_native/network/http/max_body_bytes", 8 * 1024 * 1024);
	RNServiceSettings settings;
	RNError error;
	project->set_setting(key, body_limit - 1);
	CHECK_FALSE(RNServiceSettings::snapshot(settings, error));
	CHECK(error.code == RNErrorCode::VALIDATION);
	CHECK(error.path == "react_native/network/http/max_body_bytes");
	project->set_setting(key, body_limit);
	CHECK(RNServiceSettings::snapshot(settings, error));
	project->set_setting(key, previous);
}
TEST_CASE("[ReactNativeBindings][WebSocket] sockets report open before their first message") {
	SocketFactoryGuard guard;
	RNServiceSettings settings;
	RNError error;
	REQUIRE(RNServiceSettings::snapshot(settings, error));
	RNWebSocketHub hub(nullptr, settings);
	std::vector<std::string> events;
	hub.set_event_emitter([&events](const std::string &p_name, folly::dynamic) { events.push_back(p_name); });
	hub.connect(123, "ws://localhost/test", PackedStringArray(), PackedStringArray());
	hub.process_frame();
	hub.process_frame();
	CHECK(events == std::vector<std::string>({ "websocketOpen", "websocketMessage" }));
	hub.shutdown();
}
TEST_CASE("[ReactNativeBindings][Cookies] Domain attributes cannot cross registrants or shared hosting tenants") {
	RNCookieJar jar(8, 4096);
	for (const String &host : { String("attacker.co.uk"), String("tenant.github.io"), String("sub.example.test") }) {
		PackedStringArray headers;
		headers.push_back("Set-Cookie: attack=one; Domain=" + host.substr(host.find(".") + 1) + "; Path=/");
		headers.push_back("Set-Cookie: exact=two; Domain=" + host + "; Path=/");
		headers.push_back("Set-Cookie: local=three; Path=/");
		jar.receive("https://" + host + "/", headers, 100);
		CHECK(jar.header("https://" + host + "/", 100) == "local=three");
		CHECK(jar.header("https://victim.co.uk/", 100).is_empty());
		CHECK(jar.header("https://other.github.io/", 100).is_empty());
		CHECK(jar.header("https://child." + host + "/", 100).is_empty());
		jar.clear();
	}
}
TEST_CASE("[ReactNativeBindings][WebSocket] failed handshakes and inbound errors report one failure and release the peer") {
	SocketFactoryGuard guard;
	SUBCASE("closed handshake") {
		SocketFixturePeer::failure_mode = 1;
	}
	SUBCASE("immediate connect failure") {
		SocketFixturePeer::failure_mode = 2;
	}
	SUBCASE("inbound packet failure") {
		SocketFixturePeer::failure_mode = 3;
	}
	RNServiceSettings settings;
	RNError error;
	REQUIRE(RNServiceSettings::snapshot(settings, error));
	RNWebSocketHub hub(nullptr, settings);
	std::vector<std::string> events;
	hub.set_event_emitter([&events](const std::string &p_name, folly::dynamic) { events.push_back(p_name); });
	hub.connect(123, "ws://localhost/test", PackedStringArray(), PackedStringArray());
	for (int i = 0; i < 3; ++i) {
		hub.process_frame();
	}
	CHECK(std::count(events.begin(), events.end(), "websocketFailed") == 1);
	CHECK(std::count(events.begin(), events.end(), "websocketClosed") == 0);
	CHECK(hub.get_socket_count() == 0);
}
struct SceneFixture {
	ReactNativeRootView *root = memnew(ReactNativeRootView);
	std::vector<std::function<void()>> posted;
	std::shared_ptr<RNSceneBindings> scenes = std::make_shared<RNSceneBindings>([this](std::function<void()> p_task) { posted.push_back(std::move(p_task)); }, [this](int p_root_tag) { return p_root_tag == 11 ? root : nullptr; });
	// Runs what the bindings posted, as the host's main-thread queue does once the scene has processed.
	void run_posted() {
		std::vector<std::function<void()>> tasks;
		tasks.swap(posted);
		for (const std::function<void()> &task : tasks) {
			task();
		}
	}
	std::vector<Variant> changes;
	SceneFixture() {
		scenes->add_emitter([this](const Variant &p_change) {
			changes.push_back(p_change);
			return true;
		});
	}
	~SceneFixture() {
		scenes->shutdown();
		memdelete(root);
	}
};
TEST_CASE("[ReactNativeBindings][SceneBinding] signals publish ordered changes and replacements issue new handles") {
	SceneFixture fixture;
	Ref<Resource> target;
	target.instantiate();
	Ref<RNSceneBinding> resource;
	resource.instantiate();
	resource->set_capability("ResourceProbe");
	resource->set_snapshot_method("get_path");
	resource->set_snapshot_schema(schema("string"));
	Dictionary payload_schema = schema("record");
	payload_schema["fields"] = Dictionary();
	Dictionary signal;
	signal["event"] = "updated";
	signal["arguments"] = Array();
	signal["payload"] = payload_schema;
	Dictionary signals;
	signals["changed"] = signal;
	resource->set_signals(signals);
	REQUIRE(fixture.root->attach_scene_binding(target.ptr(), resource).is_empty());
	fixture.scenes->listen(11);
	Dictionary before;
	RNError error;
	REQUIRE(fixture.scenes->get_binding(11, before, error));
	CHECK(bool(before["ready"]));
	fixture.changes.clear();
	target->emit_changed();
	REQUIRE(fixture.changes.size() == 1);
	const Dictionary updated = fixture.changes[0];
	CHECK(updated["event"] == Variant("updated"));
	CHECK(updated["binding"] == before["binding"]);
	CHECK(int64_t(updated["sequence"]) > int64_t(before["sequence"]));
	REQUIRE(fixture.root->attach_scene_binding(target.ptr(), resource).is_empty());
	fixture.scenes->binding_changed(11);
	REQUIRE(fixture.changes.size() == 2);
	const Dictionary replaced = fixture.changes[1];
	CHECK(bool(replaced["ready"]));
	CHECK(replaced["binding"] != before["binding"]);
	Dictionary unknown;
	CHECK_FALSE(fixture.scenes->get_binding(21, unknown, error));
	CHECK(error.code == RNErrorCode::STALE_HANDLE);
}
TEST_CASE("[ReactNativeBindings][SceneBinding] a watched binding sends one snapshot per frame in which it changed") {
	SceneFixture fixture;
	Ref<Resource> target;
	target.instantiate();
	target->set_path_cache("res://watched.tres");
	Ref<RNSceneBinding> resource;
	resource.instantiate();
	resource->set_capability("ResourceProbe");
	resource->set_snapshot_method("get_path");
	resource->set_snapshot_schema(schema("string"));
	Dictionary payload_schema = schema("record");
	payload_schema["fields"] = Dictionary();
	Dictionary signal;
	signal["event"] = "updated";
	signal["arguments"] = Array();
	signal["payload"] = payload_schema;
	Dictionary signals;
	signals["changed"] = signal;
	resource->set_signals(signals);
	REQUIRE(fixture.root->attach_scene_binding(target.ptr(), resource).is_empty());
	const auto snapshots = [&fixture] {
		std::vector<Dictionary> result;
		for (const Variant &change : fixture.changes) {
			if (Dictionary(change)["event"] == Variant("snapshot")) {
				result.push_back(change);
			}
		}
		return result;
	};
	fixture.scenes->watch(11);
	fixture.run_posted();
	REQUIRE(snapshots().size() == 1);
	CHECK(bool(snapshots()[0]["ready"]));
	CHECK(Dictionary(snapshots()[0]["snapshot"])["payload"] == Variant("res://watched.tres"));
	target->emit_changed();
	target->emit_changed();
	fixture.run_posted();
	CHECK(snapshots().size() == 2);
	fixture.run_posted();
	CHECK(snapshots().size() == 2);
	fixture.scenes->unwatch(11);
	target->emit_changed();
	fixture.run_posted();
	CHECK(snapshots().size() == 2);
	CHECK(fixture.scenes->watch_count() == 0);
}
TEST_CASE("[ReactNativeBindings][SceneBinding] a snapshot without Objects, int64 or defaults exports one copy of the script's value") {
	SceneFixture fixture;
	Ref<JSON> target;
	target.instantiate();
	Dictionary item_fields;
	item_fields["id"] = schema("string");
	item_fields["quantity"] = schema("integer");
	Dictionary item = schema("record");
	item["fields"] = item_fields;
	Dictionary items = schema("array");
	items["element"] = item;
	Dictionary fields;
	fields["title"] = schema("string");
	fields["items"] = items;
	Dictionary state = schema("record");
	state["fields"] = fields;
	Ref<RNSceneBinding> resource;
	resource.instantiate();
	resource->set_capability("JsonProbe");
	resource->set_snapshot_method("get_data");
	resource->set_snapshot_schema(state);
	Dictionary potion;
	potion["id"] = "potion";
	potion["quantity"] = 3;
	Array list;
	list.push_back(potion);
	Dictionary data;
	data["title"] = "Bag";
	data["items"] = list;
	target->set_data(data);
	REQUIRE(fixture.root->attach_scene_binding(target.ptr(), resource).is_empty());
	const auto last_snapshot = [&fixture] {
		for (int i = fixture.changes.size() - 1; i >= 0; --i) {
			const Dictionary change = fixture.changes[i];
			if (change["event"] == Variant("snapshot")) {
				return change;
			}
		}
		return Dictionary();
	};
	fixture.scenes->watch(11);
	fixture.run_posted();
	const Dictionary exported = Dictionary(last_snapshot()["snapshot"])["payload"];
	Dictionary expected_potion;
	expected_potion["id"] = "potion";
	expected_potion["quantity"] = 3;
	Dictionary expected;
	expected["title"] = "Bag";
	expected["items"] = Array({ expected_potion });
	CHECK(exported.recursive_equal(expected, 0));

	potion["quantity"] = 2;
	list.push_back(potion.duplicate());
	data["title"] = "Empty bag";
	CHECK(exported.recursive_equal(expected, 0));

	Array crowded;
	for (int i = 0; i < 4097; ++i) {
		crowded.push_back(expected_potion);
	}
	Dictionary over;
	over["title"] = "Crowded bag";
	over["items"] = crowded;
	fixture.scenes->unwatch(11);
	target->set_data(over);
	fixture.scenes->watch(11);
	fixture.run_posted();
	CHECK(Dictionary(last_snapshot()["error"])["code"] == Variant(String(RNErrorCode::LIMIT)));
}
Dictionary exported_snapshot(const Dictionary &p_schema, const Variant &p_data) {
	SceneFixture fixture;
	Ref<JSON> target;
	target.instantiate();
	target->set_data(p_data);
	Ref<RNSceneBinding> resource;
	resource.instantiate();
	resource->set_capability("JsonProbe");
	resource->set_snapshot_method("get_data");
	resource->set_snapshot_schema(p_schema);
	REQUIRE(fixture.root->attach_scene_binding(target.ptr(), resource).is_empty());
	fixture.scenes->watch(11);
	fixture.run_posted();
	REQUIRE(fixture.changes.size() == 1);
	return Dictionary(Dictionary(Dictionary(fixture.changes[0])["snapshot"])["payload"]);
}
TEST_CASE("[ReactNativeBindings][SceneBinding] a snapshot with only a nested int64 or only a nested default still exports wrapped or filled in") {
	Dictionary counts = schema("array");
	counts["element"] = schema("int64");
	Dictionary counted_fields;
	counted_fields["counts"] = counts;
	Dictionary counted = schema("record");
	counted["fields"] = counted_fields;
	Dictionary count_data;
	count_data["counts"] = Array({ 7 });
	Dictionary wrapped;
	wrapped["$godot"] = "int64";
	wrapped["value"] = "7";
	Dictionary expected_counts;
	expected_counts["counts"] = Array({ wrapped });
	CHECK(exported_snapshot(counted, count_data).recursive_equal(expected_counts, 0));

	Dictionary label = schema("string");
	label["default"] = "none";
	Dictionary detail_fields;
	detail_fields["label"] = label;
	Dictionary detail = schema("record");
	detail["fields"] = detail_fields;
	Dictionary detailed_fields;
	detailed_fields["detail"] = detail;
	Dictionary detailed = schema("record");
	detailed["fields"] = detailed_fields;
	Dictionary detail_data;
	detail_data["detail"] = Dictionary();
	Dictionary filled;
	filled["label"] = "none";
	Dictionary expected_detail;
	expected_detail["detail"] = filled;
	CHECK(exported_snapshot(detailed, detail_data).recursive_equal(expected_detail, 0));
}
Ref<RNSceneBinding> resource_signal_binding() {
	Ref<RNSceneBinding> resource;
	resource.instantiate();
	resource->set_capability("ResourceProbe");
	resource->set_snapshot_method("get_path");
	resource->set_snapshot_schema(schema("string"));
	Dictionary payload_schema = schema("record");
	payload_schema["fields"] = Dictionary();
	Dictionary signal;
	signal["event"] = "updated";
	signal["arguments"] = Array();
	signal["payload"] = payload_schema;
	Dictionary signals;
	signals["changed"] = signal;
	resource->set_signals(signals);
	return resource;
}
TEST_CASE("[ReactNativeBindings][SceneBinding] listening alone connects a root's or a module's signals") {
	ReactNativeRootView *root = memnew(ReactNativeRootView);
	Ref<Resource> target;
	target.instantiate();
	REQUIRE(root->attach_scene_binding(target.ptr(), resource_signal_binding()).is_empty());
	auto scenes = std::make_shared<RNSceneBindings>([](std::function<void()>) {}, [root](int p_root_tag) { return p_root_tag == 11 ? root : nullptr; }, [root](const String &p_module) { return p_module == "Probe" ? root->get_scene_attachment() : nullptr; });
	Vector<String> events;
	scenes->add_emitter([&events](const Variant &p_change) {
		events.push_back(Dictionary(p_change)["event"]);
		return true;
	});
	for (const RNBindingScope &scope : { RNBindingScope(11), RNBindingScope::of_module("Probe") }) {
		events.clear();
		scenes->listen(scope);
		target->emit_changed();
		CHECK(events == Vector<String>({ "ready", "updated" }));
		scenes->unlisten(scope);
	}
	scenes->shutdown();
	memdelete(root);
}
TEST_CASE("[ReactNativeBindings][SceneBinding] signal events reach JavaScript only while their scope is listened to") {
	SceneFixture fixture;
	Ref<Resource> target;
	target.instantiate();
	target->set_path_cache("res://listened.tres");
	Ref<RNSceneBinding> resource;
	resource.instantiate();
	resource->set_capability("ResourceProbe");
	resource->set_snapshot_method("get_path");
	resource->set_snapshot_schema(schema("string"));
	Dictionary payload_schema = schema("record");
	payload_schema["fields"] = Dictionary();
	Dictionary signal;
	signal["event"] = "updated";
	signal["arguments"] = Array();
	signal["payload"] = payload_schema;
	Dictionary signals;
	signals["changed"] = signal;
	resource->set_signals(signals);
	REQUIRE(fixture.root->attach_scene_binding(target.ptr(), resource).is_empty());
	const auto events = [&fixture] {
		Vector<String> result;
		for (const Variant &change : fixture.changes) {
			result.push_back(Dictionary(change)["event"]);
		}
		fixture.changes.clear();
		return result;
	};
	fixture.scenes->watch(11);
	fixture.run_posted();
	CHECK(events() == Vector<String>({ "snapshot" }));

	target->emit_changed();
	fixture.run_posted();
	CHECK(events() == Vector<String>({ "snapshot" }));

	fixture.scenes->listen(11);
	fixture.scenes->listen(11);
	CHECK(fixture.scenes->listen_count() == 1);
	target->emit_changed();
	fixture.run_posted();
	CHECK(events() == Vector<String>({ "updated", "snapshot" }));

	fixture.scenes->unlisten(11);
	target->emit_changed();
	fixture.run_posted();
	CHECK(events() == Vector<String>({ "updated", "snapshot" }));
	fixture.scenes->unlisten(11);
	CHECK(fixture.scenes->listen_count() == 0);
	target->emit_changed();
	fixture.run_posted();
	CHECK(events() == Vector<String>({ "snapshot" }));

	fixture.scenes->listen(11);
	fixture.scenes->close_scope(11);
	CHECK(fixture.scenes->listen_count() == 0);
	fixture.scenes->unlisten(11);
	CHECK(fixture.scenes->listen_count() == 0);
}
void record_alert(const String &p_request, const Variant &, const Dictionary &, Array p_requests) {
	p_requests.push_back(p_request);
}
TEST_CASE("[ReactNativeBindings][Alerts] custom presentations without a presenter bubble and stale replies are rejected") {
	ReactNativeRootView *root = memnew(ReactNativeRootView);
	Array requests;
	root->set_alert_handler(callable_mp_static(&record_alert).bind(requests));
	Dictionary button;
	button["text"] = "OK";
	button["style"] = "default";
	Dictionary payload;
	payload["title"] = "Test";
	payload["message"] = "Message";
	payload["cancelable"] = false;
	payload["buttons"] = Array({ button });
	Dictionary settled;
	RNError failure;
	GodotAlerts::get_singleton()->request(root, 11, payload, "custom", [&](const Dictionary &p_result, const RNError &p_error) {
		settled = p_result;
		failure = p_error;
	});
	MessageQueue::get_singleton()->flush();
	REQUIRE(requests.size() == 1);
	Dictionary result;
	result["buttonId"] = 0;
	result["dismissed"] = false;
	RNError error;
	CHECK_FALSE(GodotAlerts::get_singleton()->reply(11, requests[0], result, error));
	CHECK(error.code == RNErrorCode::CANCELLED);
	CHECK(root->complete_alert(requests[0], result));
	CHECK(settled == result);
	CHECK_FALSE(failure.is_set());
	GodotAlerts::get_singleton()->request(nullptr, 21, payload, "native", [&](const Dictionary &, const RNError &p_error) { failure = p_error; });
	CHECK(failure.code == RNErrorCode::CANCELLED);
	memdelete(root);
}
TEST_CASE("[ReactNativeBindings][Blob] collecting one wrapper preserves live sibling collectors and native pins") {
	auto service = std::make_shared<RNBlobService>(1024);
	PackedByteArray bytes;
	bytes.push_back(65);
	bytes.push_back(0);
	bytes.push_back(66);
	RNError error;
	Dictionary data = service->store(bytes, error);
	REQUIRE_FALSE(error.is_set());
	const String id = data["blobId"];
	RNTestRuntime runtime;
	runtime.global().setProperty(runtime, "__collectors", jsi::Object::createFromHostObject(runtime, service->collector_provider()));
	runtime.global().setProperty(runtime, "blobId", jsi::String::createFromUtf8(runtime, id.utf8().get_data()));
	runtime.evaluate("globalThis.first=__collectors.create(blobId);globalThis.second=__collectors.create(blobId);");
	runtime.evaluate("first=null;");
	runtime.collect_garbage();
	service->drain_releases();
	CHECK(service->count() == 1);
	PackedByteArray chunk;
	CHECK(service->read(data, 0, 3, chunk, error));
	CHECK(chunk == bytes);
	runtime.evaluate("second=null;");
	runtime.collect_garbage();
	CHECK(service->has_pending_work());
	runtime.evaluate("globalThis.replacement=__collectors.create(blobId);");
	service->drain_releases();
	CHECK(service->count() == 1);
	CHECK(service->read(data, 0, 3, chunk, error));
	REQUIRE(service->pin(data, error));
	runtime.evaluate("replacement=null;");
	runtime.collect_garbage();
	service->drain_releases();
	CHECK(service->count() == 1);
	CHECK(service->read(data, 0, 3, chunk, error));
	service->unpin(id);
	CHECK(service->count() == 0);
	CHECK(service->used_bytes() == 0);
}
TEST_CASE("[ReactNativeBindings][Cookies] oversized replacements preserve valid entries and explicit expiry still deletes") {
	RNCookieJar jar(4, 128);
	jar.receive("https://example.test/", { "Set-Cookie: session=good; Path=/" }, 100);
	for (const String &suffix : { String(), String("; Max-Age=100"), String("; Expires=Wed, 09 Jun 2032 10:18:14 GMT") }) {
		jar.receive("https://example.test/", { "Set-Cookie: session=" + String("x").repeat(256) + "; Path=/" + suffix }, 101);
		CHECK(jar.header("https://example.test/", 101) == "session=good");
	}
	jar.receive("https://example.test/", { "Set-Cookie: other=kept; Path=/" }, 102);
	CHECK(jar.header("https://example.test/", 102) == "other=kept");
	jar.receive("https://example.test/", { "Set-Cookie: other=" + String("x").repeat(256) + "; Path=/; Max-Age=0" }, 103);
	CHECK(jar.header("https://example.test/", 103).is_empty());
	jar.receive("https://example.test/", { "Set-Cookie: short=old; Path=/", "Set-Cookie: short=new; Path=/" }, 104);
	CHECK(jar.header("https://example.test/", 104) == "short=new");
}

TEST_CASE("[ReactNativeBindings][Cookies] insecure cookies cannot replace delete or overlay live Secure cookies") {
	RNCookieJar jar(32, 4096);
	jar.receive("https://example.test/login", { "Set-Cookie: session=good; Secure; Path=/login" }, 100);
	for (const String &header : { String("Set-Cookie: session=evil; Path=/login"), String("Set-Cookie: session=deleted; Path=/login; Max-Age=0"), String("Set-Cookie: session=child; Path=/login/en"), String("Set-Cookie: session=child; Path=/login/en; Max-Age=0") }) {
		jar.receive("http://example.test/login", { header }, 101);
		CHECK(jar.header("https://example.test/login/en", 101) == "session=good");
	}
	jar.receive("http://child.example.test/login", { "Set-Cookie: session=child; Path=/login" }, 101);
	CHECK(jar.header("https://child.example.test/login", 101).is_empty());
	jar.receive("http://other.test/login", { "Set-Cookie: session=other; Path=/login" }, 101);
	CHECK(jar.header("http://other.test/login", 101) == "session=other");
	jar.receive("http://example.test/", { "Set-Cookie: session=wide; Path=/", "Set-Cookie: session=unrelated; Path=/login-other" }, 101);
	CHECK(jar.header("https://example.test/login/en", 101) == "session=good; session=wide");
	CHECK(jar.header("http://example.test/login-other", 101) == "session=unrelated; session=wide");
	jar.receive("https://example.test/login", { "Set-Cookie: session=replaced; Path=/login" }, 102);
	CHECK(jar.header("https://example.test/login", 102) == "session=replaced; session=wide");
	jar.receive("https://example.test/", { "Set-Cookie: expired=old; Secure; Path=/; Max-Age=1" }, 100);
	jar.receive("http://example.test/", { "Set-Cookie: expired=new; Path=/" }, 102);
	CHECK(jar.header("http://example.test/", 102) == "session=wide; expired=new");
	jar.receive("https://example.test/", { "Set-Cookie: root=good; Secure; Path=/" }, 102);
	jar.receive("http://example.test/", { "Set-Cookie: root=deleted; Path=/; Max-Age=0", "Set-Cookie: root=child; Path=/child" }, 103);
	CHECK(jar.header("https://example.test/child", 103) == "session=wide; expired=new; root=good");
}

TEST_CASE("[ReactNativeBindings][Cookies] secure prefixes reject insecure replacements and require an explicit root path") {
	RNCookieJar jar(32, 4096);
	jar.receive("https://example.test/", { "Set-Cookie: __Host-session=good; Secure; Path=/", "Set-Cookie: __Secure-token=good; Secure; Path=/" }, 100);
	const String expected = "__Host-session=good; __Secure-token=good";
	REQUIRE(jar.header("https://example.test/", 100) == expected);
	for (const String &header : { String("Set-Cookie: __Host-session=evil; Path=/"), String("Set-Cookie: __Host-session=gone; Path=/; Max-Age=0"), String("Set-Cookie: __Secure-token=evil; Path=/"), String("Set-Cookie: __Secure-token=evil; Secure; Path=/") }) {
		jar.receive("http://example.test/", { header }, 101);
		CHECK(jar.header("https://example.test/", 101) == expected);
	}
	for (const String &header : { String("Set-Cookie: __Host-session=evil; Path=/"), String("Set-Cookie: __Host-session=evil; Secure"), String("Set-Cookie: __Host-session=evil; Secure; Path=/inner"), String("Set-Cookie: __Host-session=evil; Secure; Domain=example.test; Path=/"), String("Set-Cookie: __Host-session=evil; Secure; Path=invalid"), String("Set-Cookie: __Secure-token=evil; Path=/"), String("Set-Cookie: __hOsT-mixed=evil; Secure"), String("Set-Cookie: __sEcUrE-mixed=evil") }) {
		jar.receive("https://example.test/", { header }, 102);
		CHECK(jar.header("https://example.test/", 102) == expected);
	}
	CHECK(jar.header("http://example.test/", 102).is_empty());
	jar.receive("https://example.test/", { "Set-Cookie: __Host-session=new; Secure; Path=/", "Set-Cookie: __hOsT-mixed=valid; Secure; Path=/", "Set-Cookie: __sEcUrE-mixed=valid; Secure; Path=/" }, 103);
	CHECK(jar.header("https://example.test/", 103).contains("__Host-session=new"));
	CHECK(jar.header("https://example.test/", 103).contains("__hOsT-mixed=valid"));
	CHECK(jar.header("https://example.test/", 103).contains("__sEcUrE-mixed=valid"));
	jar.receive("https://example.test/", { "Set-Cookie: __Host-session=deleted; Secure; Path=/; Max-Age=0" }, 104);
	CHECK_FALSE(jar.header("https://example.test/", 104).contains("__Host-session="));
}
TEST_CASE("[ReactNativeBindings][SceneBinding][SceneTree] Object commands resolve root-scoped capabilities and wrap native results") {
	SceneFixture fixture;
	Node2D *target = memnew(Node2D);
	Node *child = memnew(Node);
	target->add_child(child);
	SceneTree::get_singleton()->get_root()->add_child(target);
	Ref<RNSceneBinding> resource;
	resource.instantiate();
	resource->set_capability("TreeProbe");
	resource->set_snapshot_method("get_parent");
	Dictionary object_schema = schema("Object");
	object_schema["capability"] = "TreeNode";
	resource->set_snapshot_schema(object_schema);
	Dictionary object_argument;
	object_argument["name"] = "node";
	object_argument["value"] = object_schema;
	Dictionary ancestor;
	ancestor["method"] = "is_ancestor_of";
	ancestor["mode"] = "sync";
	ancestor["arguments"] = Array({ object_argument });
	ancestor["result"] = schema("boolean");
	Dictionary index_argument;
	index_argument["name"] = "index";
	index_argument["value"] = schema("integer");
	Dictionary internal_argument;
	internal_argument["name"] = "include_internal";
	internal_argument["value"] = schema("boolean");
	internal_argument["optional"] = true;
	Dictionary get_child;
	get_child["method"] = "get_child";
	get_child["mode"] = "sync";
	get_child["arguments"] = Array({ index_argument, internal_argument });
	get_child["result"] = object_schema;
	Dictionary commands;
	commands["ancestor"] = ancestor;
	commands["child"] = get_child;
	get_child = get_child.duplicate();
	get_child["mode"] = "queued";
	commands["childAsync"] = get_child;
	resource->set_commands(commands);
	REQUIRE(fixture.root->attach_scene_binding(target, resource).is_empty());
	RNError error;
	Dictionary binding;
	REQUIRE(fixture.scenes->get_binding(11, binding, error));
	const String handle = binding["binding"];
	Variant child_handle;
	REQUIRE(fixture.scenes->invoke(11, handle, "child", Array({ 0 }), false, child_handle, error));
	Variant snapshot;
	REQUIRE(fixture.scenes->invoke(11, handle, StringName(), Array(), false, snapshot, error));
	const Dictionary parent_handle = Dictionary(snapshot)["payload"];
	CHECK(Dictionary(child_handle)["$godot"] == Variant("Object"));
	CHECK(parent_handle["$godot"] == Variant("Object"));
	const Variant child_token = Dictionary(child_handle)["handle"];
	Variant is_ancestor;
	REQUIRE(fixture.scenes->invoke(11, handle, "ancestor", Array({ child_token }), false, is_ancestor, error));
	CHECK(bool(is_ancestor));
	REQUIRE(fixture.scenes->invoke(11, handle, "ancestor", Array({ parent_handle["handle"] }), false, is_ancestor, error));
	CHECK_FALSE(bool(is_ancestor));
	CHECK_FALSE(fixture.scenes->invoke(11, handle, "child", Array({ 0 }), true, child_handle, error));
	CHECK(error.code == RNErrorCode::VALIDATION);
	error = RNError();
	Variant async_child;
	REQUIRE(fixture.scenes->invoke(11, handle, "childAsync", Array({ 0 }), true, async_child, error));
	CHECK(Dictionary(async_child)["handle"] == Dictionary(child_handle)["handle"]);
	memdelete(child);
	CHECK_FALSE(fixture.scenes->invoke(11, handle, "ancestor", Array({ child_token }), false, is_ancestor, error));
	CHECK(error.code == RNErrorCode::OBJECT_GONE);
	memdelete(target);
}
TEST_CASE("[ReactNativeBindings][HTTP][SceneTree] immediate native start failures settle and leave no pending work") {
	RNServiceSettings settings;
	RNError error;
	REQUIRE(RNServiceSettings::snapshot(settings, error));
	RNHTTPService *service = memnew(RNHTTPService(settings));
	SceneTree::get_singleton()->get_root()->add_child(service);
	int failures = 0;
	for (int i = 0; i < 20; ++i) {
		RNHTTPRequest request;
		request.url = "http://localhost?unused:invalid";
		request.method = "GET";
		ERR_PRINT_OFF;
		service->submit(request, [&failures](RNHTTPResponse p_response) { failures += p_response.error.is_set() ? 1 : 0; }, error);
		service->process_requests();
		ERR_PRINT_ON;
		MessageQueue::get_singleton()->flush();
		CHECK_FALSE(service->has_pending_work());
	}
	CHECK(failures == 20);
	service->shutdown();
	memdelete(service);
}
TEST_CASE("[ReactNativeBindings][HTTP][SceneTree] requests submitted before the service enters the tree wait for it") {
	RNServiceSettings settings;
	RNError error;
	REQUIRE(RNServiceSettings::snapshot(settings, error));
	RNHTTPService *service = memnew(RNHTTPService(settings));
	int failures = 0;
	RNHTTPRequest request;
	request.url = "http://localhost?unused:invalid";
	CHECK(service->submit(request, [&failures](RNHTTPResponse p_response) { failures += p_response.error.is_set() ? 1 : 0; }, error) != 0);
	service->process_requests();
	CHECK(service->has_pending_work());
	CHECK(failures == 0);
	SceneTree::get_singleton()->get_root()->add_child(service);
	ERR_PRINT_OFF;
	service->process_requests();
	ERR_PRINT_ON;
	MessageQueue::get_singleton()->flush();
	CHECK_FALSE(service->has_pending_work());
	CHECK(failures == 1);
	service->shutdown();
	memdelete(service);
}
TEST_CASE("[ReactNativeBindings][HTTP][SceneTree] a draining developer-server download holds budget without overdrawing it") {
	RNServiceSettings settings;
	RNError error;
	REQUIRE(RNServiceSettings::snapshot(settings, error));
	RNHTTPService *service = memnew(RNHTTPService(settings));
	SceneTree::get_singleton()->get_root()->add_child(service);
	// A server that accepts connections and never answers keeps requests in flight.
	Ref<TCPServer> server;
	server.instantiate();
	REQUIRE(server->listen(0, IPAddress("127.0.0.1")) == OK);
	const String url = vformat("http://127.0.0.1:%d/", server->get_local_port());
	const auto http = [service]() { return Dictionary(service->stats()); };
	const int filling = int(settings.limit("network/http/max_buffered_bytes") / settings.limit("network/http/max_body_bytes"));
	for (int i = 0; i < filling; ++i) {
		RNHTTPRequest request;
		request.url = url;
		REQUIRE(service->submit(request, [](RNHTTPResponse) {}, error) != 0);
	}
	RNHTTPRequest download;
	download.url = url;
	download.tooling = true;
	const uint64_t download_id = service->submit(download, [](RNHTTPResponse) {}, error);
	REQUIRE(download_id != 0);
	service->process_requests();
	REQUIRE(int(http()["active"]) == filling + 1);

	service->cancel(download_id);
	MessageQueue::get_singleton()->flush();
	CHECK(int(http()["draining"]) == 1);
	RNHTTPRequest late;
	late.url = url;
	REQUIRE(service->submit(late, [](RNHTTPResponse) {}, error) != 0);
	service->process_requests();
	CHECK(int(http()["active"]) == filling);
	CHECK(int(http()["queued"]) == 1);

	server->stop();
	ERR_PRINT_OFF;
	service->shutdown();
	ERR_PRINT_ON;
	memdelete(service);
}
} //namespace TestRNServices
void rn_force_link_service_tests() {}

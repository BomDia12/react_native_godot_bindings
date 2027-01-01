#include "rn_host_instance.h"

#include "../components/rn_godot_scene_component_view.h"
#include "../components/rn_image_component_view.h"
#include "../components/rn_paragraph_component_view.h"
#include "../components/rn_presentation_component_views.h"
#include "../components/rn_progress_component_views.h"
#include "../components/rn_rich_text_component_view.h"
#include "../components/rn_scroll_component_view.h"
#include "../components/rn_slider_component_view.h"
#include "../components/rn_small_component_views.h"
#include "../components/rn_text_input_component_view.h"
#include "../components/rn_text_shaper.h"
#include "../components/rn_theme_metrics.h"
#include "../components/rn_video_component_view.h"
#include "../components/rn_view_component_view.h"
#include "../components/rn_viewport_component_view.h"
#include "../godot_compat.h"
#include "../input/rn_input_router.h"
#include "../interop/rn_dynamic.h"
#include "../interop/rn_value_codec.h"
#include "../mounting/rn_mounting_manager.h"
#include "../native_modules/rn_blob_service.h"
#include "../native_modules/rn_http_service.h"
#include "../native_modules/rn_image_manager.h"
#include "../native_modules/rn_image_service.h"
#include "../native_modules/rn_tls.h"
#include "../root_view/react_native_root_view.h"
#include "../turbomodules/rn_godot_alerts.h"
#include "../turbomodules/rn_godot_host_module.h"
#include "../turbomodules/rn_godot_turbo_module_provider.h"
#include "../turbomodules/rn_image_loader.h"
#include "rn_animation_clock.h"
#include "rn_dev_server.h"
#include "rn_extension_registry.h"
#include "rn_frame_callbacks.h"
#include "rn_game_services.h"
#include "rn_inspector_socket.h"
#include "rn_js_thread.h"
#include "rn_log_box_surface.h"
#include "rn_main_thread_queue.h"
#include "rn_runtime_telemetry.h"

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/engine_debugger.hpp>
#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/time.hpp>
#include <hermes/hermes.h>
#include <jsi/hermes-interfaces.h>
#include <jsi/instrumentation.h>
#include <logger/react_native_log.h>
#include <react/http/platform/godot/GodotNetworkClients.h>
#include <react/renderer/animated/NativeAnimatedNodesManagerProvider.h>
#include <react/renderer/components/FBReactNativeSpec/ComponentDescriptors.h>
#include <react/renderer/components/ReactNativeGodotSpec/ComponentDescriptors.h>
#include <react/renderer/components/godotgame/GodotGameShadowNodes.h>
#include <react/renderer/components/godotwindow/GodotWindowShadowNode.h>
#include <react/renderer/components/image/ImageComponentDescriptor.h>
#include <react/renderer/components/modal/ModalHostViewComponentDescriptor.h>
#include <react/renderer/components/scrollview/ScrollViewComponentDescriptor.h>
#include <react/renderer/components/switch/GodotSwitchShadowNode.h>
#include <react/renderer/components/text/ParagraphComponentDescriptor.h>
#include <react/renderer/components/text/RawTextComponentDescriptor.h>
#include <react/renderer/components/text/SelectableParagraphComponentDescriptor.h>
#include <react/renderer/components/text/TextComponentDescriptor.h>
#include <react/renderer/components/textinput/GodotTextInputComponentDescriptor.h>
#include <react/renderer/components/view/LayoutConformanceComponentDescriptor.h>
#include <react/renderer/components/view/ViewComponentDescriptor.h>
#include <react/renderer/core/LayoutConstraints.h>
#include <react/runtime/ReactHost.h>
#include <react/runtime/platform/godot/GodotTimerRegistry.h>
#include <react/threading/MessageQueueThreadImpl.h>
#include <react/utils/RunLoopObserverManager.h>

#include <cmath>
#include <fstream>
#include <limits>

using namespace facebook;
using namespace facebook::react;

namespace {

ComponentRegistryFactory component_registry_factory() {
	return [](const EventDispatcher::Weak &p_dispatcher, const std::shared_ptr<const ContextContainer> &p_context) {
		static const auto providers = [] {
			auto registry = std::make_shared<ComponentDescriptorProviderRegistry>();
			registry->add(concreteComponentDescriptorProvider<ViewComponentDescriptor>());
			registry->add(concreteComponentDescriptorProvider<LayoutConformanceComponentDescriptor>());
			registry->add(concreteComponentDescriptorProvider<ParagraphComponentDescriptor>());
			registry->add(concreteComponentDescriptorProvider<SelectableParagraphComponentDescriptor>());
			registry->add(concreteComponentDescriptorProvider<TextComponentDescriptor>());
			registry->add(concreteComponentDescriptorProvider<RawTextComponentDescriptor>());
			registry->add(concreteComponentDescriptorProvider<ImageComponentDescriptor>());
			registry->add(concreteComponentDescriptorProvider<ScrollViewComponentDescriptor>());
			registry->add(concreteComponentDescriptorProvider<ModalHostViewComponentDescriptor>());
			registry->add(concreteComponentDescriptorProvider<ActivityIndicatorViewComponentDescriptor>());
			registry->add(concreteComponentDescriptorProvider<UnimplementedNativeViewComponentDescriptor>());
			registry->add(concreteComponentDescriptorProvider<GodotTextInputComponentDescriptor>());
			registry->add(concreteComponentDescriptorProvider<GodotSwitchComponentDescriptor>());
			registry->add(concreteComponentDescriptorProvider<GodotWindowComponentDescriptor>());
			registry->add(concreteComponentDescriptorProvider<GodotSceneComponentDescriptor>());
			registry->add(concreteComponentDescriptorProvider<GodotProgressBarComponentDescriptor>());
			registry->add(concreteComponentDescriptorProvider<GodotTextureProgressBarComponentDescriptor>());
			registry->add(concreteComponentDescriptorProvider<GodotRichTextComponentDescriptor>());
			registry->add(concreteComponentDescriptorProvider<GodotViewportViewComponentDescriptor>());
			registry->add(concreteComponentDescriptorProvider<GodotVideoComponentDescriptor>());
			registry->add(concreteComponentDescriptorProvider<GodotSliderComponentDescriptor>());
			for (const RNExtensionRegistry::Component &component : RNExtensionRegistry::get_components()) {
				registry->add(component.descriptor);
			}
			return registry;
		}();
		const ComponentDescriptorParameters parameters{ p_dispatcher, p_context, nullptr };
		auto registry = providers->createComponentDescriptorRegistry(parameters);
		std::const_pointer_cast<ComponentDescriptorRegistry>(registry)->setFallbackComponentDescriptor(std::make_shared<UnimplementedNativeViewComponentDescriptor>(parameters));
		return registry;
	};
}

std::shared_ptr<RNComponentViewFactories> component_view_factories(const std::shared_ptr<const RNTextShaper> &p_shaper, const std::shared_ptr<RNImageService> &p_images, const std::shared_ptr<RNMainThreadQueue> &p_main_thread) {
	auto factories = std::make_shared<RNComponentViewFactories>();
	auto view = [](const ShadowView &p_view) { return std::make_unique<RNViewComponentView>(p_view.tag); };
	factories->add("View", view);
	factories->add("UnimplementedNativeView", view);
	factories->set_fallback(view);
	auto paragraph = [p_shaper](const ShadowView &p_view) { return std::make_unique<RNParagraphComponentView>(p_view.tag, p_shaper); };
	// React Native names selectable text apart when paragraphs draw prepared layouts.
	factories->add("Paragraph", paragraph);
	factories->add("SelectableParagraph", paragraph);
	factories->add("Image", [p_main_thread](const ShadowView &p_view) { return std::make_unique<RNImageComponentView>(p_view.tag, p_main_thread); });
	factories->add("ScrollView", [](const ShadowView &p_view) { return std::make_unique<RNScrollComponentView>(p_view.tag); });
	factories->add(GodotTextInputComponentName, [p_shaper](const ShadowView &p_view) { return std::make_unique<RNTextInputComponentView>(p_view.tag, p_view.surfaceId, p_shaper); });
	factories->add(GodotSwitchComponentName, [](const ShadowView &p_view) { return std::make_unique<RNSwitchComponentView>(p_view.tag); });
	factories->add(ActivityIndicatorViewComponentName, [](const ShadowView &p_view) { return std::make_unique<RNActivityIndicatorComponentView>(p_view.tag); });
	factories->add("ModalHostView", [](const ShadowView &p_view) { return std::make_unique<RNModalComponentView>(p_view.tag); });
	factories->add(GodotWindowComponentName, [](const ShadowView &p_view) { return std::make_unique<RNWindowComponentView>(p_view.tag); });
	factories->add(GodotSceneComponentName, [](const ShadowView &p_view) { return std::make_unique<RNGodotSceneComponentView>(p_view.tag); });
	factories->add(GodotProgressBarComponentName, [](const ShadowView &p_view) { return std::make_unique<RNProgressBarComponentView>(p_view.tag); });
	factories->add(GodotTextureProgressBarComponentName, [p_images](const ShadowView &p_view) { return std::make_unique<RNTextureProgressBarComponentView>(p_view.tag, p_images); });
	factories->add(GodotRichTextComponentName, [](const ShadowView &p_view) { return std::make_unique<RNRichTextComponentView>(p_view.tag); });
	factories->add(GodotViewportViewComponentName, [](const ShadowView &p_view) { return std::make_unique<RNViewportViewComponentView>(p_view.tag); });
	factories->add(GodotVideoComponentName, [](const ShadowView &p_view) { return std::make_unique<RNVideoComponentView>(p_view.tag); });
	factories->add(GodotSliderComponentName, [p_images](const ShadowView &p_view) { return std::make_unique<RNSliderComponentView>(p_view.tag, p_images); });
	for (const RNExtensionRegistry::Component &component : RNExtensionRegistry::get_components()) {
		factories->add(component.descriptor.name, component.view);
	}
	return factories;
}

// A root lays React out at its own size, except on the axes it fits to the
// content. Text rasterizes at the pixels per unit of the root's render target,
// which a SubViewport sets apart from its window.
void layout_for(ReactNativeRootView *p_root, const RNGodotApplication &p_application, LayoutConstraints &r_constraints, LayoutContext &r_context) {
	const Size2 size = p_root->get_size();
	constexpr Float unbounded = std::numeric_limits<Float>::infinity();
	r_constraints.minimumSize = { .width = p_root->fits_width() ? 0 : size.x, .height = p_root->fits_height() ? 0 : size.y };
	r_constraints.maximumSize = { .width = p_root->fits_width() ? unbounded : size.x, .height = p_root->fits_height() ? unbounded : size.y };
	r_constraints.layoutDirection = p_root->is_layout_rtl() || p_application.forces_rtl() ? LayoutDirection::RightToLeft : LayoutDirection::LeftToRight;
	r_context.pointScaleFactor = std::abs(p_root->get_viewport()->get_final_transform().get_scale().x);
	r_context.fontSizeMultiplier = double(rn_global_get("react_native/text/font_scale"));
	const Point2 offset = p_root->get_window()->get_final_transform().affine_inverse().xform(p_root->get_screen_transform().get_origin());
	r_context.viewportOffset = { .x = offset.x, .y = offset.y };
	r_context.swapLeftAndRightInRTL = p_application.get_snapshot().swap_left_and_right;
}

// A game the editor runs sends its JavaScript errors to the editor's React
// Native debugger tab, which symbolicates their frames.
void send_error_to_editor(const JsErrorHandler::ProcessedError &p_error) {
	if (!EngineDebugger::get_singleton()->is_active()) {
		return;
	}
	Array frames;
	for (const JsErrorHandler::ProcessedError::StackFrame &frame : p_error.stack) {
		frames.push_back(Array({ rn_string(frame.methodName), rn_string(frame.file.value_or("")), frame.lineNumber.value_or(0), frame.column.value_or(0) }));
	}
	EngineDebugger::get_singleton()->send_message("react_native:error", { rn_string(p_error.message), frames });
}

// The value of the `//# <key>=` comment a build appends to bundles and segments.
String build_mark(const String &p_tail, const String &p_key) {
	const String prefix = "//# " + p_key + "=";
	const int start = p_tail.rfind(prefix);
	return start < 0 ? String() : p_tail.substr(start + prefix.length()).strip_edges();
}

// The last lines of a script, where builds put their marks. The marks are
// ASCII, and Latin-1 decodes any byte, wherever the tail starts, but NUL,
// which bytecode has before its mark.
String tail_of(const PackedByteArray &p_bytes) {
	int start = MAX(0, p_bytes.size() - 128);
	for (int i = start; i < p_bytes.size(); ++i) {
		if (p_bytes[i] == 0) {
			start = i + 1;
		}
	}
	const std::string tail(reinterpret_cast<const char *>(p_bytes.ptr()) + start, p_bytes.size() - start);
	return String(tail.c_str());
}

String file_tail(const String &p_path) {
	Ref<FileAccess> file = FileAccess::open(p_path, FileAccess::READ);
	if (file.is_null()) {
		return String();
	}
	const uint64_t length = file->get_length();
	file->seek(length > 128 ? length - 128 : 0);
	return tail_of(file->get_buffer(length - file->get_position()));
}

String js_error_text(const jsi::JSError &p_error) {
	return rn_string(p_error.getMessage()) + "\n" + rn_string(p_error.getStack());
}

struct SegmentEvaluation {
	bool running = true;
	String thrown;
};

// Metro hands what a module throws to ErrorUtils instead of rethrowing it. A
// handler of its own keeps a failure with the segment that caused it. Other
// errors, and every error once the segment has run, go to the previous handler,
// so a handler the segment installs and chains to ours still reaches upstream.
String evaluate_segment(jsi::Runtime &p_runtime, const std::shared_ptr<const jsi::Buffer> &p_script, const std::string &p_source_url) {
	auto evaluation = std::make_shared<SegmentEvaluation>();
	try {
		const jsi::Object error_utils = p_runtime.global().getPropertyAsObject(p_runtime, "ErrorUtils");
		const jsi::Function get_handler = error_utils.getPropertyAsFunction(p_runtime, "getGlobalHandler");
		const jsi::Function set_handler = error_utils.getPropertyAsFunction(p_runtime, "setGlobalHandler");
		const jsi::Value previous = get_handler.call(p_runtime);
		const jsi::Function handle_error = jsi::Function::createFromHostFunction(p_runtime, jsi::PropNameID::forAscii(p_runtime, "handleSegmentError"), 3, [evaluation](jsi::Runtime &p_handler_runtime, const jsi::Value &, const jsi::Value *p_arguments, size_t p_count) {
			const bool fatal = p_count > 2 && p_arguments[2].isBool() && p_arguments[2].getBool();
			if (!evaluation->running || !fatal) {
				return p_arguments[0].asObject(p_handler_runtime).asFunction(p_handler_runtime).call(p_handler_runtime, p_arguments + 1, p_count - 1);
			}
			evaluation->thrown = js_error_text(jsi::JSError(p_handler_runtime, jsi::Value(p_handler_runtime, p_arguments[1])));
			return jsi::Value::undefined();
		});
		// The previous handler is bound in JS instead of captured, since a
		// jsi::Value a host function captures can outlive its runtime.
		const jsi::Value handler = handle_error.getPropertyAsFunction(p_runtime, "bind").callWithThis(p_runtime, handle_error, jsi::Value::undefined(), previous);
		const auto finish = [&] {
			evaluation->running = false;
			if (jsi::Value::strictEquals(p_runtime, get_handler.call(p_runtime), handler)) {
				set_handler.call(p_runtime, previous);
			}
		};
		set_handler.call(p_runtime, handler);
		try {
			p_runtime.evaluateJavaScript(p_script, p_source_url);
		} catch (...) {
			finish();
			throw;
		}
		finish();
	} catch (const jsi::JSError &p_error) {
		return js_error_text(p_error);
	} catch (const std::exception &p_error) {
		return String::utf8(p_error.what());
	}
	return evaluation->thrown;
}

String processed_error(const JsErrorHandler::ProcessedError &p_error) {
	String result = rn_string(p_error.message);
	for (const JsErrorHandler::ProcessedError::StackFrame &frame : p_error.stack) {
		result += vformat("\n    at %s (%s:%d:%d)", rn_string(frame.methodName), rn_string(frame.file.value_or("")), frame.lineNumber.value_or(0), frame.column.value_or(0));
	}
	return result;
}

// Without its extra certificates the game still runs, and connections that need them fail.
Ref<TLSOptions> trusted_tls_options(const RNServiceSettings &p_settings) {
	Ref<TLSOptions> options;
	RNError error;
	if (!rn_trusted_tls_options(p_settings.trusted_certificates, options, error)) {
		ERR_PRINT(error.describe());
		options = TLSOptions::client();
	}
	return options;
}

} // namespace

std::atomic<int64_t> RNHostInstance::live_instances = 0;

RNHostInstance::RNHostInstance(const Setup &p_setup) :
		on_error(p_setup.on_error) {
	++live_instances;
	telemetry = std::make_shared<RNRuntimeTelemetry>();
	pointer_events_at_start = RNInputRouter::get_pointer_events_sent();
	main_thread = std::make_shared<RNMainThreadQueue>();
	main_thread->set_telemetry(telemetry);
	display_readings = std::make_shared<RNDisplayReadings>();
	application = std::make_shared<RNGodotApplication>(display_readings);
	// JavaScript reads dimensions, appearance and locale while the bundle loads.
	application->poll();
	blobs = std::make_shared<RNBlobService>();
	const Ref<TLSOptions> tls_options = trusted_tls_options(p_setup.settings);
	http = std::make_shared<RNHTTPService>(p_setup.settings, tls_options);
	images = RNImageService::for_generation(p_setup.generation);
	// With connections of their own, images from a slow server never keep a fetch waiting.
	image_http = std::make_shared<RNHTTPService>(p_setup.settings, tls_options);
	images->set_transport(rn_http_image_transport(image_http));
	websockets = std::make_shared<RNWebSocketHub>(blobs, p_setup.settings, tls_options);
	theme = p_setup.theme;
	shaper = std::make_shared<RNTextShaper>(theme);
	shaper->set_telemetry(telemetry);
	find_root = p_setup.find_root;
	scenes = std::make_shared<RNSceneBindings>([queue = main_thread](std::function<void()> p_task) { queue->post(std::move(p_task)); }, p_setup.find_root, p_setup.find_module);
	host_events = std::make_shared<RNGodotHostEvents>();
	auto image_loader = std::make_shared<RNImageLoader>(images, main_thread);
	mounting = std::make_shared<RNMountingManager>(main_thread, component_view_factories(shaper, images, main_thread), component_registry_factory(), image_loader);
	mounting->set_telemetry(telemetry);
	run_loop_observers = std::make_shared<RunLoopObserverManager>();
	log_box = std::make_shared<RNLogBoxSurface>(main_thread);
	startup_segments = p_setup.settings.segments;
	if (p_setup.settings.dev_server.enabled) {
		dev_server = std::make_unique<RNDevServer>(p_setup.settings.dev_server);
	}
	const auto reload_from_main_thread = [queue = std::weak_ptr<RNMainThreadQueue>(main_thread), reload = p_setup.reload] {
		if (auto alive = queue.lock()) {
			alive->post(reload);
		}
	};
	mounting->set_js_thread_runner([this](std::function<void()> p_task) {
		if (!retired) {
			_on_js_thread(std::move(p_task));
		}
	});

	js_thread = std::make_shared<RNJSThread>(main_thread);
	auto context = std::make_shared<ContextContainer>();
	context->insert(MessageQueueThreadFactoryKey, MessageQueueThreadFactory([thread = js_thread] { return thread; }));
	context->insert(HttpClientFactoryKey, rn_http_client_factory(http, main_thread));
	context->insert(WebSocketClientFactoryKey, rn_web_socket_client_factory(main_thread));
	if (dev_server) {
		context->insert(DevToolsWebSocketClientFactoryKey, rn_inspector_web_socket_client_factory(rn_web_socket_client_factory(main_thread), reload_from_main_thread));
	}
	context->insert(ImageManagerKey, std::shared_ptr<ImageManager>(std::make_shared<RNImageManager>(images, main_thread)));
	context->insert(RNTextShaper::CONTEXT_KEY, std::shared_ptr<const RNTextShaper>(shaper));
	context->insert(RNThemeMetricsStore::CONTEXT_KEY, theme);
	game_services = std::make_shared<RNGameServicesHandle>();
	context->insert(RICH_TEXT_MEASURER_KEY, std::make_shared<RNRichTextMeasurer>(main_thread, game_services, telemetry));

	RNTurboModuleContext modules;
	modules.host = { main_thread, [find_root = p_setup.find_root](int p_root_tag) -> Object * { return find_root(p_root_tag); }, p_setup.reload, [this] { open_debugger(); }, [weak = std::weak_ptr<RNMountingManager>(mounting)](int p_tag) {
						if (auto alive = weak.lock()) {
							alive->focus_view(p_tag);
						} } };
	source_url = modules.source_url;
	modules.application = { application, main_thread };
	modules.fast_refresh = p_setup.settings.dev_server.fast_refresh;
	modules.network = { blobs, http, websockets, main_thread };
	modules.scenes = scenes;
	modules.telemetry = telemetry;
	modules.host_events = host_events;
	modules.image_loader = image_loader;
	modules.game_services = game_services;
	async_storage = p_setup.async_storage;
	modules.async_storage = async_storage;
	modules.extensions = RNExtensionRegistry::get_turbo_modules();

	ReactInstanceConfig config;
	config.enableDevMode = false;
	config.enableInspector = false;
	if (dev_server) {
		dev_server->configure(config);
	}
	config.platformTimerRegistryFactory = [this, context] {
		auto registry = std::make_unique<GodotTimerRegistry>(context);
		runtime.timers = registry.get();
		return std::unique_ptr<PlatformTimerRegistry>(std::move(registry));
	};
	auto js_error = [this](jsi::Runtime &, const JsErrorHandler::ProcessedError &p_error) {
		_report_error(processed_error(p_error));
		if (!retired) {
			send_error_to_editor(p_error);
		}
	};
	auto logger = [](const std::string &p_message, unsigned int p_level) {
		const String message = rn_string(p_message);
		if (EngineDebugger::get_singleton()->is_active()) {
			EngineDebugger::get_singleton()->send_message("react_native:log", { int(p_level), message });
		}
		if (p_level >= ReactNativeLogLevelError) {
			ERR_PRINT(message);
		} else if (p_level == ReactNativeLogLevelWarning) {
			WARN_PRINT(message);
		} else {
			print_line(message);
		}
	};
	frames = std::make_unique<RNFrameCallbacks>([this](std::function<void(jsi::Runtime &)> p_task) {
		runtime.react_host->runOnRuntimeScheduler(std::move(p_task));
	});
	auto install_bindings = [this, blob_service = blobs](jsi::Runtime &p_runtime) {
		runtime.hermes = jsi::castInterface<facebook::hermes::IHermes>(&p_runtime);
		frames->install(p_runtime);
		jsi::Object provider = jsi::Object::createFromHostObject(p_runtime, blob_service->collector_provider());
		p_runtime.global().setProperty(p_runtime, "__blobCollectorProvider", provider.getProperty(p_runtime, "create"));
	};
	// Native Animated starts and stops its frame callback from the JS thread and
	// from inside a frame, so the callback is swapped under a lock and runs on
	// the main thread once per Godot frame.
	// The clock is shared, and a runtime retired while suspended leaves it paused.
	g_setNativeAnimatedNowTimestampFunction(&rn_animation_clock_now);
	rn_set_animation_clock_paused(false);
	auto animated = std::make_shared<NativeAnimatedNodesManagerProvider>(
			[this](std::function<void()> &&p_on_render, bool) {
				std::lock_guard lock(animation_mutex);
				animation_frame = std::move(p_on_render);
			},
			[this](bool) {
				std::lock_guard lock(animation_mutex);
				animation_frame = nullptr;
			});
	runtime.react_host = std::make_unique<ReactHost>(config, mounting, run_loop_observers, context, js_error, logger, nullptr, TurboModuleProviders{ rn_godot_turbo_module_provider(modules) }, log_box, animated, install_bindings);
	if (dev_server) {
		dev_server->connect(rn_web_socket_client_factory(main_thread), reload_from_main_thread);
	}

	const auto emit = [this](const std::string &p_name, folly::dynamic p_payload) {
		main_thread->post([this, p_name, payload = std::move(p_payload)]() mutable {
			runtime.react_host->emitDeviceEvent(folly::dynamic::array(p_name, std::move(payload)));
		});
	};
	application->set_event_emitter(emit);
	websockets->set_event_emitter(emit);
}

RNHostInstance::~RNHostInstance() {
	--live_instances;
}

// A Metro bundle loads under its URL, which ResourceLoader resolves to the
// downloaded copy. Surfaces started meanwhile wait for _bundle_loaded.
bool RNHostInstance::load_script(const String &p_bundle) {
	const std::string bundle_file = p_bundle.utf8().get_data();
	if (!dev_server) {
		source_url->set(bundle_file);
		bundle_fingerprint = build_mark(file_tail(p_bundle), "godotBundle");
		const bool loaded = runtime.react_host->loadScript(bundle_file, "");
		_bundle_loaded(_segment_files(p_bundle));
		return loaded;
	}
	const std::string bundle_url = dev_server->bundle_url();
	dev_server->download_bundle(*http, [this, p_bundle, bundle_file, bundle_url](bool p_downloaded) {
		if (retired) {
			return;
		}
		if (!p_downloaded) {
			source_url->set(bundle_file);
			bundle_fingerprint = build_mark(file_tail(p_bundle), "godotBundle");
			if (!FileAccess::file_exists(p_bundle) || !runtime.react_host->loadScript(bundle_file, "")) {
				const String error = vformat("React Native bundle '%s' could not be loaded from Metro or from disk.", p_bundle);
				on_error(error);
				ERR_PRINT(error);
			}
			_bundle_loaded(_segment_files(p_bundle));
			return;
		}
		// Startup segments are downloaded before the bundle loads, so they can
		// run right after it.
		_download_segments(p_bundle, {}, [this, p_bundle, bundle_url](std::vector<Segment> p_segments) {
			source_url->set(bundle_url);
			if (!runtime.react_host->loadScript(bundle_url, "")) {
				const String error = vformat("React Native bundle '%s' could not be loaded from Metro.", p_bundle);
				on_error(error);
				ERR_PRINT(error);
			}
			_bundle_loaded(p_segments);
		});
	});
	return true;
}

// A segment's file sits beside the bundle it extends.
std::vector<RNHostInstance::Segment> RNHostInstance::_segment_files(const String &p_bundle) const {
	std::vector<Segment> segments;
	for (const String &entry : startup_segments) {
		const String file = p_bundle.get_base_dir().path_join(entry.get_file() + ".segment.js");
		segments.push_back({ file, file.utf8().get_data(), nullptr });
	}
	return segments;
}

// A segment Metro can't serve falls back to its file, as the bundle does.
void RNHostInstance::_download_segments(const String &p_bundle, std::vector<Segment> p_downloaded, std::function<void(std::vector<Segment>)> p_done) {
	if (p_downloaded.size() == size_t(startup_segments.size())) {
		p_done(std::move(p_downloaded));
		return;
	}
	const String entry = startup_segments[p_downloaded.size()];
	const std::string url = dev_server->segment_url(entry);
	dev_server->download(*http, url, [this, p_bundle, p_downloaded, p_done, url](bool p_ok) mutable {
		if (retired) {
			return;
		}
		p_downloaded.push_back(p_ok ? Segment{ rn_downloaded_resource_path(url), url, nullptr } : _segment_files(p_bundle)[p_downloaded.size()]);
		_download_segments(p_bundle, std::move(p_downloaded), std::move(p_done));
	});
}

void RNHostInstance::_bundle_loaded(const std::vector<Segment> &p_startup) {
	script_loaded = true;
	for (const Segment &segment : p_startup) {
		_evaluate_segment(segment);
	}
	for (const Segment &segment : waiting_segments) {
		_evaluate_segment(segment);
	}
	waiting_segments.clear();
	for (SurfaceWork &work : waiting_surface_work) {
		_on_js_thread(std::move(work.task), work.priority);
	}
	waiting_surface_work.clear();
	_after_effects([this] {
		held_messages.release([this](const String &p_name, const Variant &p_payload) { host_events->send_message(std::nullopt, p_name, p_payload); });
	});
}

// Runs p_task on the main thread when the components of the roots that started
// before have run their first effects, where they start to listen. React renders
// and runs effects at higher priorities.
void RNHostInstance::_after_effects(std::function<void()> p_task) {
	_on_js_thread_after_segments([this, task = std::move(p_task)] { main_thread->post(task); }, SchedulerPriority::LowPriority);
}

void RNHostInstance::load_segment(const String &p_path, std::function<void(bool)> p_done) {
	const Segment segment{ p_path, p_path.utf8().get_data(), std::move(p_done) };
	if (script_loaded) {
		_evaluate_segment(segment);
	} else {
		waiting_segments.push_back(segment);
	}
}

// The file is read on the main thread through FileAccess, so segments can come
// from packs loaded later, such as DLC. A failing segment doesn't stop later ones.
void RNHostInstance::_evaluate_segment(const Segment &p_segment) {
	const PackedByteArray bytes = FileAccess::file_exists(p_segment.file) ? FileAccess::get_file_as_bytes(p_segment.file) : PackedByteArray();
	// A segment lacks the modules its base bundle had, so another bundle can't
	// run it. Metro serves bundles without a fingerprint, which skips the check.
	const String base = build_mark(tail_of(bytes), "godotBase");
	if (bytes.is_empty() || (!base.is_empty() && !bundle_fingerprint.is_empty() && base != bundle_fingerprint)) {
		const String error = bytes.is_empty() ? vformat("React Native segment '%s' is missing.", p_segment.file) : vformat("React Native segment '%s' was built for another bundle; build it again against this one.", p_segment.file);
		on_error(error);
		ERR_PRINT(error);
		if (p_segment.done) {
			main_thread->post([done = p_segment.done] { done(false); });
		}
		return;
	}
	auto script = std::make_shared<jsi::StringBuffer>(std::string(reinterpret_cast<const char *>(bytes.ptr()), bytes.size()));
	runtime.react_host->runOnRuntimeScheduler([this, script, segment = p_segment](jsi::Runtime &p_runtime) {
		String error = evaluate_segment(p_runtime, script, segment.source_url);
		if (!error.is_empty() && !retired) {
			error = vformat("React Native segment '%s' failed: %s", segment.file, error);
			on_error(error);
			ERR_PRINT(error);
		}
		if (segment.done) {
			main_thread->post([done = segment.done, ok = error.is_empty()] { done(ok); });
		}
	},
			SchedulerPriority::ImmediatePriority);
}

void RNHostInstance::_report_error(const String &p_error) {
	if (retired) {
		return;
	}
	on_error(p_error);
	ERR_PRINT("React Native JS error: " + p_error);
}

// Surface operations lock the shadow tree, which the JS thread holds while it
// lays out and may wait on the main thread for a font. Running them on the JS
// thread keeps the main thread from ever waiting on JavaScript.
void RNHostInstance::_on_js_thread(std::function<void()> p_task, SchedulerPriority p_priority) {
	runtime.react_host->runOnRuntimeScheduler([task = std::move(p_task)](jsi::Runtime &) { task(); }, p_priority);
}

// ReactHost releases surfaces as soon as a bundle finishes evaluating, which
// can be before the main thread has queued the startup segments behind it. Roots
// run components those segments register, so surface work is queued after them.
void RNHostInstance::_on_js_thread_after_segments(std::function<void()> p_task, SchedulerPriority p_priority) {
	if (script_loaded) {
		_on_js_thread(std::move(p_task), p_priority);
		return;
	}
	waiting_surface_work.push_back({ std::move(p_task), p_priority });
}

void RNHostInstance::start_surface(ReactNativeRootView *p_root, SurfaceId p_surface) {
	mounting->register_surface(p_surface, p_root->_attach_surface(p_surface, mounting->get_factories(), theme->get(p_surface)));
	LayoutConstraints constraints;
	LayoutContext context;
	layout_for(p_root, *application, constraints, context);
	_on_js_thread_after_segments([host = runtime.react_host.get(), p_surface, key = std::string(p_root->get_application_key().utf8().get_data()), properties = rn_dynamic_from_variant(rn_initial_properties(p_root->get_surface_properties())), constraints, context] {
		host->startSurface(p_surface, key, properties, constraints, context);
	});
	_after_effects([this, p_surface] {
		if (ReactNativeRootView *root = find_root(p_surface)) {
			root->release_messages();
		}
	});
}

void RNHostInstance::stop_surface(ReactNativeRootView *p_root, bool p_stop_react) {
	const SurfaceId surface = p_root->get_root_tag();
	mounting->unregister_surface(surface);
	scenes->close_scope(surface);
	if (GodotAlerts *alerts = GodotAlerts::get_singleton()) {
		alerts->close_surface(surface);
	}
	p_root->_detach_surface();
	if (p_stop_react) {
		// A root's controls still report changes while it leaves the tree. Those
		// events and state updates hold the surface's components until the next
		// event beat, which never comes when the game quits, so flush them first.
		induce_events();
		// React unmounts at higher priorities, so roots that leave together stop
		// one at a time, each after React has finished with the previous one.
		_on_js_thread_after_segments([host = runtime.react_host.get(), surface] { host->stopSurface(surface); }, SchedulerPriority::LowPriority);
	}
}

void RNHostInstance::update_layout(ReactNativeRootView *p_root) {
	LayoutConstraints constraints;
	LayoutContext context;
	layout_for(p_root, *application, constraints, context);
	_on_js_thread_after_segments([host = runtime.react_host.get(), surface = p_root->get_root_tag(), constraints, context] {
		host->setSurfaceConstraints(surface, constraints, context);
	});
}

void RNHostInstance::scene_binding_changed(SurfaceId p_surface) {
	scenes->binding_changed(p_surface);
}

void RNHostInstance::module_changed(const String &p_name) {
	scenes->binding_changed(RNBindingScope::of_module(p_name));
}

void RNHostInstance::set_paused(bool p_paused) {
	application->set_paused(p_paused);
}

// The timer registry lives on the JS thread, which creates it before running
// any scheduled work.
void RNHostInstance::set_suspended(bool p_suspended) {
	if (suspended == p_suspended) {
		return;
	}
	suspended = p_suspended;
	rn_set_animation_clock_paused(p_suspended);
	_on_js_thread([this, p_suspended] { runtime.timers->setPaused(p_suspended); });
}

void RNHostInstance::root_drag_changed(SurfaceId p_surface, const Variant &p_data) {
	host_events->drag_changed(p_surface, p_data);
}

void RNHostInstance::root_state_changed(SurfaceId p_surface, const RNRootState &p_state) {
	host_events->root_state_changed(p_surface, p_state);
}

void RNHostInstance::send_message(std::optional<int> p_root_tag, const String &p_name, const Variant &p_payload) {
	if (!p_root_tag && held_messages.is_holding()) {
		held_messages.add(p_name, p_payload);
		return;
	}
	host_events->send_message(p_root_tag, p_name, p_payload);
}

bool RNHostInstance::handles_back_press() const {
	return host_events->is_back_handler_enabled();
}

// Fast Refresh turns on and off without a reload, as upstream's dev menu does.
void RNHostInstance::set_fast_refresh(bool p_enabled) {
	if (dev_server) {
		runtime.react_host->emitDeviceEvent(folly::dynamic::array("godotFastRefreshChanged", folly::dynamic::object("enabled", p_enabled)));
	}
}

void RNHostInstance::settings_changed() {
	application->read_settings();
}

void RNHostInstance::locale_changed() {
	application->read_locale();
}

void RNHostInstance::back_pressed() {
	runtime.react_host->emitDeviceEvent(folly::dynamic::array("hardwareBackPress"));
}

void RNHostInstance::evaluate(const String &p_code, std::function<void(const Variant &)> p_done) {
	runtime.react_host->runOnRuntimeScheduler([this, code = std::string(p_code.utf8().get_data()), done = std::move(p_done)](jsi::Runtime &p_runtime) {
		Variant result;
		String error;
		try {
			const jsi::Value value = p_runtime.evaluateJavaScript(std::make_shared<jsi::StringBuffer>(code), "godot://evaluate");
			const RNDecodedValue decoded = RNValueCodec::from_js(p_runtime, value, "ReactNativeHost.evaluate");
			if (decoded.ok()) {
				result = decoded.value;
			} else if (!value.isUndefined()) {
				error = decoded.error.describe();
			}
		} catch (const jsi::JSError &p_error) {
			error = js_error_text(p_error);
		} catch (const std::exception &p_error) {
			error = String::utf8(p_error.what());
		}
		if (!error.is_empty()) {
			_report_error(error);
		}
		main_thread->post([done, result] { done(result); });
	});
}

Dictionary RNHostInstance::stats() const {
	Dictionary stats;
	stats["http"] = http->stats();
	stats["image_http"] = image_http->stats();
	stats["websocket_peers"] = int64_t(websockets->get_socket_count());
	stats["blob_count"] = int64_t(blobs->count());
	stats["blob_bytes"] = int64_t(blobs->used_bytes());
	stats["animation_frames"] = int64_t(frames->get_posted_frames());
	stats["runtimes"] = live_instances.load();
	stats["scene_bindings"] = int64_t(scenes->binding_count());
	stats["scene_emitters"] = int64_t(scenes->emitter_count());
	stats["scene_watches"] = int64_t(scenes->watch_count());
	stats["scene_listens"] = int64_t(scenes->listen_count());
	stats["main_queue_tasks"] = int64_t(main_thread->size());
	stats["images_pending"] = int64_t(images->pending_count());
	stats["images_decoding_most"] = int64_t(images->most_decoding());
	stats["fonts"] = int64_t(shaper->font_count());
	stats["frame_wait_budget_usec"] = int64_t(frame_wait_budget_usec);
	stats["frame_answer_usec"] = int64_t(answers.answer_usec());
	stats["display_reads"] = int64_t(display_readings->reads());
	telemetry->pointer_events = RNInputRouter::get_pointer_events_sent() - pointer_events_at_start;
	stats["telemetry"] = telemetry->take_stats();
	{
		std::lock_guard lock(reading_mutex);
		stats["js_heap"] = js_heap.duplicate();
		stats["timers"] = timer_count;
	}
	_request_reading();
	return stats;
}

// One reading at a time runs on the JS thread, which owns the heap and the
// timer registry.
void RNHostInstance::_request_reading() const {
	{
		std::lock_guard lock(reading_mutex);
		if (reading_pending || retired) {
			return;
		}
		reading_pending = true;
	}
	runtime.react_host->runOnRuntimeScheduler([this](jsi::Runtime &p_runtime) {
		Dictionary heap;
		for (const auto &[key, value] : p_runtime.instrumentation().getHeapInfo(false)) {
			heap[rn_string(key)] = value;
		}
		const int64_t timers = runtime.timers ? int64_t(runtime.timers->timerCount()) : 0;
		std::lock_guard lock(reading_mutex);
		js_heap = heap;
		timer_count = timers;
		reading_pending = false;
	});
}

double RNHostInstance::monitor(RNMonitor p_monitor) const {
	const auto heap_value = [this](const char *p_key) {
		_request_reading();
		std::lock_guard lock(reading_mutex);
		return double(js_heap.get(p_key, 0));
	};
	switch (p_monitor) {
		case RNMonitor::COMMIT_MS:
			return frame_reading.commit_ms;
		case RNMonitor::LAYOUT_MS:
			return frame_reading.layout_ms;
		case RNMonitor::MOUNT_MS:
			return frame_reading.mount_ms;
		case RNMonitor::MAIN_THREAD_MS:
			return frame_reading.main_thread_ms;
		case RNMonitor::TRANSACTIONS:
			return double(frame_reading.transactions);
		case RNMonitor::SYNC_CALL_WAIT_MS:
			return frame_reading.sync_call_wait_ms;
		case RNMonitor::FRAME_WAIT_MS:
			return frame_reading.frame_wait_ms;
		case RNMonitor::JS_HEAP_ALLOCATED:
			return heap_value("hermes_allocatedBytes");
		case RNMonitor::JS_HEAP_SIZE:
			return heap_value("hermes_heapSize");
		case RNMonitor::GC_COLLECTIONS:
			return heap_value("hermes_numCollections");
		case RNMonitor::IMAGES_DECODING:
			return double(images->decoding_count());
		case RNMonitor::FONTS:
			return double(shaper->font_count());
	}
	return 0;
}

void RNHostInstance::collect_garbage() {
	runtime.react_host->runOnRuntimeScheduler([](jsi::Runtime &p_runtime) { p_runtime.instrumentation().collectGarbage("ReactNativeHost"); });
}

void RNHostInstance::write_heap_snapshot(const String &p_path, std::function<void(const String &)> p_done) {
	const std::string path = ProjectSettings::get_singleton()->globalize_path(p_path).utf8().get_data();
	runtime.react_host->runOnRuntimeScheduler([this, path, done = std::move(p_done)](jsi::Runtime &p_runtime) {
		String error;
		try {
			p_runtime.instrumentation().createSnapshotToFile(path);
		} catch (const std::exception &p_error) {
			error = String::utf8(p_error.what());
		}
		main_thread->post([done, error] { done(error); });
	});
}

void RNHostInstance::start_js_profiler(double p_frequency_hz) {
	jsi::castInterface<facebook::hermes::IHermesRootAPI>(facebook::hermes::makeHermesRootAPI())->enableSamplingProfiler(p_frequency_hz);
}

// The samples are this runtime's, which a reload's next runtime doesn't mix in.
void RNHostInstance::stop_js_profiler(const String &p_path, std::function<void(const String &)> p_done) {
	const std::string path = ProjectSettings::get_singleton()->globalize_path(p_path).utf8().get_data();
	runtime.react_host->runOnRuntimeScheduler([this, path, done = std::move(p_done)](jsi::Runtime &) {
		String error;
		facebook::hermes::IHermes *vm = runtime.hermes.load();
		std::ofstream file;
		if (!vm) {
			error = "The JavaScript runtime has not started, so it has no profile.";
		} else if (file.open(path); !file) {
			error = vformat("The JavaScript profile could not be written to '%s'.", rn_string(path));
		} else {
			vm->sampledTraceToStreamInDevToolsFormat(file);
		}
		jsi::castInterface<facebook::hermes::IHermesRootAPI>(facebook::hermes::makeHermesRootAPI())->disableSamplingProfiler();
		main_thread->post([done, error] { done(error); });
	});
}

// What upstream does for a critical trim and iOS for a memory warning: tell
// JavaScript, drop caches nothing displays, and collect garbage.
void RNHostInstance::notify_memory_pressure() {
	runtime.react_host->emitDeviceEvent(folly::dynamic::array("memoryWarning"));
	images->trim();
	shaper->trim();
	runtime.react_host->runOnRuntimeScheduler([](jsi::Runtime &p_runtime) { p_runtime.instrumentation().collectGarbage("memoryWarning"); });
}

RNHostInstance::Totals RNHostInstance::_totals() const {
	Totals totals;
	totals.commit_count = telemetry->commit.count.load(std::memory_order_relaxed);
	totals.commit_usec = telemetry->commit.total_usec.load(std::memory_order_relaxed);
	totals.layout_usec = telemetry->layout.total_usec.load(std::memory_order_relaxed);
	totals.mount_usec = telemetry->mount.total_usec.load(std::memory_order_relaxed);
	totals.sync_call_count = telemetry->sync_call_wait.count.load(std::memory_order_relaxed);
	totals.sync_call_usec = telemetry->sync_call_wait.total_usec.load(std::memory_order_relaxed);
	return totals;
}

void RNHostInstance::_update_frame_reading(uint64_t p_main_thread_usec) {
	const Totals totals = _totals();
	const uint64_t transactions = totals.commit_count - frame_totals.commit_count;
	frame_reading.transactions = int64_t(transactions);
	frame_reading.commit_ms = transactions ? (totals.commit_usec - frame_totals.commit_usec) / 1000.0 / transactions : 0;
	frame_reading.layout_ms = transactions ? (totals.layout_usec - frame_totals.layout_usec) / 1000.0 / transactions : 0;
	frame_reading.mount_ms = (totals.mount_usec - frame_totals.mount_usec) / 1000.0;
	frame_reading.main_thread_ms = p_main_thread_usec / 1000.0;
	frame_reading.frame_wait_ms = frame_wait_usec / 1000.0;
	frame_wait_usec = 0;
	frame_totals = totals;
	const uint64_t now = Time::get_singleton()->get_ticks_usec();
	if (now - second_started_usec >= 1000000) {
		const uint64_t calls = totals.sync_call_count - second_totals.sync_call_count;
		frame_reading.sync_call_wait_ms = calls ? (totals.sync_call_usec - second_totals.sync_call_usec) / 1000.0 / calls : 0;
		second_totals = totals;
		second_started_usec = now;
	}
}

void RNHostInstance::open_debugger() {
	runtime.react_host->openDebugger();
}

void RNHostInstance::_run_animation_frame() {
	std::function<void()> frame;
	{
		std::lock_guard lock(animation_mutex);
		frame = animation_frame;
	}
	if (frame) {
		frame();
	}
}

Rect2 RNHostInstance::get_safe_area() const {
	return display_readings->get(Time::get_singleton()->get_ticks_usec()).safe_area;
}

void RNHostInstance::process_frame() {
	const uint64_t started = Time::get_singleton()->get_ticks_usec();
	if (!suspended) {
		mounting->tick_layout_animations();
	}
	main_thread->drain();
	display = RNFrameClock::Display::from(display_readings->get(started), DisplayServer::get_singleton()->window_get_vsync_mode(DisplayServer::MAIN_WINDOW_ID));
	if (!suspended) {
		_run_animation_frame();
		frames->process_frame(Time::get_singleton()->get_ticks_usec(), display);
	}
	application->poll();
	websockets->process_frame();
	http->process_requests();
	image_http->process_requests();
	images->process();
	blobs->drain_releases();
	scenes->process_frame();
	induce_events();
	_update_frame_reading(Time::get_singleton()->get_ticks_usec() - started + drain_usec);
	drain_usec = 0;
}

// Applies what JavaScript mounted while the game processed its frame once every
// node has processed, instead of at the next frame. Godot's message queue
// flushes right after, so the frame draws any views that mounted whole. When a
// frame period paces the loop, the frame keeps applying mounts and answering
// synchronous calls until JavaScript is idle or the deadline passes. Unless
// V-Sync paces the loop, a frame presents as soon as it draws, so the deadline
// also stops at how long JavaScript has recently needed to answer a frame, and
// slow work shows a frame later instead of delaying this one. The queue runs in
// order, so a call never overtakes what JavaScript posted before it.
void RNHostInstance::drain_after_process(uint64_t p_frame_start_usec, double p_max_frame_wait, uint64_t p_reserved_usec) {
	const uint64_t started = Time::get_singleton()->get_ticks_usec();
	uint64_t waited_usec = 0;
	const RNJSActivity activity = js_thread->get_activity();
	answers.resolve(activity);
	frame_wait_budget_usec = _frame_wait_budget_usec(p_max_frame_wait, p_reserved_usec);
	if (frame_wait_budget_usec > 0) {
		const bool owns = RNJavaScriptAnswers::owns(activity, p_frame_start_usec);
		const bool vsync_paces = RNFrameClock::vsync_paces(display, Engine::get_singleton()->get_max_fps());
		const uint64_t limit = answers.wait_limit_usec(frame_wait_budget_usec, vsync_paces);
		// Godot's tick clock and steady_clock differ, so only the time left carries over.
		const uint64_t ends = p_frame_start_usec + limit;
		const uint64_t now = Time::get_singleton()->get_ticks_usec();
		const auto deadline = std::chrono::steady_clock::now() + std::chrono::microseconds(ends > now ? ends - now : 0);
		const bool settled = _wait_for_javascript(deadline, waited_usec);
		const uint64_t ended = Time::get_singleton()->get_ticks_usec();
		if (owns && settled) {
			answers.settled(ended - p_frame_start_usec, frame_wait_budget_usec);
		} else if (owns) {
			const uint64_t sync_queued = main_thread->sync_queued_usec();
			js_thread->mark();
			answers.stopped_at_limit(p_frame_start_usec, ended, frame_wait_budget_usec, sync_queued);
		}
		telemetry->record_frame_wait(waited_usec, settled);
		frame_wait_usec += waited_usec;
	} else {
		main_thread->drain();
	}
	drain_usec += Time::get_singleton()->get_ticks_usec() - started - waited_usec;
}

uint64_t RNHostInstance::_frame_wait_budget_usec(double p_max_frame_wait, uint64_t p_reserved_usec) const {
	if (suspended || retired || p_max_frame_wait <= 0) {
		return 0;
	}
	return RNFrameClock::wait_budget_usec(_frame_period_usec(), p_max_frame_wait, p_reserved_usec);
}

uint64_t RNHostInstance::_frame_period_usec() const {
	return RNFrameClock::target_period_usec(display, Engine::get_singleton()->get_max_fps());
}

// A task can queue more JavaScript work, such as a snapshot that a synchronous
// call's signal posted to the main-thread queue, so the frame waits for that too.
// A task can also reload, which retires this runtime and leaves nothing to wait for.
bool RNHostInstance::_wait_for_javascript(std::chrono::steady_clock::time_point p_deadline, uint64_t &r_waited_usec) {
	while (true) {
		main_thread->run_queued();
		if (retired || (js_thread->is_idle() && main_thread->size() == 0)) {
			return true;
		}
		if (std::chrono::steady_clock::now() >= p_deadline) {
			return false;
		}
		const uint64_t sleeping = Time::get_singleton()->get_ticks_usec();
		main_thread->wait(p_deadline);
		r_waited_usec += Time::get_singleton()->get_ticks_usec() - sleeping;
	}
}

// Hands JavaScript the events and native state updates queued since the last
// beat, which upstream calls on each rendered frame.
void RNHostInstance::induce_events() {
	run_loop_observers->onRender();
}

void RNHostInstance::retire(std::vector<SurfaceId> p_surfaces) {
	retired = true;
	shaper->retire();
	main_thread->close();
	dev_server.reset();
	log_box->close();
	game_services->free_node();
	scenes->shutdown();
	websockets->shutdown();
	http->shutdown();
	image_http->shutdown();
	if (GodotAlerts *alerts = GodotAlerts::get_singleton()) {
		alerts->shutdown();
	}
	teardown = std::make_unique<RNHostTeardown>(runtime, std::move(p_surfaces), async_storage);
}

bool RNHostInstance::is_finished() const {
	return teardown && teardown->is_finished();
}

bool RNHostInstance::finish(std::chrono::milliseconds p_timeout) {
	if (!teardown->join(p_timeout)) {
		return false;
	}
	teardown.reset();
	blobs->shutdown();
	return true;
}

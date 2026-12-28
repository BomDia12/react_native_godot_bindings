#include "register_types.h"

#include "components/rn_accessibility.h"
#include "components/rn_clip.h"
#include "components/rn_effect_host.h"
#include "components/rn_godot_scene_component_view.h"
#include "components/rn_image_control.h"
#include "components/rn_paint_atlas.h"
#include "components/rn_presentation_control.h"
#include "components/rn_progress_component_views.h"
#include "components/rn_rich_text_component_view.h"
#include "components/rn_scroll_control.h"
#include "components/rn_shader_cache.h"
#include "components/rn_slider_component_view.h"
#include "components/rn_small_controls.h"
#include "components/rn_text_control.h"
#include "components/rn_text_input_control.h"
#include "components/rn_video_component_view.h"
#include "components/rn_view_control.h"
#include "components/rn_viewport_component_view.h"
#include "godot_compat.h"
#include "host/react_native_host.h"
#include "host/rn_feature_flags.h"
#include "host/rn_game_services.h"
#include "host/rn_logging.h"
#include "host/rn_service_settings.h"
#include "interop/rn_component_contract.h"
#include "interop/rn_scene_binding.h"
#include "native_modules/rn_http_service.h"
#include "native_modules/rn_image_service.h"
#include "root_view/react_native_root_view.h"
#include "singletons/react_native_file_singleton.h"
#include "turbomodules/rn_godot_alerts.h"

#ifdef TOOLS_ENABLED
#include "godot_editor_compat.h"

#include "editor/react_native_editor_plugin.h"

#include <godot_cpp/classes/editor_plugin_registration.hpp>
#endif
#include <godot_cpp/classes/engine.hpp>

static ReactNativeFileSingleton *react_native_file_singleton = nullptr;
static GodotAlerts *godot_alerts = nullptr;
static ReactNativeHost *react_native_host = nullptr;

void initialize_react_native_bindings_module(ModuleInitializationLevel p_level) {
	if (p_level == MODULE_INITIALIZATION_LEVEL_CORE) {
		// Upstream fixes its feature flags at first use, so they are installed
		// before anything can touch React Native.
		rn_install_logging();
		rn_install_feature_flags();
		ClassDB::register_class<ReactNativeFileSingleton>();
		react_native_file_singleton = memnew(ReactNativeFileSingleton);
		Engine::get_singleton()->register_singleton("ReactNativeFileSingleton", react_native_file_singleton);
		return;
	}

	if (p_level == MODULE_INITIALIZATION_LEVEL_SCENE) {
		// Android initializes the core level on its UI thread, and the game runs on another.
		rn_capture_main_thread();
		rn_capture_text_server();
		rn_global_def("react_native/text/font_aliases", Dictionary());
		rn_register_image_settings();
		rn_register_service_settings();
		ClassDB::register_class<GodotAlerts>();
		godot_alerts = memnew(GodotAlerts);
		Engine::get_singleton()->register_singleton("GodotAlerts", godot_alerts);
		ClassDB::register_internal_class<RNHostLifecycle>();
		ClassDB::register_internal_class<RNGameServices>();
		ClassDB::register_abstract_class<RNEvaluation>();
		ClassDB::register_internal_class<RNAnnouncer>();
		ClassDB::register_class<ReactNativeHost>();
		react_native_host = memnew(ReactNativeHost);
		Engine::get_singleton()->register_singleton("ReactNativeHost", react_native_host);
		ClassDB::register_internal_class<RNTextControl>();
		ClassDB::register_internal_class<RNViewControl>();
		ClassDB::register_class<RNStyleBox>();
		ClassDB::register_internal_class<RNClipControl>();
		ClassDB::register_internal_class<RNEffectHost>();
		ClassDB::register_internal_class<RNImageControl>();
		ClassDB::register_internal_class<RNModalControl>();
		ClassDB::register_internal_class<RNWindowContent>();
		ClassDB::register_internal_class<RNWindowControl>();
		ClassDB::register_internal_class<RNSwitchControl>();
		ClassDB::register_internal_class<RNActivityIndicatorControl>();
		ClassDB::register_internal_class<RNScrollControl>();
		ClassDB::register_internal_class<RNScrollIndicators>();
		ClassDB::register_internal_class<RNModalOverlay>();
		ClassDB::register_internal_class<RNGodotSceneHost>();
		ClassDB::register_internal_class<RNProgressBarControl>();
		ClassDB::register_internal_class<RNTextureProgressBarControl>();
		ClassDB::register_internal_class<RNRichTextControl>();
		ClassDB::register_internal_class<RNViewportViewControl>();
		ClassDB::register_internal_class<RNVideoControl>();
		ClassDB::register_internal_class<RNSliderHost>();
		ClassDB::register_internal_class<RNTextInputControl>();
		ClassDB::register_class<RNSceneBinding>();
		ClassDB::register_class<RNComponentContract>();
		ClassDB::register_internal_class<RNRootContainer>();
		ClassDB::register_class<ReactNativeRootView>();
#ifdef TOOLS_ENABLED
		rn_register_javascript_language();
#endif
		return;
	}

#ifdef TOOLS_ENABLED
	if (p_level == MODULE_INITIALIZATION_LEVEL_EDITOR) {
		ClassDB::register_internal_class<RNContractDialog>();
		ClassDB::register_internal_class<RNComponentPicker>();
		ClassDB::register_internal_class<RNRootInspectorPlugin>();
		ClassDB::register_internal_class<RNExportPlugin>();
		ClassDB::register_internal_class<RNDebuggerTab>();
		ClassDB::register_internal_class<RNDebuggerPlugin>();
		ClassDB::register_internal_class<RNEditorPanel>();
		ClassDB::register_internal_class<RNJavaScriptSyntaxHighlighter>();
		ClassDB::register_internal_class<ReactNativeEditorPlugin>();
		EditorPlugins::add_by_type<ReactNativeEditorPlugin>();
	}
#endif
}

void uninitialize_react_native_bindings_module(ModuleInitializationLevel p_level) {
	if (p_level == MODULE_INITIALIZATION_LEVEL_SCENE) {
#ifdef TOOLS_ENABLED
		rn_unregister_javascript_language();
#endif
		rn_clear_shader_cache();
		RNPaintAtlas::clear();
		if (react_native_host) {
			Engine::get_singleton()->unregister_singleton("ReactNativeHost");
			memdelete(react_native_host);
			react_native_host = nullptr;
		}
		rn_release_text_server();
		if (godot_alerts) {
			Engine::get_singleton()->unregister_singleton("GodotAlerts");
			memdelete(godot_alerts);
			godot_alerts = nullptr;
		}
	}

	if (p_level == MODULE_INITIALIZATION_LEVEL_CORE && react_native_file_singleton) {
		Engine::get_singleton()->unregister_singleton("ReactNativeFileSingleton");
		memdelete(react_native_file_singleton);
		react_native_file_singleton = nullptr;
	}
}

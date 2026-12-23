#pragma once

#include "rn_component_view_registry.h"

#include <react/renderer/animations/LayoutAnimationDriver.h>
#include <react/renderer/componentregistry/componentNameByReactViewName.h>
#include <react/renderer/uimanager/IMountingManager.h>

#include <atomic>
#include <map>
#include <mutex>
#include <vector>

class RNMainThreadQueue;
struct RNRuntimeTelemetry;

// Forwards transactions to the layout animation driver, and records after each
// pull whether animations remain. Transactions are pulled on the JS thread,
// where they change what the driver's own check reads, so the main thread's
// frame tick reads this record instead.
class RNLayoutAnimationOverride final : public facebook::react::MountingOverrideDelegate {
	std::shared_ptr<facebook::react::LayoutAnimationDriver> driver;
	mutable std::atomic<bool> animating = false;

public:
	explicit RNLayoutAnimationOverride(std::shared_ptr<facebook::react::LayoutAnimationDriver> p_driver) :
			driver(std::move(p_driver)) {}
	bool shouldOverridePullTransaction() const override { return driver->shouldOverridePullTransaction(); }
	std::optional<facebook::react::MountingTransaction> pullTransaction(facebook::react::SurfaceId p_surface, facebook::react::MountingTransaction::Number p_number, const facebook::react::TransactionTelemetry &p_telemetry, facebook::react::ShadowViewMutationList p_mutations) const override;
	bool is_animating() const { return animating.load(std::memory_order_relaxed); }
	std::atomic<bool> tick_queued = false;
};

struct RNMountedSurface {
	RNComponentViewRegistry *views = nullptr;
	std::function<void()> after_mount;
};

// Receives upstream mounting transactions on the JS thread and applies them to
// each surface's component views on the main thread, in commit order.
class RNMountingManager : public facebook::react::IMountingManager {
	std::shared_ptr<RNMainThreadQueue> main_thread;
	std::shared_ptr<const RNComponentViewFactories> factories;
	facebook::react::ComponentRegistryFactory registry_factory;
	std::shared_ptr<facebook::react::IImageLoader> image_loader;

	std::mutex mutex;
	std::map<facebook::react::SurfaceId, std::vector<facebook::react::MountingTransaction>> pending;
	bool flush_scheduled = false;
	facebook::react::SchedulerTaskExecutor scheduler_executor;
	std::function<void(std::function<void()>)> js_thread_runner;
	std::shared_ptr<RNRuntimeTelemetry> telemetry;

	std::map<facebook::react::SurfaceId, RNMountedSurface> surfaces;

	// The Scheduler builds the component registry through this manager's
	// factory; LayoutAnimation needs that registry and context.
	facebook::react::SharedComponentDescriptorRegistry component_registry;
	std::shared_ptr<const facebook::react::ContextContainer> context_container;
	std::shared_ptr<facebook::react::LayoutAnimationDriver> layout_animations;
	std::shared_ptr<RNLayoutAnimationOverride> layout_override;
	std::weak_ptr<facebook::react::UIManager> ui_manager;

	void _flush();
	RNComponentView *_find(facebook::react::Tag p_tag, facebook::react::SurfaceId &r_surface) const;

public:
	RNMountingManager(std::shared_ptr<RNMainThreadQueue> p_main_thread, std::shared_ptr<const RNComponentViewFactories> p_factories, facebook::react::ComponentRegistryFactory p_registry_factory, std::shared_ptr<facebook::react::IImageLoader> p_image_loader);
	~RNMountingManager() override;

	void register_surface(facebook::react::SurfaceId p_surface, const RNMountedSurface &p_mounted);
	// Gives keyboard and screen-reader focus to a focusable mounted view.
	void focus_view(facebook::react::Tag p_tag);
	void unregister_surface(facebook::react::SurfaceId p_surface);
	const std::shared_ptr<const RNComponentViewFactories> &get_factories() const { return factories; }
	// Mount reports lock the shadow tree, so they run on the JS thread.
	void set_js_thread_runner(std::function<void(std::function<void()>)> p_runner) { js_thread_runner = std::move(p_runner); }
	void set_telemetry(std::shared_ptr<RNRuntimeTelemetry> p_telemetry) { telemetry = std::move(p_telemetry); }

	void executeMount(facebook::react::SurfaceId p_surface, facebook::react::MountingTransaction &&p_transaction) override;
	void dispatchCommand(const facebook::react::ShadowView &p_view, const std::string &p_command, const folly::dynamic &p_args) override;
	void setIsJSResponder(const facebook::react::ShadowView &p_view, bool p_is_responder, bool p_block_native_responder) override;
	void synchronouslyUpdateViewOnUIThread(facebook::react::Tag p_tag, const folly::dynamic &p_props) override;
	facebook::react::ComponentRegistryFactory getComponentRegistryFactory() override { return registry_factory; }
	bool hasComponent(const std::string &p_name) override { return factories->has(facebook::react::componentNameByReactViewName(p_name)); }
	void setSchedulerTaskExecutor(facebook::react::SchedulerTaskExecutor &&p_executor) noexcept override;
	std::shared_ptr<facebook::react::IImageLoader> getImageLoader() noexcept override { return image_loader; }
	void setUIManager(std::weak_ptr<facebook::react::UIManager> p_ui_manager) noexcept override;
	// Advances running layout animations by one frame; their interpolated
	// mutations arrive as ordinary mount transactions.
	void tick_layout_animations();
	bool has_layout_animations() const { return layout_animations != nullptr; }
};

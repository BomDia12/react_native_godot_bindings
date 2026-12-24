#pragma once

#include "rn_component_view.h"

#include <react/renderer/mounting/ShadowViewMutation.h>

#include <functional>
#include <unordered_map>
#include <unordered_set>
#include <vector>

using RNComponentViewFactory = std::function<std::unique_ptr<RNComponentView>(const facebook::react::ShadowView &)>;

// Component names mapped to the factories that create their Godot views.
// Names without a factory use the fallback.
class RNComponentViewFactories {
	std::unordered_map<std::string, RNComponentViewFactory> factories;
	RNComponentViewFactory fallback;

public:
	void add(const std::string &p_component_name, RNComponentViewFactory p_factory) { factories[p_component_name] = std::move(p_factory); }
	void set_fallback(RNComponentViewFactory p_factory) { fallback = std::move(p_factory); }
	bool has(const std::string &p_component_name) const { return factories.contains(p_component_name); }
	const RNComponentViewFactory *find(const std::string &p_component_name) const;
	const RNComponentViewFactory &get_fallback() const { return fallback; }
};

// Maps one surface's React tags to their component views and applies mounting
// mutations in order.
class RNComponentViewRegistry {
	std::shared_ptr<const RNComponentViewFactories> factories;
	std::unique_ptr<RNComponentView> root;
	std::unordered_map<facebook::react::Tag, std::unique_ptr<RNComponentView>> views;
	bool changing = false;
	bool closed = false;
	std::shared_ptr<const RNThemeMetrics> theme;
	std::unordered_set<std::string> reported_unknown;
	std::vector<std::pair<facebook::react::Tag, facebook::react::Tag>> removed;
	// Removed views the transaction doesn't delete, which it may insert again.
	std::vector<std::pair<facebook::react::Tag, facebook::react::Tag>> moving;
	std::unordered_set<facebook::react::Tag> deleting;
	std::unordered_set<facebook::react::Tag> focus_references;
	std::unordered_set<facebook::react::Tag> mounting_observers;
	std::function<void(RNComponentView *)> change_listener;
	std::function<void(facebook::react::Tag)> destroy_listener;

	void _mutate(const facebook::react::ShadowViewMutation &p_mutation);
	void _finish_mutations();
	void _destroy_views();
	void _track(RNComponentView *p_view);
	void _resolve_focus_references();

public:
	RNComponentViewRegistry(std::shared_ptr<const RNComponentViewFactories> p_factories, std::unique_ptr<RNComponentView> p_root);

	bool is_root(facebook::react::Tag p_tag) const { return root && root->get_tag() == p_tag; }
	RNComponentView *find(facebook::react::Tag p_tag) const;
	RNComponentView *find_for_control(Control *p_control) const;
	RNComponentView *find_by_native_id(const std::string &p_native_id) const;
	void set_change_listener(std::function<void(RNComponentView *)> p_listener) { change_listener = std::move(p_listener); }
	void set_destroy_listener(std::function<void(facebook::react::Tag)> p_listener) { destroy_listener = std::move(p_listener); }

	void create(const facebook::react::ShadowView &p_view);
	void destroy(facebook::react::Tag p_tag);
	void insert(facebook::react::Tag p_parent, facebook::react::Tag p_child, int p_index);
	void remove(facebook::react::Tag p_parent, facebook::react::Tag p_child);
	void update(const facebook::react::ShadowView &p_old, const facebook::react::ShadowView &p_new);
	void apply(const facebook::react::ShadowViewMutationList &p_mutations);
	// Runs work that changes the views. It can reach game code that closes this
	// registry, which then keeps the views until the work ends.
	void change(const std::function<void()> &p_work);
	void close();
	void set_theme(std::shared_ptr<const RNThemeMetrics> p_theme);
};

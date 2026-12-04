import { createElement } from 'react';
import { Callable, Control, ReactUiRoot, ResourceLoader } from 'godot';
import { createRoot, registerTexture, type ReactRoot } from 'godot-react-ui';
import { ComparisonHud } from './hud_view';

export default class Hud extends Control {
  private root?: ReactRoot;

  override _ready(): void {
    const world = this.get_parent().get('world');
    const surface = new ReactUiRoot();
    surface.set_name('Root');
    this.add_child(surface);
    surface.set_anchors_and_offsets_preset(Control.LayoutPreset.PRESET_FULL_RECT);
    registerTexture(surface, 'icon', ResourceLoader.load('res://assets/icon.png'));
    registerTexture(surface, 'minimap', world.get('minimap').get_texture());
    this.root = createRoot(surface, {
      // A GodotJS Callable holds its function strongly, so unmount() must disconnect it.
      subscribeToEvents: listener => {
        const callable = Callable.create(listener);
        surface.events_ready.connect(callable);
        return () => surface.events_ready.disconnect(callable);
      },
    });
    this.root.render(createElement(ComparisonHud, { world }));
  }

  override _process(): void {
    this.root?.dispatchEvents();
  }

  override _exit_tree(): void {
    this.root?.unmount();
    this.root = undefined;
  }
}

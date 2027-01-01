import React from 'react';
import {AppRegistry, StyleSheet, Text, View} from 'react-native';

import './interaction.entry';
import './multi_root.entry';
import './transaction.entry';
import './platform.entry';
import './component_registry.entry';
import './native_module.entry';
import './native_animated.entry';
import './engine_integration.entry';
import './game_ui.entry';
import './upstream_components.entry';
import './animation_frames.entry';
import './multi_touch.entry';
import './touch_buttons.entry';
import './world_input.entry';
import './layered_roots.entry';
import './instrumentation.entry';
import './image_budget.entry';
import './stress.entry';
import './frame_wait.entry';
import './text_layout.entry';
import './input_overrides.entry';
import './root_script.entry';
import './frame_drain.entry';
import './native_sizing.entry';
import './glyph_offsets.entry';
import './color_glyphs.entry';
import './draw_batches.entry';
import './touch_lists.entry';
import './text_input.entry';
import './uncaught_errors.entry';
import './phone.entry';
import './accessibility.entry';
import './reference';

const styles = StyleSheet.create({
  container: {
    flex: 1,
    padding: 16,
    backgroundColor: '#123456',
    opacity: 0.8,
  },
  sentinel: {
    color: '#00ff00',
    fontSize: 20,
  },
});

const App = () => (
  <View style={styles.container}>
    <Text style={styles.sentinel}>Baseline commit OK</Text>
  </View>
);

AppRegistry.registerComponent('GodotApp', () => App);

global.__godotBoundaryErrors = [];
global.__godotBoundaryCaught = false;

class SurfaceErrorBoundary extends React.Component {
  state = {failed: false};

  componentDidCatch() {
    global.__godotBoundaryCaught = true;
    global.__godotBoundaryErrors.push(this.props.rootTag);
    this.setState({failed: true});
  }

  render() {
    return this.state.failed ? null : this.props.children;
  }
}

AppRegistry.setWrapperComponentProvider(parameters => props => (
  <SurfaceErrorBoundary rootTag={parameters.rootTag} {...props} />
));

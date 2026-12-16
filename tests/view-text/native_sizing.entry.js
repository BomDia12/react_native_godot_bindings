import React from 'react';
import ActivityIndicatorViewNativeComponent from 'react-native/Libraries/Components/ActivityIndicator/ActivityIndicatorViewNativeComponent';
import {AppRegistry, Image, ScrollView, StyleSheet, Switch, View} from 'react-native';
import GodotProgressBar from 'react-native-godot/GodotProgressBar';
import GodotTextureProgressBar from 'react-native-godot/GodotTextureProgressBar';
import GodotVideo from 'react-native-godot/GodotVideo';
import GodotViewportView from 'react-native-godot/GodotViewportView';

const TEXTURE = {uri: 'res://smoke/tests/game_components/under.png'};

// Every component whose Godot control has its own minimum size, as the host
// component, since ActivityIndicator lays out a View around it. Those that
// lay out children hold one that overflows them; the others measure
// themselves, which makes them leaves. A vertical ScrollView's minimum width
// is its content's, and an unexpanded video's minimum is its frame size.
const KINDS = {
  switch: props => <Switch value {...props} />,
  activity: props => <ActivityIndicatorViewNativeComponent {...props} />,
  progress: props => <GodotProgressBar value={1} {...props} />,
  textureProgress: props => <GodotTextureProgressBar value={1} underTexture={TEXTURE} progressTexture={TEXTURE} {...props} />,
  image: props => <Image source={TEXTURE} {...props} />,
  scroll: props => <ScrollView contentContainerStyle={styles.content} {...props} />,
  video: props => <GodotVideo source="res://smoke/tests/game_components/clip.ogv" expand={false} {...props} />,
  viewport: props => <GodotViewportView viewport="sizing" {...props} />,
};
const WITH_CHILDREN = ['textureProgress', 'scroll', 'video', 'viewport'];

const layouts = {};
global.__nativeSizing = {kinds: Object.keys(KINDS), withChildren: WITH_CHILDREN, layouts};

const record = id => event => {
  event.currentTarget.measure((x, y, width, height, pageX, pageY) => {
    layouts[id] = {x: pageX, y: pageY, width, height};
  });
};

function NativeSizingApp() {
  return (
    <View style={styles.fill}>
      {Object.entries(KINDS).map(([kind, render]) => (
        <View key={kind} style={styles.row}>
          {render({
            nativeID: `${kind}_small`,
            style: styles.small,
            onLayout: record(`${kind}_small`),
            children: WITH_CHILDREN.includes(kind) ? <View nativeID={`${kind}_child`} style={styles.overflowing} onLayout={record(`${kind}_child`)} /> : undefined,
          })}
          {render({nativeID: `${kind}_large`, style: styles.large, onLayout: record(`${kind}_large`)})}
        </View>
      ))}
    </View>
  );
}

const styles = StyleSheet.create({
  fill: {flex: 1},
  row: {flexDirection: 'row', alignItems: 'flex-start', height: 130},
  small: {width: 2, height: 2, flexGrow: 0, marginRight: 4},
  large: {width: 220, height: 120, flexGrow: 0, marginRight: 4},
  overflowing: {width: 300, height: 200},
  content: {width: 240},
});

AppRegistry.registerComponent('NativeSizingApp', () => NativeSizingApp);

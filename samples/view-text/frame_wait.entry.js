import React, {memo} from 'react';
import {AppRegistry, Pressable, Text, View} from 'react-native';
import {call, getBinding, useGodotScene} from 'react-native-godot/scene';

const PRESS_RENDER_MS = 8;

// Renders far slower than the other changes, so the frame wait has to learn
// presses from how long the frames that stopped waiting for them took.
const PressCount = memo(function PressCount({presses}) {
  const end = performance.now() + PRESS_RENDER_MS;
  while (performance.now() < end) {}
  return <Text>{`presses ${presses}`}</Text>;
});

// Shows values the game changes while it processes, and presses whose handler
// calls the game synchronously and shows the result through the snapshot.
function FrameWaitApp({rootTag}) {
  const scene = useGodotScene(rootTag);
  const press = () => call(rootTag, getBinding(rootTag).binding, 'press');
  return (
    <View style={{flex: 1}}>
      <Text>{`process ${scene ? scene.value.processed : -1}`}</Text>
      <Text>{`physics ${scene ? scene.value.physics : -1}`}</Text>
      <Pressable nativeID="press" onPress={press} style={{width: 120, height: 40, backgroundColor: '#335577'}}>
        <PressCount presses={scene ? scene.value.presses : -1} />
      </Pressable>
    </View>
  );
}

AppRegistry.registerComponent('GodotFrameWaitApp', () => FrameWaitApp);

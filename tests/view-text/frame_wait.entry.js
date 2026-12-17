import React, {memo, useState} from 'react';
import {AppRegistry, Pressable, Text, View} from 'react-native';
import {useInputAction} from 'react-native-godot/input';
import {call, getBinding, useGodotScene} from 'react-native-godot/scene';

const PRESS_RENDER_MS = 8;
const ACTION_RENDER_MS = 16;

// Renders far slower than the other changes, so the frame wait has to learn
// presses from how long the frames that stopped waiting for them took.
const PressCount = memo(function PressCount({presses}) {
  const end = performance.now() + PRESS_RENDER_MS;
  while (performance.now() < end) {}
  return <Text>{`presses ${presses}`}</Text>;
});

// Renders slower than presses, so the frame wait has to learn the work that
// input events start before their frame begins.
const ActionCount = memo(function ActionCount({actions}) {
  const end = performance.now() + ACTION_RENDER_MS;
  while (performance.now() < end) {}
  return <Text>{`actions ${actions}`}</Text>;
});

// Shows values the game changes while it processes, presses whose handler
// calls the game synchronously and shows the result through the snapshot, and
// how many events of the game's action arrived.
function FrameWaitApp({rootTag}) {
  const scene = useGodotScene(rootTag);
  const [actions, setActions] = useState(0);
  useInputAction('frame_wait_action', () => setActions(count => count + 1));
  const press = () => call(rootTag, getBinding(rootTag).binding, 'press');
  return (
    <View style={{flex: 1}}>
      <Text>{`process ${scene ? scene.value.processed : -1}`}</Text>
      <Text>{`physics ${scene ? scene.value.physics : -1}`}</Text>
      <Pressable nativeID="press" onPress={press} style={{width: 120, height: 40, backgroundColor: '#335577'}}>
        <PressCount presses={scene ? scene.value.presses : -1} />
      </Pressable>
      <ActionCount actions={actions} />
    </View>
  );
}

AppRegistry.registerComponent('GodotFrameWaitApp', () => FrameWaitApp);

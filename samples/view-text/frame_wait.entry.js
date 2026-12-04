import React, {useState} from 'react';
import {AppRegistry, Pressable, Text, View} from 'react-native';
import {call, getBinding, useGodotScene} from 'react-native-godot/scene';

// Shows values the game changes while it processes, and counts presses whose
// handler calls the game synchronously.
function FrameWaitApp({rootTag}) {
  const scene = useGodotScene(rootTag);
  const [presses, setPresses] = useState(0);
  const press = () => {
    call(rootTag, getBinding(rootTag).binding, 'press');
    setPresses(count => count + 1);
  };
  return (
    <View style={{flex: 1}}>
      <Text>{`process ${scene ? scene.value.processed : -1}`}</Text>
      <Text>{`physics ${scene ? scene.value.physics : -1}`}</Text>
      <Pressable nativeID="press" onPress={press} style={{width: 120, height: 40, backgroundColor: '#335577'}}>
        <Text>{`presses ${presses}`}</Text>
      </Pressable>
    </View>
  );
}

AppRegistry.registerComponent('GodotFrameWaitApp', () => FrameWaitApp);

import React, {useLayoutEffect, useRef} from 'react';
import {AppRegistry, View} from 'react-native';
import {call, getBinding, useGodotScene} from 'react-native-godot/scene';

// Mounts a new view for every width the game sets, measures it synchronously
// as soon as it mounts, and tells the game what the measure returned.
function MeasuredView({rootTag, width}) {
  const view = useRef(null);
  useLayoutEffect(() => {
    view.current.measure((x, y, measuredWidth) => {
      call(rootTag, getBinding(rootTag).binding, 'report', [measuredWidth]);
    });
  }, [rootTag]);
  return <View ref={view} nativeID="measured" style={{width, height: 20, backgroundColor: '#557733'}} />;
}

function FrameDrainApp({rootTag}) {
  const scene = useGodotScene(rootTag);
  const width = scene ? scene.value.width : 0;
  return <View style={{flex: 1}}>{width > 0 && <MeasuredView key={width} rootTag={rootTag} width={width} />}</View>;
}

AppRegistry.registerComponent('GodotFrameDrainApp', () => FrameDrainApp);

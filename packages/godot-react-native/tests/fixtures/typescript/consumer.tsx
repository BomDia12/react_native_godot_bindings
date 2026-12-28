import React, {useRef, useState} from 'react';
import {type HostInstance, Platform, View} from 'react-native';
import type {GodotColor} from 'godot-react-native';
import {GodotAppRegistry, useGodotAlert} from 'godot-react-native/app-registry';
import GodotScene from 'godot-react-native/GodotScene';
import GodotWindow from 'godot-react-native/GodotWindow';
import {withGodotContract} from 'godot-react-native/contracts';
import {fontFamily} from 'godot-react-native/fonts';
import {postGodotMessage, useGodotMessage, usePostGodotMessage} from 'godot-react-native/messages';
import {getGodotModule, useGodotModule} from 'godot-react-native/modules';
import {useGodotRootState} from 'godot-react-native/root';
import {call, onChanged, useGodotScene} from 'godot-react-native/scene';
import 'godot-react-native/setup';
import {TouchButton, useFinger} from 'godot-react-native/touch';
import {color, int64} from 'godot-react-native/values';

type Enemy = {health: number};

function Probe({rootTag}: {rootTag: number}) {
  const scene = useGodotScene<Enemy>(rootTag);
  const alert = useGodotAlert();
  const health: number | undefined = scene?.value.health;
  const os = Platform.OS === 'godot' ? Platform.constants.hostOS : Platform.OS;
  const window = useRef<HostInstance>(null);
  const minimap = useRef<HostInstance>(null);
  const {processing, safeAreaInsets} = useGodotRootState();
  const paused: boolean = !processing;
  onChanged(rootTag, change => change.sequence).remove();
  return (
    <View onRightClick={event => event.nativeEvent.pageX} godotContextMenu={[{id: 'heal', label: 'Heal'}]}>
      <GodotWindow ref={window} title="Details" width={320} onResize={event => event.nativeEvent.width}>
        <View onTouchEnd={() => scene && call<Enemy>(rootTag, scene.handle, 'heal', [health ?? 0, color(1, 0, 0), int64(7), os, fontFamily(1)])} />
      </GodotWindow>
      <View onTouchEnd={() => alert('Title')} />
      <GodotScene ref={minimap} source="res://minimap.tscn" nativeID="minimap" onError={event => event.nativeEvent.message} />
      <View style={{paddingTop: safeAreaInsets.top}} />
      {paused ? <View nextFocusDown={1} hasTVPreferredFocus /> : null}
    </View>
  );
}

GodotAppRegistry.registerComponent('Probe', () => Probe);

function Scoreboard({score, tint, onReset}: {score: number; tint: GodotColor; onReset: (playerId: string) => void}) {
  const post = usePostGodotMessage();
  useGodotMessage<{points: number}>('scored', payload => post('seen', payload.points));
  const scores = useGodotModule<{best: number}>('Scores');
  const best: number | undefined = scores?.value.best;
  return <View style={{backgroundColor: tint, borderColor: color(tint.r, 0, 0)}} onTouchEnd={() => onReset(String(score + (best ?? 0)))} />;
}

GodotAppRegistry.registerComponent('Scoreboard', () => withGodotContract(Scoreboard, {reset: 'onReset'}));
GodotAppRegistry.registerComponent('Scores', () => withGodotContract(Scoreboard, {reset: {prop: 'onReset', arguments: 1}}));
function Controls() {
  const [thumb, setThumb] = useState({dx: 0, dy: 0});
  const finger = useFinger({onMove: setThumb, onEnd: (_finger, canceled: boolean) => setThumb({dx: 0, dy: canceled ? 1 : 0})});
  return (
    <View {...finger} style={{left: thumb.dx}}>
      <TouchButton onPressIn={() => {}} onPress={() => {}} hitSlop={8} style={({pressed}) => pressed && {opacity: 0.5}}>
        {({pressed}) => <View collapsable={!pressed} />}
      </TouchButton>
    </View>
  );
}

GodotAppRegistry.registerComponent('Controls', () => Controls);
postGodotMessage('ready');
const total: number = getGodotModule('Scores').call<number>('total', 1, 2);

const padding: number = Platform.select({godot: 1, default: 2});
const shared: string | undefined = Platform.select({ios: 'a', android: 'b'});
const androidOnly: boolean = Platform.OS === 'android' && Platform.Version >= 31;

// @ts-expect-error the platform is misspelled
Platform.select({godto: 1});
// @ts-expect-error scene snapshots are typed by the caller
const wrong: string = useGodotScene<Enemy>(1)?.value.health;

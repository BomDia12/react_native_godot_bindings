import React, {useEffect, useRef, useState} from 'react';
import {Animated, AppRegistry, BackHandler, Easing, findNodeHandle, Modal, Pressable, StyleSheet, Switch, Text, TextInput, View} from 'react-native';
import GodotScene from 'godot-react-native/GodotScene';
import GodotWindow from 'godot-react-native/GodotWindow';
import {useGodotRootState} from 'godot-react-native/root';

global.__godotEmbedding = {};
global.__godotRootStates = {};
global.__godotTimers = {fired: 0};
global.__godotScenes = {loads: [], errors: []};
global.__godotGamepad = {presses: [], backPresses: 0, handlesBack: true, closeRequests: 0, otherCloseRequests: 0};

global.__godotStartTimer = delay => {
  global.__godotTimers.fired = 0;
  setTimeout(() => {
    global.__godotTimers.fired += 1;
  }, delay);
};

// Each root names itself through its initial properties.
function EmbeddingApp({label}) {
  const textRef = useRef(null);
  return (
    <View style={styles.content}>
      <Text
        ref={textRef}
        onLayout={event => {
          const {width} = event.nativeEvent.layout;
          textRef.current?.measureInWindow((x, y) => {
            global.__godotEmbedding[label] = {textWidth: width, windowX: x, windowY: y};
          });
        }}>
        Embedded text
      </Text>
      {label === 'normal' && <TextInput nativeID="input" style={styles.input} />}
    </View>
  );
}

function RootStateApp({label, ...others}) {
  const state = useGodotRootState();
  global.__godotRootStates[label] = {...state, others: Object.keys(others)};
  const translateX = useRef(new Animated.Value(0)).current;
  // A point for each millisecond.
  useEffect(() => {
    Animated.timing(translateX, {toValue: 60000, duration: 60000, easing: Easing.linear, useNativeDriver: true}).start();
  }, [translateX]);
  return <Animated.View nativeID="animated" style={[styles.fill, {transform: [{translateX}]}]} />;
}

let setSceneSource = null;
global.__godotSetSceneSource = source => setSceneSource?.(source);

function GodotSceneApp() {
  const [source, setSource] = useState('res://smoke/tests/godot_scene/Panel.tscn');
  setSceneSource = setSource;
  return (
    <View style={styles.row}>
      <GodotScene
        nativeID="panel"
        source={source}
        style={styles.scene}
        onLoad={() => global.__godotScenes.loads.push(source)}
        onError={event => global.__godotScenes.errors.push(event.nativeEvent.message)}
      />
      <GodotScene
        nativeID="sprite"
        source="res://smoke/tests/godot_scene/Sprite.tscn"
        style={styles.scene}
        onLoad={() => global.__godotScenes.loads.push('sprite')}
      />
    </View>
  );
}

// Views that share a tree with the scene, which leaves the tree with them.
function GodotSceneLeavingApp({source, others}) {
  return (
    <View collapsable={false} style={styles.fill}>
      <View collapsable={false}>
        <GodotScene nativeID="leaving" source={source} style={styles.scene} />
      </View>
      <View collapsable={false}>
        {Array.from({length: others}, (_, index) => (
          <View key={index} collapsable={false} />
        ))}
      </View>
    </View>
  );
}

function GodotSceneNestedApp() {
  return (
    <View style={styles.fill}>
      <Text>Nested</Text>
    </View>
  );
}

const backListener = () => {
  global.__godotGamepad.backPresses += 1;
  return global.__godotGamepad.handlesBack;
};
let backSubscription = null;
global.__godotListenForBack = listening => {
  backSubscription?.remove();
  backSubscription = listening ? BackHandler.addEventListener('hardwareBackPress', backListener) : null;
};

// The first button skips the second when focus moves down or forward.
function GamepadApp() {
  const lastRef = useRef(null);
  const [lastTag, setLastTag] = useState(null);
  const [late, setLate] = useState(null);
  const [dialogOpen, setDialogOpen] = useState(false);
  const [dialogWindow, setDialogWindow] = useState(null);
  useEffect(() => setLastTag(findNodeHandle(lastRef.current)), []);
  global.__godotGamepadClearNextFocus = () => setLastTag(null);
  global.__godotGamepadShowLate = setLate;
  global.__godotGamepadOpenDialog = () => setDialogOpen(true);
  global.__godotGamepadShowDialogWindow = setDialogWindow;
  const press = name => () => global.__godotGamepad.presses.push(name);
  return (
    <View style={styles.fill}>
      <Pressable
        nativeID="first"
        focusable
        hasTVPreferredFocus
        nextFocusDown={lastTag ?? undefined}
        nextFocusForward={lastTag ?? undefined}
        onPress={press('first')}
        style={styles.button}
      />
      <Pressable nativeID="middle" focusable onPress={press('middle')} style={styles.button} />
      <Pressable nativeID="last" ref={lastRef} focusable onPress={press('last')} style={styles.button} />
      {late && <View nativeID="late" focusable={late === 'focusable'} hasTVPreferredFocus style={styles.button} />}
      {late && <View nativeID="sentinel" focusable hasTVPreferredFocus style={styles.button} />}
      <Modal
        transparent
        visible={dialogOpen}
        onRequestClose={() => {
          global.__godotGamepad.closeRequests += 1;
          setDialogOpen(false);
        }}>
        <Pressable nativeID="confirm" focusable hasTVPreferredFocus onPress={press('confirm')} style={styles.button} />
        <Pressable nativeID="cancel" focusable onPress={press('cancel')} style={styles.button} />
      </Modal>
      {dialogWindow && (
        <GodotWindow title="Dialog" width={200} height={100}>
          <Pressable nativeID="windowButton" focusable style={styles.button} />
          <View nativeID="windowSpace" style={styles.fill} />
          <Modal
            transparent
            visible={dialogWindow === 'open'}
            onRequestClose={() => {
              global.__godotGamepad.closeRequests += 1;
              setDialogWindow('closed');
            }}>
            <Pressable nativeID="windowConfirm" focusable hasTVPreferredFocus style={styles.button} />
          </Modal>
        </GodotWindow>
      )}
    </View>
  );
}

// A second root beside the gamepad's, with a dialog and a native control of its own.
function OtherRootApp() {
  const aboveRef = useRef(null);
  const [aboveTag, setAboveTag] = useState(null);
  const [dialogOpen, setDialogOpen] = useState(false);
  useEffect(() => setAboveTag(findNodeHandle(aboveRef.current)), []);
  global.__godotGamepadOpenOtherDialog = () => setDialogOpen(true);
  return (
    <View style={styles.fill}>
      <View nativeID="above" ref={aboveRef} focusable style={styles.button} />
      <Switch nativeID="switch" hasTVPreferredFocus nextFocusUp={aboveTag ?? undefined} />
      <Modal
        transparent
        visible={dialogOpen}
        onRequestClose={() => {
          global.__godotGamepad.otherCloseRequests += 1;
          setDialogOpen(false);
        }}>
        <View nativeID="otherDialog" style={styles.button} />
      </Modal>
    </View>
  );
}

const styles = StyleSheet.create({
  content: {
    height: 48,
    alignItems: 'flex-start',
  },
  input: {
    width: 100,
    height: 24,
  },
  fill: {
    flex: 1,
  },
  row: {
    flex: 1,
    flexDirection: 'row',
  },
  scene: {
    width: 100,
    height: 80,
  },
  button: {
    width: 60,
    height: 24,
    marginBottom: 8,
    backgroundColor: '#335577',
  },
});

AppRegistry.registerComponent('GodotEmbeddingApp', () => EmbeddingApp);
AppRegistry.registerComponent('GodotRootStateApp', () => RootStateApp);
AppRegistry.registerComponent('GodotOtherRootApp', () => OtherRootApp);
AppRegistry.registerComponent('GodotSceneApp', () => GodotSceneApp);
AppRegistry.registerComponent('GodotSceneLeavingApp', () => GodotSceneLeavingApp);
AppRegistry.registerComponent('GodotSceneNestedApp', () => GodotSceneNestedApp);
AppRegistry.registerComponent('GodotGamepadApp', () => GamepadApp);

import React, {useRef, useState} from 'react';
import {AppRegistry, Modal, PanResponder, StyleSheet, View} from 'react-native';
import {TouchButton, useFinger} from 'godot-react-native/touch';

const fixture = (global.__touchButtons = {events: [], stick: null, pan: null, set: () => {}});
const record = name => () => fixture.events.push(name);

function Stick() {
  const finger = useFinger({
    onStart: record('stick start'),
    onMove: ({dx, dy}) => (fixture.stick = [dx, dy]),
    onEnd: (_finger, canceled) => fixture.events.push(canceled ? 'stick canceled' : 'stick end'),
  });
  return <View nativeID="stick" {...finger} style={styles.pad} />;
}

function Pan() {
  const responder = useRef(
    PanResponder.create({
      onStartShouldSetPanResponder: () => true,
      onPanResponderGrant: record('pan start'),
      onPanResponderMove: (_event, {dx}) => (fixture.pan = dx),
      onPanResponderRelease: record('pan end'),
      onPanResponderTerminate: record('pan canceled'),
    }),
  ).current;
  return <View nativeID="pan" {...responder.panHandlers} style={styles.pad} />;
}

function Button({name, ...props}) {
  return (
    <TouchButton
      nativeID={name}
      focusable
      onPressIn={record(name + ' in')}
      onPress={record(name + ' press')}
      onPressOut={record(name + ' out')}
      style={({pressed}) => [styles.button, pressed && styles.pressed]}
      {...props}>
      {({pressed}) => <View nativeID={name + (pressed ? '_down' : '_up')} style={styles.label} />}
    </TouchButton>
  );
}

function TouchButtonsApp() {
  const [jump, setJump] = useState({});
  fixture.set = setJump;
  return (
    <View style={styles.row}>
      <Stick />
      <Pan />
      <Button name="fire" hitSlop={10} />
      {jump && <Button name="jump" disabled={jump.disabled} />}
      {jump?.dialog && (
        <Modal transparent>
          <Button name="confirm" />
        </Modal>
      )}
    </View>
  );
}

AppRegistry.registerComponent('GodotTouchButtonsApp', () => TouchButtonsApp);

const styles = StyleSheet.create({
  row: {flex: 1, flexDirection: 'row', padding: 40, gap: 40},
  pad: {width: 120, height: 120, backgroundColor: '#335577'},
  button: {width: 80, height: 80, backgroundColor: '#aa3333'},
  pressed: {backgroundColor: '#ff6666'},
  label: {width: 20, height: 20, backgroundColor: '#ffffff'},
});

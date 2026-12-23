import React, {useEffect, useState} from 'react';
import {AppRegistry, AppState, BackHandler, Keyboard, KeyboardAvoidingView, Pressable, StyleSheet, Text, TextInput, useWindowDimensions, Vibration, View} from 'react-native';
import {useGodotRootState} from 'godot-react-native/root';

const phone = {presses: 0, vibrations: 0, backPresses: 0, text: '', keyboardHeight: 0, appStates: []};
global.__godotPhone = phone;

function Button({nativeID, label, onPress}) {
  return (
    <Pressable nativeID={nativeID} style={({pressed}) => [styles.button, pressed && styles.pressed]} onPress={onPress}>
      <Text style={styles.label}>{label}</Text>
    </Pressable>
  );
}

function PhoneApp() {
  const [text, setText] = useState('');
  const [presses, setPresses] = useState(0);
  const {safeAreaInsets} = useGodotRootState();
  const {width, height} = useWindowDimensions();
  Object.assign(phone, {text, presses, safeAreaInsets, window: {width, height}});
  useEffect(() => {
    const subscriptions = [
      BackHandler.addEventListener('hardwareBackPress', () => {
        phone.backPresses += 1;
        return true;
      }),
      Keyboard.addListener('keyboardDidShow', event => {
        phone.keyboardHeight = event.endCoordinates.height;
      }),
      Keyboard.addListener('keyboardDidHide', () => {
        phone.keyboardHeight = 0;
      }),
      AppState.addEventListener('change', state => phone.appStates.push(state)),
    ];
    return () => subscriptions.forEach(subscription => subscription.remove());
  }, []);
  return (
    <KeyboardAvoidingView
      behavior="padding"
      style={[
        styles.fill,
        {
          marginTop: safeAreaInsets.top,
          marginLeft: safeAreaInsets.left,
          marginBottom: safeAreaInsets.bottom,
          marginRight: safeAreaInsets.right,
        },
      ]}>
      <View style={styles.buttons}>
        <Button nativeID="press" label={`Pressed ${presses}`} onPress={() => setPresses(presses + 1)} />
        <Button
          nativeID="vibrate"
          label="Vibrate"
          onPress={() => {
            Vibration.vibrate(500);
            phone.vibrations += 1;
          }}
        />
      </View>
      <View style={styles.fill} />
      <TextInput nativeID="input" value={text} onChangeText={setText} style={styles.input} />
    </KeyboardAvoidingView>
  );
}

const styles = StyleSheet.create({
  fill: {
    flex: 1,
  },
  buttons: {
    flexDirection: 'row',
  },
  button: {
    flex: 1,
    height: 240,
    justifyContent: 'center',
    backgroundColor: '#335577',
    borderWidth: 2,
    borderColor: '#ffffff',
  },
  pressed: {
    backgroundColor: '#ddaa33',
  },
  label: {
    color: '#ffffff',
    fontSize: 36,
    textAlign: 'center',
  },
  input: {
    height: 120,
    fontSize: 36,
    color: '#000000',
    backgroundColor: '#ffffff',
  },
});

AppRegistry.registerComponent('GodotPhoneApp', () => PhoneApp);

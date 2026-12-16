import React from 'react';
import {AppRegistry, Pressable, StyleSheet, View} from 'react-native';

const state = {keys: [], presses: 0};
global.__rootScript = state;

function RootScriptApp() {
  return (
    <View style={styles.fill}>
      <View
        nativeID="keys"
        focusable
        style={styles.target}
        onKeyDown={event => {
          state.keys.push(event.nativeEvent.code);
        }}
      />
      <Pressable
        nativeID="press"
        style={styles.target}
        onPress={() => {
          state.presses += 1;
        }}
      />
    </View>
  );
}

const styles = StyleSheet.create({
  fill: {width: 200, padding: 10},
  target: {width: 80, height: 40, marginBottom: 10, backgroundColor: '#3366cc'},
});

AppRegistry.registerComponent('RootScriptApp', () => RootScriptApp);

import React from 'react';
import {AppRegistry, StyleSheet, Text, TextInput, View} from 'react-native';

const LOOKS = {
  plain: {},
  bold: {fontWeight: 'bold'},
  slanted: {fontStyle: 'italic'},
  boldSlanted: {fontWeight: '900', fontStyle: 'italic'},
};

function ColorGlyphsApp() {
  return (
    <View style={styles.screen}>
      {Object.entries(LOOKS).map(([name, look]) => (
        <Text key={name} nativeID={name} style={[styles.text, look]}>
          💰💰
        </Text>
      ))}
      <Text nativeID="shadowed" style={[styles.text, LOOKS.bold, styles.shadow]}>
        💰💰
      </Text>
      <TextInput nativeID="line" defaultValue="💰💰" style={[styles.text, styles.field, {fontWeight: '600'}]} />
      <TextInput nativeID="lines" multiline defaultValue="💰💰" style={[styles.text, styles.field, {fontWeight: '800'}]} />
      <TextInput nativeID="typed" autoFocus style={[styles.text, styles.field, {fontFamily: 'res://assets/color_font/bold.tres'}]} />
    </View>
  );
}

const styles = StyleSheet.create({
  screen: {flex: 1, alignItems: 'flex-start', backgroundColor: '#000000'},
  text: {fontSize: 32, fontFamily: 'res://assets/color_font/color.ttf', color: '#ffffff'},
  shadow: {textShadowColor: '#ff0000', textShadowOffset: {width: 0, height: 0}},
  field: {width: 200, height: 40, padding: 0},
});

AppRegistry.registerComponent('ColorGlyphsApp', () => ColorGlyphsApp);

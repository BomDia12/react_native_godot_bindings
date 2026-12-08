import React from 'react';
import {AppRegistry, StyleSheet, Text, View} from 'react-native';

global.__godotTextLayout = {};

const LONG = 'a sentence that is far too long for its box';

function TextLayoutApp() {
  const record = name => event => {
    global.__godotTextLayout[name] = event.nativeEvent.lines;
  };
  return (
    <View style={styles.column}>
      <Text onTextLayout={record('natural')}>aligned</Text>
      <Text style={styles.rtl} onTextLayout={record('naturalRtl')}>
        aligned
      </Text>
      <Text style={styles.right} onTextLayout={record('right')}>
        aligned
      </Text>
      <Text style={[styles.rtl, styles.left]} onTextLayout={record('leftRtl')}>
        aligned
      </Text>
      <Text style={styles.start} onTextLayout={record('start')}>
        aligned
      </Text>
      <Text style={[styles.rtl, styles.start]} onTextLayout={record('startRtl')}>
        aligned
      </Text>
      <Text style={styles.end} onTextLayout={record('end')}>
        aligned
      </Text>
      <Text style={[styles.rtl, styles.end]} onTextLayout={record('endRtl')}>
        aligned
      </Text>
      <Text style={styles.capitalize} onTextLayout={record('capitalize')}>
        hello big world
      </Text>
      <Text style={styles.uppercase} onTextLayout={record('uppercase')}>
        straße
      </Text>
      <Text numberOfLines={1} ellipsizeMode="head" style={styles.narrow} onTextLayout={record('head')}>
        {LONG}
      </Text>
      <Text numberOfLines={1} ellipsizeMode="middle" style={styles.narrow} onTextLayout={record('middle')}>
        {LONG}
      </Text>
      <Text numberOfLines={1} style={styles.narrow} onTextLayout={record('tail')}>
        {LONG}
      </Text>
      <Text nativeID="fitted" numberOfLines={1} adjustsFontSizeToFit style={styles.fitted} onTextLayout={record('fitted')}>
        {LONG}
      </Text>
      <Text
        nativeID="floored"
        numberOfLines={1}
        adjustsFontSizeToFit
        minimumFontScale={0.9}
        style={styles.fitted}
        onTextLayout={record('floored')}>
        {LONG}
      </Text>
    </View>
  );
}

const styles = StyleSheet.create({
  column: {width: 300},
  rtl: {direction: 'rtl'},
  right: {textAlign: 'right'},
  left: {textAlign: 'left'},
  start: {textAlign: 'start'},
  end: {textAlign: 'end'},
  capitalize: {textTransform: 'capitalize'},
  uppercase: {textTransform: 'uppercase'},
  narrow: {width: 120},
  fitted: {width: 120, fontSize: 16},
});

AppRegistry.registerComponent('GodotTextLayoutApp', () => TextLayoutApp);

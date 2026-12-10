import React from 'react';
import {AppRegistry, StyleSheet, Text, View} from 'react-native';

// Bases with combining marks, which the text server places with glyph offsets.
const FIRST = 'ŏ̤';
const SECOND = 'ä̃';

global.__glyphOffsets = {text: FIRST + SECOND, fontSize: 48};

// A line of one span draws through the text server, and a line of several
// spans glyph by glyph, which must look the same.
function GlyphOffsetsApp() {
  return (
    <View style={styles.fill}>
      <Text nativeID="single" style={[styles.text, styles.single]}>
        {FIRST + SECOND}
      </Text>
      <Text nativeID="spans" style={[styles.text, styles.spans]}>
        <Text>{FIRST}</Text>
        <Text>{SECOND}</Text>
      </Text>
    </View>
  );
}

const styles = StyleSheet.create({
  fill: {flex: 1, backgroundColor: '#000000'},
  text: {position: 'absolute', left: 20, color: '#ffffff', fontSize: global.__glyphOffsets.fontSize},
  single: {top: 20},
  spans: {top: 120},
});

AppRegistry.registerComponent('GlyphOffsetsApp', () => GlyphOffsetsApp);

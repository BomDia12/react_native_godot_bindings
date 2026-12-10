import React from 'react';
import {AppRegistry, Pressable, ScrollView, StyleSheet, TextInput, View} from 'react-native';

const state = {phases: {snapping: [], momentum: []}, offsets: {snapping: 0, momentum: 0}, presses: 0, text: ''};
global.__inputOverrides = state;

const SNAP_INTERVAL = 100;
const ROWS = Array.from({length: 20}, (_, index) => index);

function Scroller({name}) {
  const phase = event => () => state.phases[name].push(event);
  return (
    <ScrollView
      nativeID={name}
      style={styles.scroller}
      snapToInterval={SNAP_INTERVAL}
      decelerationRate="fast"
      scrollEventThrottle={0}
      onScroll={event => {
        state.offsets[name] = event.nativeEvent.contentOffset.y;
      }}
      onScrollBeginDrag={phase('beginDrag')}
      onScrollEndDrag={phase('endDrag')}
      onMomentumScrollBegin={phase('momentumBegin')}
      onMomentumScrollEnd={phase('momentumEnd')}>
      {ROWS.map(row => (
        <View key={row} style={styles.row} />
      ))}
    </ScrollView>
  );
}

function InputOverridesApp() {
  return (
    <View style={styles.fill}>
      <View style={styles.scrollers}>
        <Scroller name="snapping" />
        <Scroller name="momentum" />
      </View>
      <View nativeID="filtered" style={styles.filtered}>
        <Pressable
          nativeID="inside_press"
          style={styles.button}
          onPress={() => {
            state.presses += 1;
          }}
        />
        <TextInput
          nativeID="inside_input"
          style={styles.input}
          onChangeText={text => {
            state.text = text;
          }}
        />
      </View>
      <View nativeID="outside" focusable style={styles.button} />
    </View>
  );
}

const styles = StyleSheet.create({
  fill: {flex: 1},
  scrollers: {flexDirection: 'row'},
  scroller: {width: 200, height: SNAP_INTERVAL},
  row: {height: SNAP_INTERVAL / 2, borderBottomWidth: 1, borderColor: '#888888'},
  filtered: {filter: [{brightness: 0.5}], padding: 10, width: 260},
  button: {width: 80, height: 40, backgroundColor: '#3366cc'},
  input: {width: 200, height: 30, marginTop: 10},
});

AppRegistry.registerComponent('InputOverridesApp', () => InputOverridesApp);

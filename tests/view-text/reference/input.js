import React from 'react';
import {Modal, Pressable, ScrollView, StyleSheet, Switch, Text, TextInput, View} from 'react-native';
import Slider from '@react-native-community/slider';

// Each draws its view through a viewport of its own.
const EFFECTS = {
  none: {},
  filter: {filter: 'blur(1px)'},
  blend: {mixBlendMode: 'multiply'},
  isolate: {isolation: 'isolate'},
};

const input = (global.__reference.input = {
  effects: Object.keys(EFFECTS),
  presses: [],
  answers: 0,
  closeRequests: 0,
  focus: [],
});

const follow = name => ({
  nativeID: 'focus-' + name,
  onFocus: () => input.focus.push('focus ' + name),
  onBlur: () => input.focus.push('blur ' + name),
});

const ROWS = {
  ltr: {style: {direction: 'ltr'}},
  rtl: {style: {direction: 'rtl'}},
  ltrPlaced: {style: {direction: 'ltr'}, contentOffset: {x: 140, y: 0}},
  rtlPlaced: {style: {direction: 'rtl'}, contentOffset: {x: 30, y: 0}},
};

function Rows() {
  const [width, setWidth] = React.useState(200);
  input.setRowWidth = setWidth;
  return Object.entries(ROWS).map(([name, {style, ...row}]) => (
    <View key={name} style={style}>
      <ScrollView nativeID={name} horizontal style={styles.list} {...row}>
        <View style={{width, height: 10}} />
      </ScrollView>
    </View>
  ));
}

export default function Input() {
  const [effect, setEffect] = React.useState('none');
  const [asks, setAsks] = React.useState(false);
  input.setEffect = setEffect;
  React.useLayoutEffect(() => {
    input.effect = effect;
  }, [effect]);
  input.setAsks = setAsks;
  return (
    <View style={styles.row}>
      <Pressable nativeID="held" style={styles.small} onPress={() => input.presses.push('held')} />
      <Pressable nativeID="next" style={styles.small} onPress={() => input.presses.push('next')} />
      <Pressable {...follow('pressable')} style={styles.button} />
      <Switch {...follow('switch')} />
      <Slider {...follow('slider')} style={styles.slider} />
      <TextInput {...follow('input')} style={styles.slider} />
      <TextInput {...follow('multiline')} multiline style={styles.slider} />
      <Rows />
      <View style={EFFECTS[effect]}>
        <Pressable nativeID="opener" style={styles.button} />
        <Modal transparent visible={asks} onRequestClose={() => (input.closeRequests += 1)}>
          <View nativeID="dialog" style={styles.dialog}>
            <Pressable nativeID="answer" style={styles.button} onPress={() => (input.answers += 1)}>
              <Text>Yes</Text>
            </Pressable>
          </View>
        </Modal>
      </View>
    </View>
  );
}

const styles = StyleSheet.create({
  row: {flexDirection: 'row', height: 32, gap: 6},
  button: {width: 60, height: 30, backgroundColor: 'steelblue'},
  small: {width: 20, height: 20, backgroundColor: 'steelblue'},
  slider: {width: 60},
  list: {width: 50, height: 10},
  dialog: {flex: 1, alignItems: 'center', justifyContent: 'center'},
});

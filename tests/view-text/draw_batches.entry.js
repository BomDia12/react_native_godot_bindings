import React, {useRef, useState} from 'react';
import {AppRegistry, Image, Modal, ScrollView, StyleSheet, Text, View} from 'react-native';

const ICON = {uri: 'res://assets/draw_batches_icon.png'};

const Panel = () => (
  <View style={styles.panel}>
    <Image source={ICON} style={styles.icon} />
    <Text style={styles.label}>panel</Text>
    <View style={styles.track}>
      <View style={styles.filled} />
    </View>
  </View>
);

const Row = ({index, last}) => (
  <View nativeID={`row-${index}`} style={[styles.row, last && styles.last]}>
    <Text style={styles.label}>row</Text>
  </View>
);

// Shows what the test asks for: panels, a list of rows, rows that draw outside
// their own frame, a list or a modal inside a list, or texts that need a clip
// and texts that don't.
function DrawBatchesApp() {
  const [show, setShow] = useState({});
  const list = useRef(null);
  const inner = useRef(null);
  global.__drawBatches = {
    show: setShow,
    scrollToEnd: () => list.current.scrollToEnd({animated: false}),
    scrollInnerToEnd: () => inner.current.scrollToEnd({animated: false}),
  };
  return (
    <View nativeID="screen" style={styles.fill}>
      {show.panels && Array.from({length: show.panels}, (_, index) => <Panel key={index} />)}
      {show.rows && (
        <ScrollView ref={list} nativeID="list" showsVerticalScrollIndicator={false} style={styles.list}>
          {Array.from({length: show.rows}, (_, index) => (
            <Row key={index} index={index} last={index === show.rows - 1} />
          ))}
        </ScrollView>
      )}
      {show.reaching && (
        <ScrollView showsVerticalScrollIndicator={false} style={styles.list}>
          <View style={styles.tall} />
          <View style={styles.row}>
            <View style={[styles.reaching, {backgroundColor: '#00ff00'}]} />
          </View>
          <View style={[styles.row, styles.moved, {backgroundColor: '#0000ff'}]} />
          <View style={[styles.row, styles.shadow]} />
        </ScrollView>
      )}
      {show.nested && (
        <ScrollView ref={list} nativeID="list" showsVerticalScrollIndicator={false} style={styles.list}>
          <View style={styles.tall} />
          <ScrollView ref={inner} nativeID="inner" showsVerticalScrollIndicator={false} style={styles.tall}>
            {Array.from({length: 6}, (_, index) => (
              <Row key={index} index={index} last={index === 5} />
            ))}
          </ScrollView>
        </ScrollView>
      )}
      {show.modal && (
        <ScrollView style={styles.list}>
          <Modal transparent>
            {show.modal === 'filled' && <View style={styles.inModal} />}
          </Modal>
        </ScrollView>
      )}
      {show.texts && (
        <>
          <Text nativeID="plain" style={[styles.text, {top: 0}]}>
            Quiz jgpq 0123
          </Text>
          <Text nativeID="cut" style={[styles.text, {top: 60, lineHeight: 8}]}>
            Quiz
          </Text>
          <Text nativeID="outlined" style={[styles.text, {top: 120, outlineWidth: 2, outlineColor: '#ff0000'}]}>
            Quiz
          </Text>
          <Text nativeID="overflowing" style={[styles.text, {top: 180, lineHeight: 8, overflow: 'visible'}]}>
            Quiz
          </Text>
        </>
      )}
    </View>
  );
}

const styles = StyleSheet.create({
  fill: {flex: 1, backgroundColor: '#000000'},
  panel: {width: 200, height: 40, backgroundColor: '#222222'},
  icon: {width: 16, height: 16},
  label: {color: '#ffffff', fontSize: 14},
  track: {height: 4, backgroundColor: '#444444'},
  filled: {width: '50%', height: '100%', backgroundColor: '#55aa55'},
  list: {position: 'absolute', left: 0, top: 60, width: 200, height: 60},
  row: {height: 32, backgroundColor: '#333333'},
  last: {backgroundColor: '#ff0000'},
  tall: {height: 64},
  reaching: {position: 'absolute', left: 0, top: -20, width: 40, height: 10},
  inModal: {position: 'absolute', left: 0, top: 200, width: 40, height: 40, backgroundColor: '#00ffff'},
  moved: {width: 40, left: 60, transform: [{translateY: -52}]},
  shadow: {width: 40, left: 120, boxShadow: '0px -100px 0px 0px #ffff00'},
  text: {position: 'absolute', left: 10, color: '#ffffff', fontSize: 20},
});

AppRegistry.registerComponent('DrawBatchesApp', () => DrawBatchesApp);

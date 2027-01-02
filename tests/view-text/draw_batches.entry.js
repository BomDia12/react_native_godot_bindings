import React, {useRef, useState} from 'react';
import {AppRegistry, Image, Modal, ScrollView, StyleSheet, Text, View} from 'react-native';

const ICON = {uri: 'res://assets/draw_batches_icon.png'};

// More glyphs than the shared textures hold.
const GLYPH_SIZES = Array.from({length: 24}, (_, index) => 72 + index);

const Panel = ({fontSize = 14, look}) => (
  <View style={[styles.panel, look]}>
    <Image source={ICON} style={styles.icon} />
    <Image source={ICON} style={[styles.icon, styles.tinted]} />
    <Text style={[styles.label, {fontSize}]}>panel</Text>
    <View style={styles.track}>
      <View style={styles.filled} />
    </View>
  </View>
);

const Row = ({name = 'row', index, last}) => (
  <View nativeID={`${name}-${index}`} style={[styles.row, last && styles.last]}>
    <Text style={styles.label}>row</Text>
  </View>
);

const Glyphs = ({style}) =>
  GLYPH_SIZES.map(fontSize => (
    <Text key={fontSize} nativeID={`glyphs-${fontSize}`} style={[styles.glyphs, style, {fontSize}]}>
      ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz
    </Text>
  ));

// Shows what the test asks for: panels, rounded shapes, a list of rows, rows that draw outside
// their own frame, a list with a section of large texts, a list or a modal
// inside a list, or texts that need a clip and texts that don't.
function DrawBatchesApp() {
  const [show, setShow] = useState({});
  const list = useRef(null);
  const inner = useRef(null);
  global.__drawBatches = {
    show: setShow,
    scrollTo: y => list.current.scrollTo({y, animated: false}),
    scrollToEnd: () => list.current.scrollToEnd({animated: false}),
    scrollInnerToEnd: () => inner.current.scrollToEnd({animated: false}),
  };
  return (
    <View nativeID="screen" style={styles.fill}>
      {show.panels && Array.from({length: show.panels}, (_, index) => <Panel key={index} fontSize={show.fontSize} look={styles[show.look]} />)}
      {show.shapes && (
        <>
          <View nativeID="bordered" style={[styles.shape, styles.bordered]} />
          <View nativeID="translucent" style={[styles.shape, styles.translucent, {left: 60}]} />
          <View nativeID="leaf" style={[styles.shape, styles.leaf, {left: 240, backgroundColor: 'rgba(255, 0, 0, 0.5)'}]} />
          <View nativeID="leafBorder" style={[styles.shape, styles.leaf, {top: 60, borderWidth: 16, borderColor: 'rgba(255, 0, 0, 0.5)'}]} />
          <View nativeID="solid" style={[styles.shape, styles.pill, {left: 120, backgroundColor: '#ffffff'}]} />
          <View
            nativeID="gradient"
            style={[styles.shape, styles.pill, {left: 180, experimental_backgroundImage: 'linear-gradient(90deg, #ffffff, #ffffff)'}]}
          />
        </>
      )}
      {show.faded && (
        <>
          <Text nativeID="glow" style={[styles.shape, styles.glow]}>
            I
          </Text>
          <View nativeID="faded" style={[styles.shape, styles.faded, {left: 120}]}>
            <View style={styles.half} />
          </View>
          <View nativeID="group" style={[styles.shape, styles.faded, {left: 180, isolation: 'isolate'}]}>
            <View style={styles.half} />
          </View>
        </>
      )}
      {show.rows && (
        <ScrollView ref={list} nativeID="list" showsVerticalScrollIndicator={false} style={styles.list}>
          {Array.from({length: show.rows}, (_, index) => (
            <Row key={index} index={index} last={index === show.rows - 1} />
          ))}
        </ScrollView>
      )}
      {show.section && (
        <ScrollView ref={list} nativeID="list" showsVerticalScrollIndicator={false} style={styles.list}>
          <View nativeID="section">
            <View style={styles.tall} />
            <Glyphs />
          </View>
          <View style={styles.tall} />
        </ScrollView>
      )}
      {show.reaching && (
        <ScrollView showsVerticalScrollIndicator={false} style={styles.list}>
          <View style={styles.tall} />
          <View style={styles.row}>
            <View style={[styles.reaching, {backgroundColor: '#00ff00'}]} />
            <View style={styles.movedChild} />
            <View godotStyleBox="res://smoke/tests/draw_batches/skewed.tres" style={styles.skewedChild} />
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
              <Row key={index} name="inner" index={index} last={index === 5} />
            ))}
          </ScrollView>
        </ScrollView>
      )}
      {show.glyphs && <Glyphs style={styles.stacked} />}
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
          <Text nativeID="right" style={[styles.text, styles.right, {top: 30}]}>
            Avery Wolf
          </Text>
          <Text nativeID="uneven" style={[styles.text, {top: 90, fontSize: 15}]}>
            Quiz jgpq
          </Text>
          <Image nativeID="image" source={ICON} style={styles.scaledIcon} />
          <Text nativeID="cut" style={[styles.text, {top: 60, lineHeight: 8}]}>
            Quiz
          </Text>
          <Text nativeID="outlined" style={[styles.text, {top: 120, outlineWidth: 2, outlineColor: '#ff0000'}]}>
            Quiz
          </Text>
          <Text
            nativeID="outlinedCut"
            style={[styles.text, {top: 150, lineHeight: 8, outlineWidth: 2, outlineColor: '#ff0000'}]}>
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
  rounded: {borderRadius: 8},
  outlined: {borderRadius: 8, borderWidth: 2, borderColor: '#aaaaaa', outlineWidth: 1, outlineColor: '#ffff00'},
  squareBorder: {borderWidth: 1, borderColor: '#aaaaaa'},
  shape: {position: 'absolute', left: 0, top: 10, width: 40, height: 40},
  bordered: {borderRadius: 12, borderWidth: 3, borderColor: '#ff0000', backgroundColor: '#00ff00'},
  translucent: {borderRadius: 12, borderWidth: 3, borderColor: 'rgba(255, 0, 0, 0.5)'},
  glow: {width: 60, height: 60, textAlign: 'center', fontSize: 40, color: '#000000', textShadowColor: '#ffffff', textShadowOffset: {width: 0, height: 0}, textShadowRadius: 10},
  faded: {opacity: 0.5, backgroundColor: '#ff0000'},
  half: {width: 20, height: 40, backgroundColor: '#0000ff'},
  leaf: {borderTopLeftRadius: 32, borderBottomRightRadius: 32},
  pill: {borderRadius: 20},
  tinted: {position: 'absolute', right: 0, tintColor: '#ffcc00'},
  icon: {width: 16, height: 16},
  label: {color: '#ffffff', fontSize: 14},
  track: {height: 4, backgroundColor: '#444444'},
  filled: {width: '50%', height: '100%', backgroundColor: '#55aa55'},
  list: {position: 'absolute', left: 0, top: 60, width: 200, height: 60},
  row: {height: 32, backgroundColor: '#333333'},
  last: {backgroundColor: '#ff0000'},
  tall: {height: 64},
  right: {width: 152, textAlign: 'right'},
  scaledIcon: {position: 'absolute', left: 0, top: 240, width: 40, height: 40},
  glyphs: {color: '#ffffff'},
  stacked: {position: 'absolute', left: 0, top: 0},
  reaching: {position: 'absolute', left: 0, top: -20, width: 40, height: 10},
  inModal: {position: 'absolute', left: 0, top: 200, width: 40, height: 40, backgroundColor: '#00ffff'},
  movedChild: {position: 'absolute', left: 170, top: 0, width: 20, height: 32, backgroundColor: '#ff00ff', transform: [{translateY: -20}]},
  skewedChild: {position: 'absolute', left: 80, top: 0, width: 40, height: 32},
  moved: {width: 40, left: 60, transform: [{translateY: -52}]},
  shadow: {width: 40, left: 120, boxShadow: '0px -100px 0px 0px #ffff00'},
  text: {position: 'absolute', left: 10, color: '#ffffff', fontSize: 20},
});

AppRegistry.registerComponent('DrawBatchesApp', () => DrawBatchesApp);

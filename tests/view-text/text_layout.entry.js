import React, {useState} from 'react';
import {AppRegistry, Pressable, StyleSheet, Text, View} from 'react-native';

global.__godotTextLayout = {};
global.__godotTextPresses = [];

const LONG = 'a sentence that is far too long for its box';

const record = name => event => {
  global.__godotTextLayout[name] = event.nativeEvent.lines;
};

function Chip({id, width = 20, onPress}) {
  return <Pressable nativeID={id} onPress={onPress} style={[styles.chip, {width}]} />;
}

function InlineViews() {
  const [wide, setWide] = useState(false);
  const [linkPresses, setLinkPresses] = useState(0);
  global.__godotTextLayout.linkPresses = linkPresses;
  return (
    <View style={styles.column}>
      <Text nativeID="inline" style={styles.hugging} onTextLayout={record('inline')}>
        before <Chip id="chip" width={wide ? 60 : 20} onPress={() => setWide(!wide)} />{' '}
        <Text onPress={() => setLinkPresses(linkPresses + 1)}>
          link <Chip id="nested" />
        </Text>
      </Text>
      <Text nativeID="nul" style={styles.hugging}>
        {'before\0after'}
      </Text>
      <Text style={styles.narrow} onTextLayout={record('wrappedView')}>
        seven words before it <Chip id="wrappedView" width={110} />
      </Text>
      <Text style={styles.right}>
        <Chip id="aligned" />
      </Text>
      <Text style={[styles.narrow, styles.justify]}>
        a bb <Chip id="justified" width={60} /> and some more words on the lines below
      </Text>
      <Text style={styles.hebrew}>
        <Chip id="rtlFirst" /> שלום <Chip id="rtlLast" />
      </Text>
      <Text numberOfLines={1} style={styles.narrow} onTextLayout={record('tailViews')}>
        <Chip id="tailKept" /> {LONG} <Chip id="tailHidden" />
      </Text>
      <Text numberOfLines={2} style={styles.narrow} onTextLayout={record('twoLines')}>
        {LONG}
        <Chip id="twoLinesHidden" />
      </Text>
      <Text numberOfLines={1} ellipsizeMode="head" style={styles.narrow} onTextLayout={record('headViews')}>
        <Chip id="headHidden" /> {LONG} <Chip id="headKept" />
      </Text>
      <Text numberOfLines={1} ellipsizeMode="middle" style={styles.narrow} onTextLayout={record('middleViews')}>
        <Chip id="middleFirst" /> {LONG} <Chip id="middleHidden" /> {LONG} <Chip id="middleLast" />
      </Text>
      <Text numberOfLines={1} ellipsizeMode="clip" style={styles.narrow} onTextLayout={record('clipViews')}>
        <Chip id="clipKept" /> {LONG}
      </Text>
      <Text nativeID="copied" selectable>
        copied <Chip id="uncopied" /> text
      </Text>
    </View>
  );
}

function TextLayoutApp() {
  return (
    <View style={styles.row}>
      <AlignedText />
      <InlineViews />
    </View>
  );
}

function AlignedText() {
  const [lead, setLead] = useState('first ');
  global.__godotSetTextLead = setLead;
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
      <Text style={styles.narrow} onTextLayout={record('wrapped')}>
        {LONG}
      </Text>
      <Text nativeID="padded" style={styles.padded} onTextLayout={record('padded')}>
        {LONG}
      </Text>
      <Text onTextLayout={record('broken')}>{'one\ntwo\n'}</Text>
      <Text style={styles.centered} onTextLayout={record('centered')}>
        aligned
      </Text>
      <Text style={styles.short} onTextLayout={record('mixedHeights')}>
        short <Text style={styles.tall}>tall</Text>
      </Text>
      <Text nativeID="spans" style={styles.spans} onPress={() => global.__godotTextPresses.push('outer')} onTextLayout={record('spans')}>
        {lead}
        <Text onPress={() => global.__godotTextPresses.push('inner')}>second</Text>
      </Text>
    </View>
  );
}

const styles = StyleSheet.create({
  row: {flexDirection: 'row', gap: 20},
  column: {width: 300},
  chip: {height: 30, backgroundColor: '#d1495b'},
  hugging: {alignSelf: 'flex-start'},
  justify: {textAlign: 'justify'},
  hebrew: {writingDirection: 'rtl'},
  rtl: {direction: 'rtl'},
  right: {textAlign: 'right'},
  left: {textAlign: 'left'},
  start: {textAlign: 'start'},
  end: {textAlign: 'end'},
  capitalize: {textTransform: 'capitalize'},
  uppercase: {textTransform: 'uppercase'},
  narrow: {width: 120},
  fitted: {width: 120, fontSize: 16},
  padded: {width: 120, padding: 20},
  centered: {alignSelf: 'flex-start', minWidth: 200, textAlign: 'center'},
  short: {lineHeight: 30},
  tall: {lineHeight: 44},
  spans: {alignSelf: 'flex-start'},
});

AppRegistry.registerComponent('GodotTextLayoutApp', () => TextLayoutApp);

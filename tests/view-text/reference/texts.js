import React from 'react';
import {StyleSheet, Text, TextInput, View} from 'react-native';

const DOG = 'The quick brown fox jumps over the lazy dog';
const MENU = 'Menu\n  Start the game\n\n  Options';
const SPACED = 'a line with trailing spaces   \n\n\n  and one that starts with spaces and wraps';

// Each is drawn beside a Label with the same font, size, width and line limit.
// A case with spans splits its text over nested Texts of the same style.
const CASES = {
  short: {text: 'Continue'},
  inner: {text: 'Level    3'},
  leading: {text: '   Score'},
  paragraphs: {text: 'First\n\nSecond'},
  menu: {text: MENU},
  menuSpans: {text: MENU, spans: true},
  blankStart: {text: '\n\nSecond'},
  trailing: {text: 'Done\n'},
  blankEnd: {text: 'Done\n\n'},
  newline: {text: '\n'},
  spaces: {text: '   '},
  words: {text: DOG, width: 120},
  wordsSpans: {text: DOG, width: 120, spans: true},
  spaced: {text: SPACED, width: 130},
  spacedSpans: {text: SPACED, width: 130, spans: true},
  centered: {text: MENU + '\n' + DOG, width: 130, align: 'center'},
  right: {text: MENU + '\n' + DOG, width: 130, align: 'right'},
  justified: {text: DOG + '\n\n' + DOG, width: 130, align: 'justify'},
  windows: {text: (MENU + '\n\n' + DOG).replaceAll('\n', '\r\n'), width: 130, align: 'right'},
  separated: {text: 'First\u2028Second', align: 'right'},
  limited: {text: 'First\n\nThird\nFourth', width: 120, lines: 3},
  limitedWords: {text: '  ' + DOG, width: 120, lines: 2},
  large: {text: MENU, size: 24},
  long: {text: 'Supercalifragilistic', width: 60},
  hebrew: {text: 'שלום עולם\n\n  שלום', width: 130, align: 'left'},
};

const texts = (global.__reference.texts = {cases: CASES, lines: {}, input: MENU});

function spans(text) {
  return text.match(/[^]{1,5}/gu).map((part, index) => <Text key={index}>{part}</Text>);
}

export default function Texts() {
  return (
    <View style={styles.column}>
      {Object.entries(CASES).map(([name, {text, width, align, lines, size = 16, spans: split}]) => (
        <Text
          key={name}
          nativeID={'text-' + name}
          numberOfLines={lines}
          onTextLayout={event => (texts.lines[name] = event.nativeEvent.lines.map(line => line.text))}
          style={[styles.text, {width, textAlign: align, fontSize: size}]}>
          {split ? spans(text) : text}
        </Text>
      ))}
      <TextInput nativeID="text-input" multiline defaultValue={MENU} style={styles.input} />
    </View>
  );
}

const styles = StyleSheet.create({
  column: {width: 1100, height: 430, flexWrap: 'wrap', alignItems: 'flex-start', alignContent: 'flex-start', columnGap: 20, rowGap: 6},
  input: {width: 200, fontSize: 16},
  text: {color: '#ffffff'},
});

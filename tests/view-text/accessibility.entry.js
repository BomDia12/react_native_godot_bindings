import React, {useState} from 'react';
import {
  AccessibilityInfo,
  ActivityIndicator,
  AppRegistry,
  Image,
  Modal,
  Pressable,
  ScrollView,
  StyleSheet,
  Switch,
  Text,
  TextInput,
  View,
} from 'react-native';

const ROLES = [
  'button', 'togglebutton', 'link', 'checkbox', 'radio', 'switch', 'adjustable', 'slider', 'spinbutton',
  'progressbar', 'scrollbar', 'image', 'img', 'text', 'summary', 'search', 'list', 'listitem', 'grid', 'table',
  'row', 'cell', 'gridcell', 'rowheader', 'columnheader', 'menu', 'menubar', 'menuitem', 'tab', 'tablist',
  'tabbar', 'tabpanel', 'dialog', 'alertdialog', 'toolbar', 'group', 'region', 'tooltip', 'tree', 'treeitem',
  'combobox', 'option', 'none',
];

function Section({name, children}) {
  return (
    <View collapsable={false} accessibilityRole="group" accessibilityLabel={name} style={styles.section}>
      {children}
    </View>
  );
}

// The buttons a screen reader presses change the page, and the page shows what
// reached JavaScript, so the check only needs to read the tree.
function AccessibilityApp() {
  const [events, setEvents] = useState([]);
  const [updated, setUpdated] = useState(false);
  const [ungrouped, setUngrouped] = useState(false);
  const [modal, setModal] = useState(false);
  const record = event => setEvents(seen => [...seen, event]);
  const recordAction = event => record(event.nativeEvent.actionName);
  return (
    <View style={styles.page}>
      <Section name="Roles">
        {ROLES.map(role => (
          <View collapsable={false} key={role} accessibilityRole={role} accessibilityLabel={role} style={styles.box} />
        ))}
      </Section>
      <Section name="States">
        <View
          collapsable={false}
          role="slider"
          accessibilityLabel="Volume"
          accessibilityHint="Adjusts the music"
          accessibilityLiveRegion="polite"
          accessibilityState={{disabled: true, selected: true, busy: true, expanded: false, checked: 'mixed'}}
          accessibilityValue={{min: 0, max: 10, now: 4, text: 'four'}}
          style={styles.box}
        />
        <View collapsable={false} accessibilityRole="checkbox" accessibilityLabel="Checked" accessibilityState={{checked: true}} style={styles.box} />
        <View collapsable={false} accessibilityLabel="Hidden" accessibilityElementsHidden style={styles.box}>
          <Text>Hidden text</Text>
        </View>
        <View collapsable={false} accessibilityLabel="Modal view" accessibilityViewIsModal style={styles.box} />
      </Section>
      <Section name="Groups">
        <View collapsable={false} accessible={!ungrouped} accessibilityLabel={ungrouped ? 'Ungrouped' : undefined} style={styles.clipped}>
          <Text>Health</Text>
          <View collapsable={false}>
            <Text>{updated ? '75%' : '80%'}</Text>
            {!updated && <Text>ready</Text>}
          </View>
        </View>
        <View collapsable={false} accessible accessibilityLabel="Controls">
          <ActivityIndicator />
          <Image source={PIXEL} style={styles.box} accessibilityLabel="Image inside" />
          <Switch />
          <TextInput defaultValue="input inside" style={styles.box} />
          <ScrollView style={styles.list}>
            <Text>scrolled inside</Text>
          </ScrollView>
          <View collapsable={false} style={styles.filtered}>
            <Text>filtered inside</Text>
          </View>
        </View>
      </Section>
      <Section name="Actions">
        <Pressable accessibilityRole="button" accessibilityLabel="Update" onPress={() => setUpdated(true)} style={styles.box} />
        <Pressable accessibilityRole="button" accessibilityLabel="Ungroup" onPress={() => setUngrouped(true)} style={styles.box} />
        <Pressable accessibilityRole="button" accessibilityLabel="Open" onPress={() => setModal(true)} style={styles.box} />
        <Pressable
          accessibilityRole="button"
          accessibilityLabel="Announce"
          onPress={() => AccessibilityInfo.announceForAccessibility('Saved')}
          style={styles.box}
        />
        <Pressable
          accessibilityRole="button"
          accessibilityLabel="Amount"
          accessibilityActions={[{name: 'increment'}, {name: 'longpress', label: 'Inspect'}, {name: 'share'}]}
          onPress={() => record('press')}
          onAccessibilityAction={recordAction}
          style={styles.box}
        />
        <View
          collapsable={false}
          accessible
          accessibilityLabel="Activating"
          accessibilityActions={[{name: 'activate'}]}
          onAccessibilityAction={recordAction}
          style={styles.box}
        />
        <Text>{'Events: ' + events.join(' ')}</Text>
      </Section>
      <Section name="Components">
        <Image source={PIXEL} accessibilityLabel="Potion" style={styles.box} />
        <Switch accessibilityLabel="Music" value />
        <Switch accessible accessibilityLabel="Sounds" />
        <TextInput accessibilityLabel="Name" defaultValue="Ada" style={styles.box} />
        <ScrollView accessibilityLabel="Rows" style={styles.list}>
          <Text>row</Text>
        </ScrollView>
        <Text accessibilityRole="link">Read more</Text>
        <Text accessibilityRole="header">Chapter</Text>
        <Text nativeID="paragraph" selectable style={styles.paragraph}>
          {'first line\nsecond line'}
        </Text>
        <Text nativeID="mixed" selectable style={styles.paragraph}>
          abc אבג def
        </Text>
      </Section>
      <Modal visible={modal} transparent>
        <Text>Dialog text</Text>
      </Modal>
    </View>
  );
}

const PIXEL = {
  uri: 'data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAYAAAAfFcSJAAAADUlEQVR42mNk+M9QDwADhgGAWjR9awAAAABJRU5ErkJggg==',
};

const styles = StyleSheet.create({
  page: {flex: 1, flexDirection: 'row', flexWrap: 'wrap'},
  section: {width: 300},
  box: {width: 40, height: 10},
  list: {width: 100, height: 30, flexGrow: 0},
  clipped: {overflow: 'hidden', borderRadius: 8},
  filtered: {filter: [{brightness: 0.5}]},
  paragraph: {width: 300, fontSize: 16},
});

AppRegistry.registerComponent('GodotAccessibilityApp', () => AccessibilityApp);

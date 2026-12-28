import React, {useState} from 'react';
import {AppRegistry, Modal, Pressable, ScrollView, StyleSheet, Text, View} from 'react-native';

const fixture = (global.__layeredRoots = {events: [], hovers: [], scrollY: 0, setDialog: () => {}});
const record = name => () => fixture.events.push(name);

// Fills the window and draws nothing.
function LayeredEmptyApp() {
  return <View style={styles.fill} />;
}

function LayeredHudApp() {
  const [dialog, setDialog] = useState(false);
  fixture.setDialog = setDialog;
  return (
    <View style={styles.fill}>
      <View nativeID="hud_overlay" pointerEvents="box-none" style={styles.fill}>
        <Pressable nativeID="hud_button" onPress={record('hud')} style={styles.hudButton} />
        <View style={styles.filtered}>
          <Pressable nativeID="hud_filtered" onPress={record('filtered')} style={styles.fill} />
        </View>
      </View>
      <Modal transparent visible={dialog} onRequestClose={() => setDialog(false)}>
        <View />
      </Modal>
    </View>
  );
}

function LayeredMenuApp() {
  return (
    <View style={styles.fill}>
      <Pressable
        nativeID="menu_button"
        focusable
        onPress={record('menu')}
        onHoverIn={() => fixture.hovers.push('in')}
        onHoverOut={() => fixture.hovers.push('out')}
        style={styles.menuButton}
      />
      <ScrollView
        nativeID="menu_list"
        scrollEventThrottle={1}
        onScroll={event => {
          fixture.scrollY = event.nativeEvent.contentOffset.y;
        }}
        style={styles.list}>
        <Text style={styles.long}>List</Text>
      </ScrollView>
      <View nativeID="menu_item" godotDragData={{type: 'item', id: 3}} style={styles.item} />
    </View>
  );
}

AppRegistry.registerComponent('LayeredEmptyApp', () => LayeredEmptyApp);
AppRegistry.registerComponent('LayeredHudApp', () => LayeredHudApp);
AppRegistry.registerComponent('LayeredMenuApp', () => LayeredMenuApp);

const styles = StyleSheet.create({
  fill: {flex: 1},
  hudButton: {position: 'absolute', left: 60, top: 20, width: 60, height: 60, backgroundColor: '#aa3333'},
  filtered: {position: 'absolute', left: 300, top: 20, width: 60, height: 60, filter: [{brightness: 0.5}]},
  menuButton: {position: 'absolute', left: 20, top: 20, width: 100, height: 60, backgroundColor: '#3333aa'},
  list: {position: 'absolute', left: 20, top: 100, width: 100, height: 100, backgroundColor: '#333333'},
  long: {height: 400},
  item: {position: 'absolute', left: 20, top: 220, width: 100, height: 40, backgroundColor: '#33aa33'},
});

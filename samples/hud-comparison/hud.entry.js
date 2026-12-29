import React, {memo, useCallback} from 'react';
import {AppRegistry, Image, Pressable, ScrollView, StyleSheet, Text, View} from 'react-native';
import GodotRichText from 'godot-react-native/GodotRichText';
import GodotViewportView from 'godot-react-native/GodotViewportView';
import {call, useGodotScene} from 'godot-react-native/scene';

const ROW_HEIGHT = 32;
const SLOT_SIZE = 88;
const SLOT_STEP = 100;
const SLOTS_TOP = 360;
const OBJECTIVE = '[b]Defeat the three sentries[/b]';

function Bar({fraction, rounded, style, testIDs}) {
  return (
    <View testID={testIDs?.[0]} style={[styles.track, rounded && styles.roundedBar, style]}>
      <View testID={testIDs?.[1]} style={[styles.fill, rounded && styles.roundedBar, {width: `${fraction * 100}%`}]} />
    </View>
  );
}

function ComparisonEnemy({rootTag, rounded}) {
  const scene = useGodotScene(rootTag);
  if (scene == null) {
    return null;
  }
  const {name, health, maxHealth} = scene.value;
  return (
    <View style={[styles.enemy, rounded && styles.bordered, rounded && styles.borderedEnemy]}>
      <Text style={styles.text}>{name}</Text>
      <Bar fraction={health / maxHealth} rounded={rounded} testIDs={['health-track', 'health-fill']} />
      <Text testID="enemy-label" style={styles.text}>{`${health}/${maxHealth}`}</Text>
    </View>
  );
}

const sameRow = (previous, next) =>
  previous.item.id === next.item.id && previous.item.quantity === next.item.quantity && previous.onUse === next.onUse;

const InventoryRow = memo(function InventoryRow({item, onUse}) {
  return (
    <Pressable testID={`row-${item.id}`} onPress={() => onUse(item.id)} style={styles.row}>
      <Image testID={`icon-${item.id}`} source={{uri: 'res://assets/icon.png'}} style={styles.icon} />
      <Text style={[styles.text, styles.title]}>{item.title}</Text>
      <Text testID={`quantity-${item.id}`} style={styles.text}>{`x${item.quantity}`}</Text>
    </Pressable>
  );
}, sameRow);

function ComparisonInventory({rootTag}) {
  const scene = useGodotScene(rootTag);
  const handle = scene?.handle;
  const use = useCallback(id => call(rootTag, handle, 'use', [id]), [rootTag, handle]);
  if (scene == null) {
    return null;
  }
  return (
    <ScrollView testID="inventory-list">
      {scene.value.items.map(item => <InventoryRow key={item.id} item={item} onUse={use} />)}
    </ScrollView>
  );
}

function ComparisonHud({rootTag, rounded}) {
  const scene = useGodotScene(rootTag);
  if (scene == null) {
    return null;
  }
  const {party, slots} = scene.value;
  const move = (from, to) => call(rootTag, scene.handle, 'move', [from, to]);
  return (
    <View style={[styles.hud, rounded && styles.rounded]}>
      <Text testID="party-label" style={[styles.text, styles.party]}>{`${party.health}/${party.maximum}`}</Text>
      <Bar fraction={party.health / party.maximum} rounded={rounded} style={styles.partyBar} />
      <GodotViewportView viewport="minimap" style={styles.minimap} />
      {slots.map((item, index) => (
        <View
          key={index}
          godotDragData={item ? {type: 'item', from: index} : undefined}
          godotDropTypes={['item']}
          onGodotDrop={event => move(event.nativeEvent.data.from, index)}
          style={[styles.slot, rounded && styles.bordered, {left: 16 + SLOT_STEP * index}]}>
          <Text testID={`slot-${index}`} style={styles.text}>
            {item}
          </Text>
        </View>
      ))}
      <GodotRichText bbcode={OBJECTIVE} style={styles.objective} />
    </View>
  );
}

const styles = StyleSheet.create({
  text: {color: '#f0f0f0'},
  enemy: {flex: 1, padding: 6, backgroundColor: '#2a2a2a', justifyContent: 'space-between'},
  track: {height: 8, backgroundColor: '#444444'},
  fill: {height: '100%', backgroundColor: '#5aa05a'},
  rounded: {borderRadius: 8},
  bordered: {borderRadius: 8, borderWidth: 2, borderColor: '#5a5a5a'},
  borderedEnemy: {padding: 4},
  roundedBar: {borderRadius: 4},
  row: {height: ROW_HEIGHT, flexDirection: 'row', alignItems: 'center', paddingHorizontal: 4},
  icon: {width: 24, height: 24, marginRight: 8},
  title: {flex: 1},
  hud: {flex: 1, backgroundColor: '#2a2a2a'},
  party: {position: 'absolute', left: 16, top: 16},
  partyBar: {position: 'absolute', left: 16, top: 44, width: 272, height: 12},
  minimap: {position: 'absolute', left: 16, top: 72, width: 272, height: 153},
  slot: {
    position: 'absolute',
    top: SLOTS_TOP,
    width: SLOT_SIZE,
    height: SLOT_SIZE,
    backgroundColor: '#3a3a3a',
    alignItems: 'center',
    justifyContent: 'center',
  },
  objective: {position: 'absolute', left: 16, top: SLOTS_TOP + SLOT_SIZE + 24, width: 272},
});

AppRegistry.registerComponent('ComparisonEnemy', () => ComparisonEnemy);
AppRegistry.registerComponent('ComparisonInventory', () => ComparisonInventory);
AppRegistry.registerComponent('ComparisonHud', () => ComparisonHud);

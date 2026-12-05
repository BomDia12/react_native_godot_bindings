import React, {memo, useCallback} from 'react';
import {AppRegistry, FlatList, Image, Pressable, StyleSheet, Text, View} from 'react-native';
import GodotRichText from 'react-native-godot/GodotRichText';
import GodotViewportView from 'react-native-godot/GodotViewportView';
import {call, useGodotScene} from 'react-native-godot/scene';
import 'react-native-godot/setup';

const ROW_HEIGHT = 32;
const SLOT_SIZE = 88;
const SLOT_STEP = 100;
const SLOTS_TOP = 360;
const OBJECTIVE = '[b]Defeat the three sentries[/b]';

function Bar({fraction, style, testIDs}) {
  return (
    <View testID={testIDs?.[0]} style={[styles.track, style]}>
      <View testID={testIDs?.[1]} style={[styles.fill, {width: `${fraction * 100}%`}]} />
    </View>
  );
}

function ComparisonEnemy({rootTag}) {
  const scene = useGodotScene(rootTag);
  if (scene == null) {
    return null;
  }
  const {name, health, maxHealth} = scene.value;
  return (
    <View style={styles.enemy}>
      <Text style={styles.text}>{name}</Text>
      <Bar fraction={health / maxHealth} testIDs={['health-track', 'health-fill']} />
      <Text testID="enemy-label" style={styles.text}>{`${health}/${maxHealth}`}</Text>
    </View>
  );
}

const InventoryRow = memo(
  function InventoryRow({item, onUse}) {
    return (
      <Pressable testID={`row-${item.id}`} onPress={() => onUse(item.id)} style={styles.row}>
        <Image testID={`icon-${item.id}`} source={{uri: 'res://assets/icon.png'}} style={styles.icon} />
        <Text style={[styles.text, styles.title]}>{item.title}</Text>
        <Text testID={`quantity-${item.id}`} style={styles.text}>{`x${item.quantity}`}</Text>
      </Pressable>
    );
  },
  (previous, next) => previous.item.id === next.item.id && previous.item.quantity === next.item.quantity && previous.onUse === next.onUse,
);

const keyExtractor = item => item.id;
const getItemLayout = (_data, index) => ({length: ROW_HEIGHT, offset: ROW_HEIGHT * index, index});

function ComparisonInventory({rootTag}) {
  const scene = useGodotScene(rootTag);
  const handle = scene?.handle;
  const use = useCallback(id => call(rootTag, handle, 'use', [id]), [rootTag, handle]);
  const renderItem = useCallback(({item}) => <InventoryRow item={item} onUse={use} />, [use]);
  if (scene == null) {
    return null;
  }
  return (
    <FlatList
      testID="inventory-list"
      data={scene.value.items}
      keyExtractor={keyExtractor}
      getItemLayout={getItemLayout}
      renderItem={renderItem}
    />
  );
}

function ComparisonHud({rootTag}) {
  const scene = useGodotScene(rootTag);
  if (scene == null) {
    return null;
  }
  const {party, slots} = scene.value;
  const move = (from, to) => call(rootTag, scene.handle, 'move', [from, to]);
  return (
    <View style={styles.hud}>
      <Text testID="party-label" style={[styles.text, styles.party]}>{`${party.health}/${party.maximum}`}</Text>
      <Bar fraction={party.health / party.maximum} style={styles.partyBar} />
      <GodotViewportView viewport="minimap" style={styles.minimap} />
      {slots.map((item, index) => (
        <View
          key={index}
          godotDragData={item ? {type: 'item', from: index} : undefined}
          godotDropTypes={['item']}
          onGodotDrop={event => move(event.nativeEvent.data.from, index)}
          style={[styles.slot, {left: 16 + SLOT_STEP * index}]}>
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

import React from 'react';
import {FlatList, Image, Pressable, StyleSheet, Text, View} from 'react-native';
import {GodotAppRegistry} from 'react-native-godot/app-registry';
import {call, useGodotScene} from 'react-native-godot/scene';
import 'react-native-godot/setup';
import './hud.entry';

const icon = require('./assets/item.png');

function EnemyStatus({rootTag}) {
  const binding = useGodotScene(rootTag);
  if (!binding) {
    return null;
  }
  const enemy = binding.value;
  return (
    <View style={styles.enemy}>
      <View style={styles.healthTrack}>
        <View style={[styles.health, {width: `${(enemy.health / enemy.maxHealth) * 100}%`}]} />
      </View>
      <Text style={styles.text}>
        {enemy.name} {enemy.health}/{enemy.maxHealth}
        {enemy.lastDamage ? ` -${enemy.lastDamage}` : ''}
      </Text>
    </View>
  );
}

function GameInventory({rootTag}) {
  const binding = useGodotScene(rootTag);
  if (!binding) {
    return null;
  }
  const inventory = binding.value;
  const use = id => call(binding.rootTag, binding.handle, 'use', [id]);
  return (
    <View style={styles.inventory}>
      <Text style={styles.title}>{inventory.title}</Text>
      <FlatList
        data={inventory.items}
        keyExtractor={item => item.id}
        renderItem={({item}) => (
          <Pressable onPress={() => use(item.id)} style={styles.item}>
            <Image source={icon} style={styles.icon} />
            <Text style={styles.text}>
              {item.title} ×{item.quantity}
              {item.equipped ? ' (equipped)' : ''}
            </Text>
          </Pressable>
        )}
      />
    </View>
  );
}

const styles = StyleSheet.create({
  enemy: {height: 36},
  healthTrack: {height: 16, backgroundColor: '#333333'},
  health: {height: 16, backgroundColor: '#cc3333'},
  inventory: {flex: 1, padding: 12, backgroundColor: '#18202b'},
  title: {fontSize: 22, color: '#eeeeee'},
  item: {height: 32, flexDirection: 'row', alignItems: 'center', gap: 8},
  icon: {width: 24, height: 24},
  text: {color: '#eeeeee'},
});

GodotAppRegistry.registerComponent('EnemyStatus', () => EnemyStatus);
GodotAppRegistry.registerComponent('GameInventory', () => GameInventory);

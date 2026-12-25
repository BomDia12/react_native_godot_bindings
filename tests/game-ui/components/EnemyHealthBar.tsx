import {processColor, StyleSheet, Text, View} from 'react-native';
import type {EnemyHealthBarProps} from '../godot/contracts';

declare const global: {__godotContracts?: Record<string, unknown>};

export default function EnemyHealthBar({displayName, health, maxHealth, marked, tint}: EnemyHealthBarProps) {
  global.__godotContracts = {...global.__godotContracts, EnemyHealthBar: {displayName, health, maxHealth, marked, tint, fillColor: processColor(tint)}};
  return (
    <View style={styles.bar}>
      <Text>{`${marked ? '* ' : ''}${displayName} ${health}/${maxHealth}`}</Text>
      <View style={[styles.fill, {width: `${(100 * health) / Math.max(maxHealth, 1)}%`, backgroundColor: tint}]} />
    </View>
  );
}

const styles = StyleSheet.create({
  bar: {
    flex: 1,
    padding: 4,
  },
  fill: {
    height: 6,
  },
});

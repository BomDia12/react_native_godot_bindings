import { memo, useCallback, useState, useSyncExternalStore } from 'react';
import { Callable, type GArray, type GDictionary, type Node } from 'godot';
import { Button, Image, ScrollView, StyleSheet, Text, View } from 'godot-react-ui';

const ENEMY_PANEL = { x: 16, y: 16, width: 280, height: 64, step: 296 };
const INVENTORY = { x: 16, y: 112, width: 600, height: 256 };
const HUD = { x: 960, y: 16, width: 304, height: 688 };
const ROW_HEIGHT = 32;
const SLOT_SIZE = 88;
const SLOT_STEP = 100;
const SLOTS_TOP = 360;
const SLOT_FORMAT = 'text/plain';

interface EnemyState { name: string; health: number; maxHealth: number }
interface ItemState { id: string; title: string; quantity: number }
interface HudState { party: { health: number; maximum: number }; slots: string[] }

const readEnemy = (state: GDictionary): EnemyState => ({
  name: state.get('name'), health: state.get('health'), maxHealth: state.get('maxHealth'),
});

const readItems = (state: GDictionary): ItemState[] => {
  const items: GArray = state.get('items');
  return Array.from({ length: items.size() }, (_, index) => {
    const item: GDictionary = items.get(index);
    return { id: item.get('id'), title: item.get('title'), quantity: item.get('quantity') };
  });
};

const readHud = (state: GDictionary): HudState => {
  const party: GDictionary = state.get('party');
  const slots: GArray = state.get('slots');
  return {
    party: { health: party.get('health'), maximum: party.get('maximum') },
    slots: Array.from({ length: slots.size() }, (_, index) => slots.get(index)),
  };
};

/** What `source` reports through `signal`, starting from what `method` returns. */
function useGodotState<T>(source: Node, method: string, signal: string, read: (state: GDictionary) => T): T {
  const [store] = useState(() => {
    let value = read(source.call(method));
    return {
      get: () => value,
      subscribe(listener: () => void) {
        const callable = Callable.create((state: GDictionary) => {
          value = read(state);
          listener();
        });
        source.connect(signal, callable);
        return () => source.disconnect(signal, callable);
      },
    };
  });
  return useSyncExternalStore(store.subscribe, store.get);
}

function Bar({ fraction, style, testIDs }: { fraction: number; style?: object; testIDs?: [string, string] }) {
  return (
    <View testID={testIDs?.[0]} style={[styles.track, style]}>
      <View testID={testIDs?.[1]} style={[styles.fill, { width: `${fraction * 100}%` }]} />
    </View>
  );
}

function EnemyPanel({ enemy, index }: { enemy: Node; index: number }) {
  const { name, health, maxHealth } = useGodotState(enemy, 'snapshot', 'changed', readEnemy);
  return (
    <View style={[styles.enemy, { left: ENEMY_PANEL.x + ENEMY_PANEL.step * index }]}>
      <Text>{name}</Text>
      <Bar fraction={health / maxHealth} testIDs={[`health-track-${index}`, `health-fill-${index}`]} />
      <Text testID={`enemy-label-${index}`}>{`${health}/${maxHealth}`}</Text>
    </View>
  );
}

interface RowProps { item: ItemState; onUse: (id: string) => void }

const sameRow = (previous: RowProps, next: RowProps) =>
  previous.item.id === next.item.id && previous.item.quantity === next.item.quantity && previous.onUse === next.onUse;

const Row = memo(function Row({ item, onUse }: RowProps) {
  return (
    <Button style={styles.row} onClick={() => onUse(item.id)}>
      <Image testID={`icon-${item.id}`} source="icon" style={styles.icon} />
      <Text style={styles.title}>{item.title}</Text>
      <Text testID={`quantity-${item.id}`}>{`x${item.quantity}`}</Text>
    </Button>
  );
}, sameRow);

function Inventory({ world }: { world: Node }) {
  const inventory: Node = world.get('inventory');
  const items = useGodotState(inventory, 'snapshot', 'changed', readItems);
  const use = useCallback((id: string) => world.call('use_item', id), [world]);
  return (
    <ScrollView testID="inventory-list" style={styles.inventory}>
      {items.map(item => <Row key={item.id} item={item} onUse={use} />)}
    </ScrollView>
  );
}

function HudColumn({ world }: { world: Node }) {
  const { party, slots } = useGodotState(world, 'hud_snapshot', 'hud_changed', readHud);
  return (
    <View style={styles.hud}>
      <Text testID="party-label" style={styles.party}>{`${party.health}/${party.maximum}`}</Text>
      <Bar fraction={party.health / party.maximum} style={styles.partyBar} />
      <Image testID="minimap" source="minimap" style={styles.minimap} />
      {slots.map((item, index) => (
        <View
          key={index}
          draggable={item ? true : undefined}
          dragPreview="none"
          onDragStart={event => event.dataTransfer.setData(SLOT_FORMAT, String(index))}
          onDragOver={event => event.preventDefault()}
          onDrop={event => world.call('move_slot', Number(event.dataTransfer.getData(SLOT_FORMAT)), index)}
          style={[styles.slot, { left: 16 + SLOT_STEP * index }]}>
          <Text testID={`slot-${index}`}>{item}</Text>
        </View>
      ))}
      <Text style={styles.objective}>
        <Text className="font-bold">Defeat the three sentries</Text>
      </Text>
    </View>
  );
}

export function ComparisonHud({ world }: { world: Node }) {
  const enemies: GArray = world.get('enemies');
  return (
    <View style={styles.screen}>
      {Array.from({ length: enemies.size() }, (_, index) => (
        <EnemyPanel key={index} enemy={enemies.get(index)} index={index} />
      ))}
      <Inventory world={world} />
      <HudColumn world={world} />
    </View>
  );
}

const styles = StyleSheet.create({
  screen: { width: '100%', height: '100%', pointerEvents: 'none', fontSize: 14, color: '#f0f0f0' },
  enemy: {
    position: 'absolute', top: ENEMY_PANEL.y, width: ENEMY_PANEL.width, height: ENEMY_PANEL.height, padding: 6,
    backgroundColor: '#2a2a2a', justifyContent: 'space-between', pointerEvents: 'auto',
  },
  track: { height: 8, backgroundColor: '#444444' },
  fill: { height: '100%', backgroundColor: '#5aa05a' },
  inventory: {
    position: 'absolute', left: INVENTORY.x, top: INVENTORY.y, width: INVENTORY.width, height: INVENTORY.height,
    pointerEvents: 'auto',
  },
  row: {
    height: ROW_HEIGHT, flexShrink: 0, flexDirection: 'row', alignItems: 'center', justifyContent: 'flex-start',
    paddingLeft: 4, paddingRight: 4, textAlign: 'left',
  },
  icon: { width: 24, height: 24, marginRight: 8 },
  title: { flexGrow: 1 },
  hud: {
    position: 'absolute', left: HUD.x, top: HUD.y, width: HUD.width, height: HUD.height, backgroundColor: '#2a2a2a',
    pointerEvents: 'auto',
  },
  party: { position: 'absolute', left: 16, top: 16 },
  partyBar: { position: 'absolute', left: 16, top: 44, width: 272, height: 12 },
  minimap: { position: 'absolute', left: 16, top: 72, width: 272, height: 153 },
  slot: {
    position: 'absolute', top: SLOTS_TOP, width: SLOT_SIZE, height: SLOT_SIZE, backgroundColor: '#3a3a3a',
    alignItems: 'center', justifyContent: 'center',
  },
  objective: { position: 'absolute', left: 16, top: SLOTS_TOP + SLOT_SIZE + 24, width: 272 },
});

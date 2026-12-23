import {Text, View} from 'react-native';
import {create} from 'zustand';
import {Button} from './controls';

const useGame = create((set, get) => ({
  coins: 5,
  health: 100,
  buyPotion: () => get().coins >= 5 && set(state => ({coins: state.coins - 5, health: state.health + 10})),
  earn: amount => set(state => ({coins: state.coins + amount})),
}));

const renders = {coins: 0, health: 0};
globalThis.__zustand = {renders, store: useGame};

function Coins() {
  renders.coins++;
  return <Text testID="coins">{useGame(state => state.coins)}</Text>;
}

function Health() {
  renders.health++;
  return <Text testID="health">{useGame(state => state.health)}</Text>;
}

export default function Zustand() {
  return (
    <View>
      <Coins />
      <Health />
      <Button testID="buy" title="Buy a potion" onPress={useGame(state => state.buyPotion)} />
    </View>
  );
}

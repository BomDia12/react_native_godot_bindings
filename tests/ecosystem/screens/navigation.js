import {
  NavigationContainer,
  StackRouter,
  createNavigatorFactory,
  useFocusEffect,
  useNavigationBuilder,
} from '@react-navigation/native';
import {useCallback} from 'react';
import {StyleSheet, Text, View} from 'react-native';
import {Button} from './controls';

const events = [];
globalThis.__navigation = {events};

function CardNavigator({children, initialRouteName, screenOptions}) {
  const {state, descriptors, NavigationContent} = useNavigationBuilder(StackRouter, {
    children,
    initialRouteName,
    screenOptions,
  });
  return (
    <NavigationContent>
      {state.routes.map((route, index) => (
        <View key={route.key} style={index === state.index ? styles.card : styles.hidden}>
          <Text testID={'title_' + route.name}>{descriptors[route.key].options.title}</Text>
          {descriptors[route.key].render()}
        </View>
      ))}
    </NavigationContent>
  );
}

const Card = createNavigatorFactory(CardNavigator)();

function useFocusEvents(name) {
  useFocusEffect(
    useCallback(() => {
      events.push(name + ':focus');
      return () => events.push(name + ':blur');
    }, [name]),
  );
}

function Inventory({navigation}) {
  useFocusEvents('inventory');
  return <Button testID="open_potion" title="Potion" onPress={() => navigation.navigate('Item', {name: 'Potion'})} />;
}

function Item({route}) {
  useFocusEvents('item');
  return <Text testID="item">{route.params.name}</Text>;
}

export default function Navigation() {
  return (
    <NavigationContainer>
      <Card.Navigator initialRouteName="Inventory">
        <Card.Screen name="Inventory" component={Inventory} options={{title: 'Your items'}} />
        <Card.Screen name="Item" component={Item} options={({route}) => ({title: 'About ' + route.params.name})} />
      </Card.Navigator>
    </NavigationContainer>
  );
}

const styles = StyleSheet.create({
  card: {flex: 1},
  hidden: {display: 'none'},
});

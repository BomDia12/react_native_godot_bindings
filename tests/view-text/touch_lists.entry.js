import React from 'react';
import {AppRegistry, Pressable, ScrollView, Switch, Text, View} from 'react-native';

const events = [];
global.__touchLists = {events};
const log = name => event => {
  events.push(name === 'momentumEnd' || name === 'endDrag' ? `${name} ${event.nativeEvent.contentOffset.x}` : name);
};

function TouchListsApp() {
  return (
    <View style={{flex: 1}}>
      <ScrollView nativeID="settings" style={{height: 60, flexGrow: 0}}>
        <Switch nativeID="setting" onValueChange={log('switch')} />
        <View style={{height: 200}} />
      </ScrollView>
      <ScrollView nativeID="list" style={{height: 200}}>
        {Array.from({length: 20}, (_, index) => (
          <View key={index} onClick={log('click')}>
            <Pressable nativeID={`row${index}`} style={{height: 60}} onPress={log('press')} onTouchStart={log('touchStart')} onTouchEnd={log('touchEnd')} onPointerDown={log('pointerDown')}>
              <Text>Row {index}</Text>
            </Pressable>
          </View>
        ))}
      </ScrollView>
      <ScrollView nativeID="pages" horizontal pagingEnabled style={{width: 300, height: 100, flexGrow: 0}} onScrollEndDrag={log('endDrag')} onMomentumScrollEnd={log('momentumEnd')}>
        {Array.from({length: 6}, (_, index) => <View key={index} style={{width: 300, height: 100}} />)}
      </ScrollView>
      <ScrollView nativeID="outer" style={{height: 100}} onScrollBeginDrag={log('outer')}>
        <ScrollView nativeID="inner" horizontal style={{height: 80}} onScrollBeginDrag={log('inner')}>
          <View style={{width: 800, height: 80}} />
        </ScrollView>
        <View style={{height: 200}} />
      </ScrollView>
      <ScrollView nativeID="cards" style={{height: 100}}>
        <View style={{height: 400, filter: [{brightness: 0.5}]}} onTouchStart={log('card')} />
      </ScrollView>
    </View>
  );
}

AppRegistry.registerComponent('TouchListsApp', () => TouchListsApp);

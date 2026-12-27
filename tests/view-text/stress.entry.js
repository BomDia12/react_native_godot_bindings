import React, {useEffect, useRef, useState} from 'react';
import {
  Animated,
  AppRegistry,
  FlatList,
  LayoutAnimation,
  ScrollView,
  SectionList,
  Text,
  TouchableOpacity,
  View,
  VirtualizedList,
} from 'react-native';
import GodotWindow from 'godot-react-native/GodotWindow';
import {onChanged, useGodotScene} from 'godot-react-native/scene';

const ROWS = Array.from({length: 5000}, (_, index) => ({id: `row-${index}`, title: `Row ${index}`}));
const ROW_HEIGHT = 20;

global.__godotStress = {lists: {}, updates: {}, lifecycle: {mounted: 0, changes: 0}};

// A long FlatList the smoke scrolls, beside a SectionList, a VirtualizedList
// and a ScrollView with 2,000 children that it mounts and unmounts.
function StressListsApp() {
  const list = useRef(null);
  const [scrollChildren, setScrollChildren] = useState(false);
  global.__godotStress.lists = {
    scrollTo: offset => list.current?.scrollToOffset({offset, animated: false}),
    showScrollChildren: setScrollChildren,
  };
  return (
    <View style={{flex: 1}}>
      <FlatList
        ref={list}
        testID="stress-flat"
        style={{height: 200}}
        data={ROWS}
        windowSize={21}
        keyExtractor={row => row.id}
        getItemLayout={(_data, index) => ({length: ROW_HEIGHT, offset: ROW_HEIGHT * index, index})}
        renderItem={({item}) => (
          <TouchableOpacity style={{height: ROW_HEIGHT}}>
            <Text>{item.title}</Text>
          </TouchableOpacity>
        )}
      />
      <SectionList
        style={{height: 100}}
        sections={[
          {title: 'First', data: ROWS.slice(0, 200)},
          {title: 'Second', data: ROWS.slice(200, 400)},
        ]}
        keyExtractor={row => row.id}
        renderItem={({item}) => <Text>{item.title}</Text>}
        renderSectionHeader={({section}) => <Text>{section.title}</Text>}
      />
      <VirtualizedList
        style={{height: 100}}
        data={ROWS}
        initialNumToRender={20}
        getItemCount={data => data.length}
        getItem={(data, index) => data[index]}
        keyExtractor={row => row.id}
        renderItem={({item}) => <Text>{item.title}</Text>}
      />
      {scrollChildren ? (
        <ScrollView testID="stress-scroll" style={{height: 100}}>
          {ROWS.slice(0, 2000).map(row => (
            <View key={row.id} style={{height: 4, backgroundColor: '#334466'}} />
          ))}
        </ScrollView>
      ) : null}
    </View>
  );
}

// Updates its state every frame, which the smoke reads back by name.
function useFrameTicks(name) {
  const [tick, setTick] = useState(0);
  useEffect(() => {
    let frame = requestAnimationFrame(function step() {
      setTick(value => value + 1);
      frame = requestAnimationFrame(step);
    });
    return () => cancelAnimationFrame(frame);
  }, []);
  global.__godotStress.updates[name] = tick;
  return tick;
}

function StressAnimatedApp({name}) {
  const tick = useFrameTicks(name);
  const value = useRef(new Animated.Value(0)).current;
  useEffect(() => {
    const loop = Animated.loop(Animated.timing(value, {toValue: 1, duration: 500, useNativeDriver: true}));
    loop.start();
    return () => loop.stop();
  }, [value]);
  const translateX = value.interpolate({inputRange: [0, 1], outputRange: [0, 40]});
  return (
    <Animated.View style={{width: 80, height: 40, backgroundColor: '#446688', opacity: value, transform: [{translateX}]}}>
      <Text>{tick}</Text>
    </Animated.View>
  );
}

function StressLayoutApp() {
  const [width, setWidth] = useState(40);
  const tick = useFrameTicks('layout');
  useEffect(() => {
    LayoutAnimation.configureNext(LayoutAnimation.Presets.easeInEaseOut);
    setWidth(40 + (tick % 2) * 40);
  }, [tick]);
  return <View style={{width, height: 40, backgroundColor: '#664488'}} />;
}

function StressSceneValue({rootTag}) {
  const scene = useGodotScene(rootTag);
  global.__godotStress.updates.scene = scene?.value?.value ?? -1;
  return <Text>{scene ? scene.value.value : 'waiting'}</Text>;
}

// Shows the bound node's value until the smoke hides it, which unmounts the
// hook while the root stays.
function StressSceneApp({rootTag}) {
  const [shown, setShown] = useState(true);
  global.__godotStress.hideScene = () => setShown(false);
  return <View style={{flex: 1, backgroundColor: '#202020'}}>{shown ? <StressSceneValue rootTag={rootTag} /> : null}</View>;
}

// One cycle's worth of everything that holds resources: an HTTP request, a
// WebSocket, a timer, a native animation, a Godot window and, on a bound root,
// its scene snapshots and changes.
function StressLifecycleApp({rootTag}) {
  const [status, setStatus] = useState('starting');
  const scene = useGodotScene(rootTag);
  useEffect(() => {
    const changes = onChanged(rootTag, change => {
      if (change.event === 'changed') {
        global.__godotStress.lifecycle.changes += 1;
      }
    });
    return () => changes.remove();
  }, [rootTag]);
  const value = useRef(new Animated.Value(0)).current;
  useEffect(() => {
    global.__godotStress.lifecycle.mounted += 1;
    return () => {
      global.__godotStress.lifecycle.mounted -= 1;
    };
  }, []);
  useEffect(() => {
    const fixture = global.__godotStress.lifecycle.fixture;
    let socket = null;
    if (fixture) {
      // A connection that stays open for the next request would count as a leak.
      fetch(fixture.http + '/until-close')
        .then(response => response.text())
        .then(() => setStatus('fetched'))
        .catch(error => setStatus('fetch failed: ' + error));
      socket = new WebSocket(fixture.websocket, ['fixture']);
      socket.onopen = () => socket.send('hello');
    }
    const timer = setTimeout(() => setStatus(current => current + ' timer'), 10000);
    const loop = Animated.loop(Animated.timing(value, {toValue: 1, duration: 300, useNativeDriver: true}));
    loop.start();
    return () => {
      clearTimeout(timer);
      loop.stop();
      socket?.close();
    };
  }, [value]);
  return (
    <View style={{flex: 1}}>
      <Animated.View style={{width: 20, height: 20, opacity: value, backgroundColor: '#228844'}} />
      <Text>{scene ? `${status} ${scene.value.value}` : status}</Text>
      <GodotWindow title="Stress" width={120} height={80}>
        <Text>Window</Text>
      </GodotWindow>
    </View>
  );
}

AppRegistry.registerComponent('GodotStressListsApp', () => StressListsApp);
AppRegistry.registerComponent('GodotStressAnimatedOneApp', () => () => <StressAnimatedApp name="animatedOne" />);
AppRegistry.registerComponent('GodotStressAnimatedTwoApp', () => () => <StressAnimatedApp name="animatedTwo" />);
AppRegistry.registerComponent('GodotStressLayoutApp', () => StressLayoutApp);
AppRegistry.registerComponent('GodotStressSceneApp', () => StressSceneApp);
AppRegistry.registerComponent('GodotStressLifecycleApp', () => StressLifecycleApp);

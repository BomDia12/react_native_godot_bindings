import React, {useEffect, useState} from 'react';
import {AppRegistry, AppState, Text, View} from 'react-native';

global.__godotMemoryWarnings = 0;

function InstrumentationApp() {
  const [ticks, setTicks] = useState(0);
  useEffect(() => {
    const subscription = AppState.addEventListener('memoryWarning', () => {
      global.__godotMemoryWarnings += 1;
    });
    return () => subscription.remove();
  }, []);
  useEffect(() => {
    const timer = setInterval(() => setTicks(value => value + 1), 50);
    return () => clearInterval(timer);
  }, []);
  return (
    <View style={{flex: 1, padding: 8}}>
      <Text>Ticks {ticks}</Text>
    </View>
  );
}

AppRegistry.registerComponent('GodotInstrumentationApp', () => InstrumentationApp);

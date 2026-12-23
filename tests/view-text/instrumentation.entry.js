import React, {useEffect, useState} from 'react';
import {AppRegistry, AppState, Image, Text, View} from 'react-native';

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

global.__godotPointerCounts = {moves: 0, enters: 0, leaves: 0};

// Three views side by side within the 64-pixel window of headless runs.
function PointerListenersApp() {
  const counts = global.__godotPointerCounts;
  return (
    <View style={{flex: 1, flexDirection: 'row'}}>
      <View testID="quiet" style={{width: 20, height: 20, backgroundColor: '#224466'}} />
      <View testID="moving" onPointerMove={() => (counts.moves += 1)} style={{width: 20, height: 20, backgroundColor: '#446622'}} />
      <View
        testID="entering"
        onPointerEnter={() => (counts.enters += 1)}
        onPointerLeave={() => (counts.leaves += 1)}
        style={{width: 20, height: 20, backgroundColor: '#662244'}}
      />
    </View>
  );
}

AppRegistry.registerComponent('GodotPointerListenersApp', () => PointerListenersApp);

const ROWS = Array.from({length: 50}, (_, index) => `Row ${index}`);

// Re-renders every 16 ms with only a background color changing, so no text
// or layout input changes.
function LayoutWorkApp() {
  const [tick, setTick] = useState(0);
  const [label, setLabel] = useState('Row');
  useEffect(() => {
    const timer = setInterval(() => setTick(value => value + 1), 16);
    global.__godotRelabelRows = setLabel;
    return () => clearInterval(timer);
  }, []);
  return (
    <View style={{flex: 1, flexDirection: 'row', flexWrap: 'wrap', backgroundColor: tick % 2 ? '#202020' : '#303030'}}>
      {ROWS.map((row, index) => (
        <Text key={row} style={{width: 100, color: '#f0f0f0'}}>
          {`${label} ${index}`}
        </Text>
      ))}
    </View>
  );
}

AppRegistry.registerComponent('GodotLayoutWorkApp', () => LayoutWorkApp);

// Shows the images whose sources the smoke publishes once it has written them.
function ImageDecodingApp() {
  const [sources, setSources] = useState([]);
  useEffect(() => {
    const timer = setInterval(() => setSources(global.__godotDecodeSources ?? []), 50);
    return () => clearInterval(timer);
  }, []);
  return (
    <View style={{flex: 1, flexDirection: 'row', flexWrap: 'wrap', backgroundColor: '#202020'}}>
      {sources.map(uri => (
        <Image key={uri} testID={uri} source={{uri}} style={{width: 128, height: 128}} />
      ))}
    </View>
  );
}

AppRegistry.registerComponent('GodotImageDecodingApp', () => ImageDecodingApp);

global.__godotImageRequests = {size: null, measured: {}};

// One source at two scales, and an image hidden and shown again, which mounts
// a new view for the request its first view already consumed.
function ImageRequestsApp() {
  const [uri, setUri] = useState(null);
  const [hidden, setHidden] = useState(false);
  useEffect(() => {
    global.__godotImageRequests.show = source => {
      setUri(source);
      Image.getSize(source, (width, height) => {
        global.__godotImageRequests.size = [width, height];
      });
    };
    global.__godotImageRequests.hide = setHidden;
    global.__godotImageRequests.measure = sources => {
      for (const [name, source] of Object.entries(sources)) {
        Image.getSize(
          source,
          (width, height) => {
            global.__godotImageRequests.measured[name] = [width, height];
          },
          () => {
            global.__godotImageRequests.measured[name] = 'rejected';
          },
        );
      }
    };
  }, []);
  return (
    <View style={{flex: 1, flexDirection: 'row', backgroundColor: '#202020'}}>
      {uri && (
        <>
          <Image nativeID="one" source={{uri, scale: 1}} style={{width: 20, height: 20, display: hidden ? 'none' : 'flex'}} />
          <Image nativeID="two" source={{uri, scale: 2}} style={{width: 20, height: 20}} />
        </>
      )}
    </View>
  );
}

AppRegistry.registerComponent('GodotImageRequestsApp', () => ImageRequestsApp);

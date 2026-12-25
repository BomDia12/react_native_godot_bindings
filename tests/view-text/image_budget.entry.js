import React, {useState} from 'react';
import {AppRegistry, Image, View} from 'react-native';

global.__godotImageBudget = {failed: {}, settled: {}};

// Shows the images the smoke asks for, each keyed by its URI.
function ImageBudgetApp() {
  const [uris, setUris] = useState([]);
  const [replacements, setReplacements] = useState({});
  global.__godotImageBudget.show = setUris;
  // What became of requests that no Image shows.
  global.__godotImageBudget.request = (name, promise) => {
    global.__godotImageBudget.settled[name] = null;
    promise.then(
      () => (global.__godotImageBudget.settled[name] = 'resolved'),
      error => (global.__godotImageBudget.settled[name] = String(error.message)),
    );
  };
  global.__godotImageBudget.prefetch = uri => global.__godotImageBudget.request('prefetch', Image.prefetch(uri));
  global.__godotImageBudget.getSize = uri => global.__godotImageBudget.request('getSize', Image.getSize(uri));
  global.__godotImageBudget.fetch = uri => global.__godotImageBudget.request('fetch', fetch(uri));
  global.__godotImageBudget.replace = (uri, replacement) => setReplacements(uri ? {[uri]: replacement} : {});
  return (
    <View style={{flex: 1, flexDirection: 'row', flexWrap: 'wrap', backgroundColor: '#202020'}}>
      {uris.map(uri => (
        <Image
          key={uri}
          nativeID={uri}
          source={{uri: replacements[uri] ?? uri}}
          onError={event => {
            global.__godotImageBudget.failed[uri] = event.nativeEvent.error;
          }}
          style={{width: 16, height: 16}}
        />
      ))}
    </View>
  );
}

AppRegistry.registerComponent('GodotImageBudgetApp', () => ImageBudgetApp);

class Boundary extends React.Component {
  state = {message: null};

  static getDerivedStateFromError(error) {
    return {message: error.message};
  }

  render() {
    global.__godotImageProps.childrenError = this.state.message;
    return this.state.message == null ? this.props.children : null;
  }
}

global.__godotImageProps = {childrenError: null, warnings: []};

function ImagePropsApp({uri}) {
  return (
    <View style={{flex: 1, backgroundColor: '#202020'}}>
      <Image nativeID="alt" alt="A sword" source={{uri}} style={{width: 16, height: 16}} />
      <Image nativeID="label" alt="A sword" aria-label="Sharp sword" aria-busy source={{uri}} style={{width: 16, height: 16}} />
      <Image nativeID="empty" source={{uri: ''}} style={{width: 16, height: 16}} />
      <Boundary>
        <Image source={{uri}} style={{width: 16, height: 16}}>
          <View />
        </Image>
      </Boundary>
    </View>
  );
}

const warn = console.warn;
console.warn = (...args) => {
  global.__godotImageProps.warnings.push(args.join(' '));
  if (args[0] !== 'source.uri should not be an empty string') {
    warn(...args);
  }
};

AppRegistry.registerComponent('GodotImagePropsApp', () => ImagePropsApp);

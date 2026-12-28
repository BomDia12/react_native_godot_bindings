import React from 'react';
import {AppRegistry, View} from 'react-native';
import components from './components';

const fixture = (global.__devComponents = {names: Object.keys(components), mounted: null, errors: [], events: []});

// React and React Native report misuse that only development builds check, such
// as an event declared twice, by throwing or through console.error.
const consoleError = console.error;
console.error = (...args) => {
  fixture.errors.push(args.map(String).join(' '));
  consoleError(...args);
};

class Case extends React.Component {
  state = {failed: false};

  static getDerivedStateFromError() {
    return {failed: true};
  }

  componentDidMount() {
    fixture.mounted = this.props.name;
  }

  componentDidCatch(error) {
    fixture.errors.push(String(error));
    fixture.mounted = this.props.name;
  }

  render() {
    return this.state.failed ? null : this.props.children;
  }
}

function DevComponentsApp() {
  const [name, show] = React.useState(null);
  const Component = components[name];
  fixture.show = show;
  return (
    <View nativeID="stage" style={{flex: 1, padding: 20}}>
      {Component && (
        <Case key={name} name={name}>
          <Component record={event => fixture.events.push(event)} />
        </Case>
      )}
    </View>
  );
}

AppRegistry.registerComponent('GodotDevComponentsApp', () => DevComponentsApp);

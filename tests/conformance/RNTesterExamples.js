import React, {Component, useState} from 'react';
import {ScrollView, StyleSheet, View} from 'react-native';
import {examples, excluded} from './example_list';

const runner = (global.__rnTester = {
  excluded: Object.keys(excluded),
  // Every example as [module key, index], in the order the runner mounts them.
  screens: () =>
    Object.keys(examples).flatMap(key =>
      load(key)
        .examples.map(({platform}, index) => (platform == null ? [key, index] : null))
        .filter(Boolean),
    ),
  title: (key, index) => load(key).examples[index].title,
  indexOf: (key, title) => load(key).examples.findIndex(example => example.title.trim() === title),
  mounted: null,
  error: null,
  show: () => {},
});

function load(key) {
  const module = examples[key]();
  return module.default ?? module;
}

class ErrorBoundary extends Component {
  state = {failed: false};

  static getDerivedStateFromError() {
    return {failed: true};
  }

  componentDidCatch(error) {
    runner.error = String(error?.stack ?? error);
  }

  render() {
    return this.state.failed ? null : this.props.children;
  }
}

function Screen({screen: [key, index]}) {
  const {render: Example, scrollable} = load(key).examples[index];
  const Container = scrollable === true ? ScrollView : View;
  return (
    <Container style={styles.screen} testID="example-container">
      <Example />
    </Container>
  );
}

export default function RNTesterExamples() {
  const [screen, setScreen] = useState(null);
  runner.show = next => {
    runner.error = null;
    runner.mounted = null;
    setScreen(next);
  };
  React.useEffect(() => {
    runner.mounted = screen;
  }, [screen]);
  // Showing the same example again mounts a new one.
  const mounts = React.useRef(0);
  React.useMemo(() => mounts.current++, [screen]);
  return screen == null ? null : (
    <ErrorBoundary key={mounts.current}>
      <Screen screen={screen} />
    </ErrorBoundary>
  );
}

const styles = StyleSheet.create({
  screen: {flex: 1},
});

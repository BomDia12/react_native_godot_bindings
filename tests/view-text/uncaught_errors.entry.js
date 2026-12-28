import React from 'react';
import {AppRegistry, Text} from 'react-native';

function throwError(message) {
  throw new Error(message);
}

global.__throwLater = message => {
  setTimeout(() => throwError(message), 0);
};

AppRegistry.registerComponent('UncaughtErrorApp', () => () => <Text>Still running</Text>);

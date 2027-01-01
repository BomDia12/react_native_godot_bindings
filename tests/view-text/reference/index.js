import React from 'react';
import {AppRegistry, View} from 'react-native';

// Everyday uses that the reference smokes compare with Godot's own controls and
// with the behavior Android and iOS define. The reference case loads this app
// from the release bundle and the reference-dev case from Metro.
global.__reference = {};

const Colors = require('./colors').default;
const Input = require('./input').default;
const Motion = require('./motion').default;
const Texts = require('./texts').default;

AppRegistry.registerComponent('GodotReferenceApp', () => () => (
  <View style={{flex: 1}}>
    <Motion />
    <Input />
    <Colors />
    <Texts />
  </View>
));

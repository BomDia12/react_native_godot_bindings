#!/usr/bin/env node
'use strict';

const path = require('path');
const {generateLibrary} = require('../cli/codegen.cjs');

const packageRoot = path.resolve(__dirname, '..');
const outputRoot = path.resolve(packageRoot, '../../extension/react_native_bindings/generated');
const reactNativeRoot = path.dirname(require.resolve('react-native/package.json', {paths: [packageRoot]}));

generateLibrary('FBReactNativeSpec', path.join(reactNativeRoot, 'src'), outputRoot);
generateLibrary('ReactNativeGodotSpec', path.join(packageRoot, 'specs'), outputRoot);

// Applications import these community packages unchanged; Godot implements their native contracts.
const communityRoot = name => path.dirname(require.resolve(`${name}/package.json`, {paths: [packageRoot]}));
generateLibrary('RNCSlider', path.join(communityRoot('@react-native-community/slider'), 'src'), outputRoot);
generateLibrary('AsyncStorageSpec', path.join(communityRoot('@react-native-async-storage/async-storage'), 'src'), outputRoot);

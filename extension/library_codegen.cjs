#!/usr/bin/env node
'use strict';

// Writes the C++ codegen output of a native library's specs, which the library's binary
// compiles in. react-native-godot resolves from the library's package, as a dev dependency,
// and must be the version the SDK's headers come from.
// Usage: node library_codegen.cjs <library package> <output directory> <SDK version>

const fs = require('fs');
const path = require('path');

const [root, output, sdkVersion] = process.argv.slice(2);
const {codegenConfig} = JSON.parse(fs.readFileSync(path.join(root, 'package.json'), 'utf8'));
const reactNativeGodot = path.dirname(require.resolve('react-native-godot/package.json', {paths: [root]}));
const {version} = JSON.parse(fs.readFileSync(path.join(reactNativeGodot, 'package.json'), 'utf8'));
if (version !== sdkVersion) {
  console.error(`${root} resolves react-native-godot ${version} from ${reactNativeGodot}, but the SDK is ${sdkVersion}. Install react-native-godot ${sdkVersion}.`);
  process.exit(1);
}
const {generateLibrary} = require(path.join(reactNativeGodot, 'cli', 'codegen.cjs'));

fs.rmSync(output, {recursive: true, force: true});
generateLibrary(codegenConfig.name, path.resolve(root, codegenConfig.jsSrcsDir), output);

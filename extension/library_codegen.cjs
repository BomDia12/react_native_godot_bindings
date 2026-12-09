#!/usr/bin/env node
'use strict';

// Writes the C++ codegen output of a native library's specs, which the library's binary
// compiles in. react-native-godot resolves from the library's package, as a dev dependency.
// Usage: node library_codegen.cjs <library package> <output directory>

const fs = require('fs');
const path = require('path');

const [root, output] = process.argv.slice(2);
const {codegenConfig} = JSON.parse(fs.readFileSync(path.join(root, 'package.json'), 'utf8'));
const reactNativeGodot = path.dirname(require.resolve('react-native-godot/package.json', {paths: [root]}));
const {generateLibrary} = require(path.join(reactNativeGodot, 'cli', 'codegen.cjs'));

fs.rmSync(output, {recursive: true, force: true});
generateLibrary(codegenConfig.name, path.resolve(root, codegenConfig.jsSrcsDir), output);

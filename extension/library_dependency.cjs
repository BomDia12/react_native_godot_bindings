#!/usr/bin/env node
'use strict';

// Prints where a native library that another one depends on keeps its package, module and
// binaries. It resolves from the depending library's package, as a dependency.
// Usage: node library_dependency.cjs <library package> <dependency's package name>

const fs = require('fs');
const path = require('path');

const [root, name] = process.argv.slice(2);
let dependencyRoot;
try {
  dependencyRoot = path.dirname(require.resolve(`${name}/package.json`, {paths: [root]}));
} catch {
  console.error(`${root} can't resolve the native library ${name}. Install it as a dependency.`);
  process.exit(1);
}
const config = path.join(dependencyRoot, 'react-native.config.js');
const godot = fs.existsSync(config) ? require(config).dependency?.platforms?.godot : null;
if (godot?.binaries == null) {
  console.error(`${name} names no binaries in its react-native.config.js, so it has no native library to build against.`);
  process.exit(1);
}
const resolve = relative => (relative == null ? null : path.resolve(dependencyRoot, relative));
console.log(JSON.stringify({root: dependencyRoot, module: resolve(godot.module), binaries: resolve(godot.binaries)}));

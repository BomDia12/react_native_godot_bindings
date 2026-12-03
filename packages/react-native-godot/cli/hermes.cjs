'use strict';

const crypto = require('crypto');
const fs = require('fs');
const path = require('path');
const {execFileSync} = require('child_process');

// The arguments upstream's release builds pass hermesc.
const HERMESC_ARGUMENTS = ['-emit-binary', '-O', '-max-diagnostic-width=80', '-output-source-map'];
// The folders the hermes-compiler package ships hermesc in, by host.
const HOST_BINARIES = {linux: 'linux64-bin', darwin: 'osx-bin', win32: 'win64-bin'};
const CACHE_DAYS = 30;
const BYTECODE_MAGIC = Buffer.from([0xc6, 0x1f, 0xbc, 0x03, 0xc1, 0x03, 0x19, 0x1f]);

// The hermes-compiler that react-native depends on, which matches the Hermes the
// module links, or HERMESC when it is set.
function findHermesc(projectRoot) {
  const reactNative = path.dirname(require.resolve('react-native/package.json', {paths: [projectRoot, __dirname]}));
  const manifest = require.resolve('hermes-compiler/package.json', {paths: [reactNative]});
  const {version} = JSON.parse(fs.readFileSync(manifest, 'utf8'));
  if (process.env.HERMESC) {
    return {executable: process.env.HERMESC, version: `${version}:${process.env.HERMESC}`};
  }
  const folder = HOST_BINARIES[process.platform];
  if (folder == null || (process.platform !== 'darwin' && process.arch !== 'x64')) {
    throw new Error('Hermes bytecode needs a host that hermes-compiler supports; build with --bytecode false.');
  }
  const executable = path.join(path.dirname(manifest), 'hermesc', folder, process.platform === 'win32' ? 'hermesc.exe' : 'hermesc');
  return {executable, version};
}

function isBytecode(file) {
  const handle = fs.openSync(file, 'r');
  try {
    const start = Buffer.alloc(BYTECODE_MAGIC.length);
    fs.readSync(handle, start, 0, start.length, 0);
    return start.equals(BYTECODE_MAGIC);
  } finally {
    fs.closeSync(handle);
  }
}

function pruneCache(cacheDirectory) {
  const oldest = Date.now() - CACHE_DAYS * 24 * 60 * 60 * 1000;
  for (const name of fs.readdirSync(cacheDirectory)) {
    const file = path.join(cacheDirectory, name);
    if (fs.statSync(file).mtimeMs < oldest) {
      fs.rmSync(file, {force: true});
    }
  }
}

// Replaces the JavaScript bundle with Hermes bytecode and its source map with
// the composition of Metro's map and hermesc's, which maps bytecode offsets back
// to the sources. A bundle whose JavaScript is unchanged reuses the bytecode
// compiled before.
function compileBytecode({projectRoot, bundle, sourceMap}) {
  const {composeSourceMaps} = require('metro-source-map');
  const hermesc = findHermesc(projectRoot);
  const javascript = fs.readFileSync(bundle);
  const key = crypto.createHash('sha256').update(javascript).update(JSON.stringify(HERMESC_ARGUMENTS)).update(hermesc.version).digest('hex');
  const cacheDirectory = path.join(projectRoot, 'node_modules', '.cache', 'react-native-godot', 'hermes');
  fs.mkdirSync(cacheDirectory, {recursive: true});
  pruneCache(cacheDirectory);
  const cachedBytecode = path.join(cacheDirectory, key + '.hbc');
  const cachedMap = cachedBytecode + '.map';
  if (fs.existsSync(cachedBytecode) && fs.existsSync(cachedMap)) {
    const now = new Date();
    fs.utimesSync(cachedBytecode, now, now);
    fs.utimesSync(cachedMap, now, now);
  } else {
    const output = bundle + '.hbc';
    execFileSync(hermesc.executable, [...HERMESC_ARGUMENTS, '-out', output, bundle], {stdio: ['ignore', 'inherit', 'inherit']});
    fs.renameSync(output, cachedBytecode);
    fs.renameSync(output + '.map', cachedMap);
  }
  const composed = composeSourceMaps([JSON.parse(fs.readFileSync(sourceMap, 'utf8')), JSON.parse(fs.readFileSync(cachedMap, 'utf8'))]);
  fs.writeFileSync(sourceMap, JSON.stringify(composed));
  fs.copyFileSync(cachedBytecode, bundle);
}

module.exports = {BYTECODE_MAGIC, compileBytecode, findHermesc, isBytecode};

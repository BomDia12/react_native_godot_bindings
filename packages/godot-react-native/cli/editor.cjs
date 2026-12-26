'use strict';

const fs = require('fs');
const os = require('os');
const path = require('path');
const {download, extractZip, withStaging} = require('./download.cjs');

const PACKAGE_ROOT = path.join(__dirname, '..');

// Where the official editor archive of each host keeps the editor.
const EDITOR_BINARIES = {
  linux: version => `Godot_v${version}-stable_linux.x86_64`,
  // The console wrapper shows the editor's output in the terminal and waits for it to quit.
  win32: version => `Godot_v${version}-stable_win64_console.exe`,
  darwin: () => path.join('Godot.app', 'Contents', 'MacOS', 'Godot'),
};

function cacheRoot() {
  const caches = process.platform === 'win32' ? process.env.LOCALAPPDATA : process.env.XDG_CACHE_HOME;
  return path.join(caches || path.join(os.homedir(), '.cache'), 'godot-react-native');
}

function hostPlatform() {
  const architectures = {x64: 'x86_64', arm64: 'arm64'};
  return `${process.platform}-${architectures[process.arch] ?? process.arch}`;
}

// The Godot release and addon archives a copy of this package was released with, which scripts/package_npm.sh records.
function readPlatform(packageRoot = PACKAGE_ROOT) {
  const file = path.join(packageRoot, 'godot-platform.json');
  return fs.existsSync(file) ? JSON.parse(fs.readFileSync(file, 'utf8')) : null;
}

// Downloads the official Godot editor once per machine.
async function downloadEditor(platform) {
  const release = platform.editors[hostPlatform()];
  if (release == null) {
    throw new Error(`React Native for Godot doesn't support Godot editors on ${hostPlatform()}.`);
  }
  const directory = path.join(cacheRoot(), `godot-${platform.godot}`);
  const binary = path.join(directory, EDITOR_BINARIES[process.platform](platform.godot));
  if (!fs.existsSync(binary)) {
    await withStaging(cacheRoot(), async staging => {
      const archive = path.join(staging, 'editor.zip');
      await download(release, archive);
      extractZip(archive, path.join(staging, 'editor'));
      fs.rmSync(directory, {recursive: true, force: true});
      fs.renameSync(path.join(staging, 'editor'), directory);
    });
    fs.chmodSync(binary, 0o755);
  }
  return binary;
}

// The editor a command runs: one named explicitly, or the official editor of the Godot release this package supports.
async function resolveEditor({godot} = {}) {
  const explicit = godot ?? process.env.GODOT_EDITOR;
  if (explicit) {
    if (!fs.existsSync(explicit)) {
      throw new Error('Godot editor not found: ' + explicit);
    }
    return path.resolve(explicit);
  }
  const platform = readPlatform();
  if (platform == null) {
    throw new Error('This godot-react-native was not packed for a release, so it names no editor. Pass --godot <editor> or set GODOT_EDITOR.');
  }
  return downloadEditor(platform);
}

module.exports = {cacheRoot, downloadEditor, hostPlatform, readPlatform, resolveEditor};

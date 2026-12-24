#!/usr/bin/env node
'use strict';

// Installs the GDExtension this checkout built into a Godot project's addons/react_native/, or removes it.
// Usage: node scripts/install_extension.cjs <project> [--bin <directory of libreact_native binaries> | --uninstall]
const fs = require('fs');
const path = require('path');
const {parseArgs} = require('util');
const {EXTENSION_FILE, PACKAGE_VERSION, installAddons, uninstallAddon} = require('../packages/godot-react-native/cli/addon.cjs');

const REPO_ROOT = path.join(__dirname, '..');

function builtAddon(bin) {
  // Windows libraries load the DLLs beside them; games don't need their import libraries.
  const binaries = fs.existsSync(bin) ? fs.readdirSync(bin).filter(file => /^libreact_native\.|\.dll$/.test(file) && !file.endsWith('.dll.a')) : [];
  if (binaries.length === 0) {
    throw new Error(`${bin} has no libreact_native binaries. Run scripts/build_extension.sh.`);
  }
  const extension = fs.readFileSync(path.join(REPO_ROOT, 'extension', EXTENSION_FILE), 'utf8');
  return {
    extension: extension.replace('[configuration]\n', `[configuration]\nversion = "${PACKAGE_VERSION}"\n`),
    files: Object.fromEntries([
      ...['LICENSE', 'THIRD_PARTY_NOTICES.txt'].map(file => [file, path.join(REPO_ROOT, file)]),
      ...binaries.map(file => [path.join('bin', file), path.join(bin, file)]),
    ]),
  };
}

const {values: options, positionals} = parseArgs({
  allowPositionals: true,
  options: {bin: {type: 'string', default: path.join(REPO_ROOT, 'extension', 'bin')}, uninstall: {type: 'boolean', default: false}},
});
const [project] = positionals;
try {
  if (!fs.existsSync(path.join(project, 'project.godot'))) {
    throw new Error(`${project} is not a Godot project: it has no project.godot`);
  }
  if (options.uninstall) {
    uninstallAddon(project);
  } else {
    installAddons(project, [builtAddon(options.bin)]);
  }
} catch (error) {
  console.error(error.message);
  process.exitCode = 1;
}

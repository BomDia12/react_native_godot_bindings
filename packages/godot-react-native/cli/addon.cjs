'use strict';

const fs = require('fs');
const path = require('path');
const {download, extractZip, withStaging} = require('./download.cjs');
const editor = require('./editor.cjs');
const {ADDON, EXTENSION, libraryLines, mergeExtensions, removeAsides, replaceFile, usesExtension} = require('./native-libraries.cjs');

const {version: PACKAGE_VERSION} = require('../package.json');
const EXTENSION_FILE = path.basename(EXTENSION);
const EXTENSION_LIST = path.join('.godot', 'extension_list.cfg');
const EXTENSION_RESOURCE = 'res://' + EXTENSION.replaceAll(path.sep, '/');
const HOST_TARGETS = {linux: 'linux', win32: 'windows', darwin: 'macos'};

function addonVersion(extension) {
  return /^version\s*=\s*"([^"]*)"$/m.exec(extension)?.[1] ?? 'unknown';
}

function installedExtension(godotRoot) {
  return usesExtension(godotRoot) ? fs.readFileSync(path.join(godotRoot, EXTENSION), 'utf8') : null;
}

// Without the addon, Godot only reports that it doesn't know React Native's classes.
function requireAddon(godotRoot) {
  if (!usesExtension(godotRoot)) {
    throw new Error(`${godotRoot} has no res://addons/react_native. Run npx godot-react-native to install it.`);
  }
}

// Refuses an addon whose C++ is from another release than this package's JavaScript.
function requireMatchingAddon(godotRoot) {
  const extension = installedExtension(godotRoot);
  if (extension != null && addonVersion(extension) !== PACKAGE_VERSION) {
    throw new Error(`res://addons/react_native is version ${addonVersion(extension)}, but godot-react-native is ${PACKAGE_VERSION}. Run npx godot-react-native to install the addon of ${PACKAGE_VERSION}.`);
  }
}

function listedExtensions(godotRoot) {
  const list = path.join(godotRoot, EXTENSION_LIST);
  return fs.existsSync(list) ? fs.readFileSync(list, 'utf8').split('\n').filter(line => line.trim() !== '') : [];
}

function writeExtensionList(godotRoot, entries) {
  const list = path.join(godotRoot, EXTENSION_LIST);
  fs.mkdirSync(path.dirname(list), {recursive: true});
  fs.writeFileSync(list, entries.map(entry => entry + '\n').join(''));
}

// Installs addons, each with the text of its react_native.gdextension and its other files by
// their path in the addon, beside the targets and native libraries the project already has.
function installAddons(godotRoot, addons) {
  const mismatched = addons.map(addon => addonVersion(addon.extension)).find(version => version !== PACKAGE_VERSION);
  if (mismatched != null) {
    throw new Error(`The addon to install is version ${mismatched}, but godot-react-native is ${PACKAGE_VERSION}.`);
  }
  removeAsides(godotRoot);
  for (const {files} of addons) {
    for (const [file, source] of Object.entries(files)) {
      replaceFile(source, path.join(godotRoot, ADDON, file));
    }
  }
  const extensions = [installedExtension(godotRoot), ...addons.map(addon => addon.extension)].filter(text => text != null);
  fs.writeFileSync(path.join(godotRoot, EXTENSION), mergeExtensions(extensions));
  // Godot loads the extensions listed here at startup and only rewrites the list when it
  // imports, so a run that doesn't import first still loads React Native.
  const listed = listedExtensions(godotRoot);
  if (!listed.includes(EXTENSION_RESOURCE)) {
    writeExtensionList(godotRoot, [...listed, EXTENSION_RESOURCE]);
  }
}

function uninstallAddon(godotRoot) {
  fs.rmSync(path.join(godotRoot, ADDON), {recursive: true, force: true});
  writeExtensionList(godotRoot, listedExtensions(godotRoot).filter(entry => entry !== EXTENSION_RESOURCE));
}

function readAddon(directory) {
  const files = fs
    .readdirSync(directory, {recursive: true, withFileTypes: true})
    .filter(entry => entry.isFile())
    .map(entry => path.join(entry.parentPath, entry.name))
    .map(file => [path.relative(directory, file), file])
    .filter(([file]) => file !== EXTENSION_FILE);
  return {extension: fs.readFileSync(path.join(directory, EXTENSION_FILE), 'utf8'), files: Object.fromEntries(files)};
}

// The targets to install: the host's, the requested ones, and those the project has from
// another version. Archives from a local directory replace any the project has.
function targetsToInstall(godotRoot, requested, archives) {
  const extension = installedExtension(godotRoot);
  const installed = extension == null ? [] : libraryLines(extension).map(([tag]) => tag.split('.')[0]);
  const targets = [...new Set([HOST_TARGETS[process.platform], ...requested, ...installed])];
  const current = extension != null && addonVersion(extension) === PACKAGE_VERSION && archives == null;
  return current ? targets.filter(target => !installed.includes(target)) : targets;
}

// Installs the released addon archives of a project's targets, from the archives directory
// when it is given and by downloading them otherwise.
async function installReleasedAddons(godotRoot, {targets = [], archives} = {}) {
  const released = editor.readPlatform().addon;
  const missing = targetsToInstall(godotRoot, targets, archives);
  const unknown = missing.find(target => !(target in released));
  if (unknown != null) {
    throw new Error(`godot-react-native ${PACKAGE_VERSION} has no addon for ${unknown}. It has ${Object.keys(released).join(', ')}.`);
  }
  await withStaging(editor.cacheRoot(), async staging => {
    const addons = [];
    for (const target of missing) {
      const release = released[target];
      const archive = path.join(archives ?? staging, path.basename(release.url));
      if (archives == null) {
        await download(release, archive);
      }
      extractZip(archive, path.join(staging, target));
      addons.push(readAddon(path.join(staging, target, ADDON)));
    }
    if (addons.length > 0) {
      installAddons(godotRoot, addons);
    }
  });
}

module.exports = {EXTENSION_FILE, PACKAGE_VERSION, installAddons, installReleasedAddons, requireAddon, requireMatchingAddon, uninstallAddon};

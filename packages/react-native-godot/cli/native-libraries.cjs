'use strict';

const fs = require('fs');
const path = require('path');
const {readProjectSettings, setProjectSetting} = require('./project.cjs');

const ADDON = path.join('addons', 'react_native');
const EXTENSION = path.join(ADDON, 'react_native.gdextension');
const SETTING = 'react_native/native_libraries';
// lib<name>.<platform>.<target>.<arch>.<extension>, as ReactNativeLibrary names them.
const BINARY = /^lib(\w+)\.(\w+)\.(editor|template_debug|template_release)\.(\w+)\.\w+$/;

// Projects that run React Native's GDExtension load native libraries from
// their binaries instead of from an engine build.
function usesExtension(godotRoot) {
  return fs.existsSync(path.join(godotRoot, EXTENSION));
}

function featureTag(platform, target, arch) {
  return [platform, target === 'editor' ? 'editor' : target.replace('template_', ''), arch].join('.');
}

// The binaries of the linked libraries, each with the feature tag that picks it.
function nativeBinaries(libraries) {
  const binaries = [];
  const owners = {};
  for (const library of libraries.filter(candidate => candidate.binaries != null || candidate.module != null)) {
    if (library.binaries == null) {
      throw new Error(`${library.name} has a native module but no binaries, which React Native's GDExtension needs. Set binaries in its react-native.config.js.`);
    }
    if (!fs.existsSync(library.binaries)) {
      throw new Error(`${library.name} has no ${library.binaries}. Build its native library against React Native's extension SDK.`);
    }
    for (const file of fs.readdirSync(library.binaries).sort()) {
      const match = BINARY.exec(file);
      if (match == null) {
        continue;
      }
      const [, name, platform, target, arch] = match;
      if (name in owners && owners[name] !== library.name) {
        throw new Error(`${owners[name]} and ${library.name} both link a native library named ${name}.`);
      }
      owners[name] = library.name;
      binaries.push({name, file, source: path.join(library.binaries, file), tag: featureTag(platform, target, arch)});
    }
  }
  return binaries;
}

function libraryNames(binaries) {
  return [...new Set(binaries.map(binary => binary.name))];
}

function settingValue(names) {
  return names.length === 0 ? null : `PackedStringArray(${names.map(name => JSON.stringify(name)).join(', ')})`;
}

// Godot exports the files listed under [dependencies] with the extension's own library.
function dependenciesSection(binaries) {
  const tags = [...new Set(binaries.map(binary => binary.tag))].sort();
  if (tags.length === 0) {
    return '';
  }
  const entry = tag =>
    `${tag} = {${binaries
      .filter(binary => binary.tag === tag)
      .map(binary => `"bin/${binary.file}": ""`)
      .join(', ')}}`;
  return '[dependencies]\n\n' + tags.map(entry).join('\n') + '\n';
}

function splitExtension(text) {
  const start = text.search(/^\[dependencies\]$/m);
  if (start === -1) {
    return {rest: text, dependencies: ''};
  }
  const next = text.slice(start + 1).search(/^\[/m);
  const end = next === -1 ? text.length : start + 1 + next;
  return {rest: text.slice(0, start) + text.slice(end), dependencies: text.slice(start, end)};
}

function listedFiles(dependencies) {
  return [...dependencies.matchAll(/"bin\/([^"]+)"/g)].map(match => match[1]);
}

function sameFile(a, b) {
  return fs.existsSync(b) && fs.readFileSync(a).equals(fs.readFileSync(b));
}

// Lists what differs from linking the libraries' binaries, without changing anything.
function staleNativeLibraries(godotRoot, libraries) {
  const binaries = nativeBinaries(libraries);
  const problems = binaries
    .filter(binary => !sameFile(binary.source, path.join(godotRoot, ADDON, 'bin', binary.file)))
    .map(binary => `res://addons/react_native/bin/${binary.file} differs from its native library`);
  const {dependencies} = splitExtension(fs.readFileSync(path.join(godotRoot, EXTENSION), 'utf8'));
  if (dependencies.trim() !== dependenciesSection(binaries).trim()) {
    problems.push("react_native.gdextension doesn't list the native libraries' binaries");
  }
  const setting = readProjectSettings(godotRoot)[SETTING];
  if ((setting == null ? null : String(setting)) !== settingValue(libraryNames(binaries))) {
    problems.push(`the ${SETTING} setting doesn't list the native libraries`);
  }
  return problems;
}

// Copies the libraries' binaries next to libreact_native, which loads them in the
// order the setting lists them, and lists them for export.
function linkNativeLibraries(godotRoot, libraries) {
  const binaries = nativeBinaries(libraries);
  const extension = path.join(godotRoot, EXTENSION);
  const {rest, dependencies} = splitExtension(fs.readFileSync(extension, 'utf8'));
  const linked = new Set(binaries.map(binary => binary.file));
  for (const file of listedFiles(dependencies).filter(file => !linked.has(file))) {
    fs.rmSync(path.join(godotRoot, ADDON, 'bin', file), {force: true});
  }
  for (const binary of binaries) {
    const destination = path.join(godotRoot, ADDON, 'bin', binary.file);
    // A running editor maps the old binary, which a rename leaves intact.
    if (!sameFile(binary.source, destination)) {
      fs.copyFileSync(binary.source, destination + '.tmp');
      fs.renameSync(destination + '.tmp', destination);
    }
  }
  const section = dependenciesSection(binaries);
  fs.writeFileSync(extension, rest.replace(/\n*$/, '\n') + (section ? '\n' + section : ''));
  setProjectSetting(godotRoot, SETTING, settingValue(libraryNames(binaries)));
}

module.exports = {linkNativeLibraries, staleNativeLibraries, usesExtension};

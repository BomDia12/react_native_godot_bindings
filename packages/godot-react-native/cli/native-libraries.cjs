'use strict';

const fs = require('fs');
const path = require('path');
const {readProjectSettings, setProjectSetting} = require('./project.cjs');

const ADDON = path.join('addons', 'react_native');
const EXTENSION = path.join(ADDON, 'react_native.gdextension');
const SETTING = 'react_native/native_libraries';
// lib<name>.<platform>.<target>.<arch>.<extension>, as ReactNativeLibrary names them. An
// xcframework, which is a folder, has no <arch>.
const BINARY = /^lib(\w+)\.(\w+)\.(editor|template_debug|template_release)(?:\.(\w+))?\.\w+$/;
// react_native_abi.h's RN_ABI_TAG, which React Native's binaries and ReactNativeLibrary's hold.
const ABI_TAG = /RN_ABI_ID=(\w+)/;

// Native libraries load only beside React Native's GDExtension.
function usesExtension(godotRoot) {
  return fs.existsSync(path.join(godotRoot, EXTENSION));
}

// Godot has no feature tag for a binary that holds every architecture.
function featureTag(platform, target, arch) {
  const tags = [platform, target.replace('template_', '')];
  return (arch == null || arch === 'universal' ? tags : [...tags, arch]).join('.');
}

function binariesIn(directory) {
  if (!fs.existsSync(directory)) {
    return [];
  }
  return fs
    .readdirSync(directory)
    .sort()
    .map(file => [file, BINARY.exec(file)])
    .filter(([, match]) => match != null)
    .map(([file, [, name, platform, target, arch]]) => ({name, file, source: path.join(directory, file), tag: featureTag(platform, target, arch)}));
}

// An xcframework's id names the slices it holds, which are built apart: each is a folder that
// holds the framework with the slice's binary.
function xcframeworkAbiId(directory) {
  const slices = fs.readdirSync(directory).sort().filter(slice => fs.statSync(path.join(directory, slice)).isDirectory());
  const name = path.basename(directory, '.xcframework');
  const ids = slices.map(slice => [slice, abiId(path.join(directory, slice, `${name}.framework`, name))]);
  return ids.some(([, id]) => id == null) ? null : ids.map(([slice, id]) => `${id} (${slice})`).join(', ');
}

function abiId(file) {
  if (fs.statSync(file).isDirectory()) {
    return xcframeworkAbiId(file);
  }
  return ABI_TAG.exec(fs.readFileSync(file).toString('latin1'))?.[1] ?? null;
}

// React Native's binaries in the project, by the feature tag that picks each one.
function reactNativeBinaries(godotRoot) {
  return Object.fromEntries(
    binariesIn(path.join(godotRoot, ADDON, 'bin'))
      .filter(binary => binary.name === 'react_native')
      .map(binary => [binary.tag, {...binary, abi: abiId(binary.source)}]),
  );
}

// What ReactNativeLibrary records beside the binaries it builds: the packages a library
// links against.
function metadataFile(library, name) {
  return path.join(library.binaries, `${name}.react_native.json`);
}

// The linked libraries each library's binaries link against, and what keeps them from loading.
function libraryDependencies(candidates, linked, names, errors) {
  const dependencies = new Map();
  for (const library of candidates.keys()) {
    const packages = new Set();
    for (const name of names(library)) {
      const file = metadataFile(library, name);
      if (!fs.existsSync(file)) {
        errors.push(`${library.name}'s lib${name} has no ${path.basename(file)} beside it in ${library.binaries}, so rebuild it with ReactNativeLibrary.`);
        continue;
      }
      for (const dependency of JSON.parse(fs.readFileSync(file, 'utf8')).dependencies) {
        if (linked.has(dependency)) {
          packages.add(linked.get(dependency));
        } else {
          errors.push(`${library.name}'s lib${name} links against ${dependency}, which this project doesn't link, so install ${dependency} here too.`);
        }
      }
    }
    dependencies.set(library, [...packages].filter(dependency => candidates.has(dependency)));
  }
  return dependencies;
}

// Puts each library after the libraries it depends on, and otherwise keeps their order.
function dependencyOrder(libraries, dependencies) {
  const ordered = [];
  const visiting = [];
  const visit = library => {
    if (ordered.includes(library)) {
      return;
    }
    if (visiting.includes(library)) {
      const cycle = [...visiting.slice(visiting.indexOf(library)), library].map(candidate => candidate.name);
      throw new Error(`The native libraries depend on each other in a cycle: ${cycle.join(' -> ')}.`);
    }
    visiting.push(library);
    for (const dependency of dependencies.get(library)) {
      if (dependency !== library) {
        visit(dependency);
      }
    }
    visiting.pop();
    ordered.push(library);
  };
  libraries.forEach(visit);
  return ordered;
}

// The binary of a library for one feature tag. When React Native's binary for the tag is
// installed, it is the build, ASan or not, whose ABI id matches React Native's.
function pickBinary(library, candidates, reactNative, errors) {
  if (reactNative == null) {
    return candidates[0];
  }
  const binary = candidates.find(candidate => abiId(candidate.source) === reactNative.abi);
  if (binary == null) {
    const {file, source} = candidates[0];
    const abi = abiId(source);
    const installed = `res://addons/react_native/bin/${reactNative.file}`;
    errors.push(
      abi == null
        ? `${library.name}'s ${file} has no React Native ABI id, so build it with ReactNativeLibrary against the SDK of ${installed}.`
        : `${library.name}'s ${file} was built for React Native ABI ${abi}, not ABI ${reactNative.abi} of ${installed}, so rebuild it against that React Native's SDK.`,
    );
  }
  return binary;
}

// The binaries of the linked libraries in loading order, each with the feature tag that picks
// it, and what keeps them from linking.
function nativeBinaries(godotRoot, libraries) {
  const errors = [];
  const reactNative = reactNativeBinaries(godotRoot);
  const candidates = new Map();
  for (const library of libraries.filter(candidate => candidate.binaries != null || candidate.module != null)) {
    if (library.binaries == null) {
      errors.push(`${library.name} has a native module but no binaries. Set binaries in its react-native.config.js.`);
    } else if (!fs.existsSync(library.binaries)) {
      errors.push(`${library.name} has no ${library.binaries}. Build its native library against React Native's extension SDK.`);
    } else {
      // ReactNativeLibrary writes ASan builds into asan/.
      candidates.set(library, [...binariesIn(library.binaries), ...binariesIn(path.join(library.binaries, 'asan'))]);
    }
  }
  const names = library => [...new Set(candidates.get(library).map(binary => binary.name))];
  const linked = new Map(libraries.filter(library => library.binaries != null).map(library => [library.name, library]));
  const ordered = dependencyOrder([...candidates.keys()], libraryDependencies(candidates, linked, names, errors));
  const binaries = [];
  const owners = {};
  for (const library of ordered) {
    if (names(library).length === 0) {
      errors.push(...Object.keys(reactNative).sort().map(tag => reactNative[tag]).map(binary => `${library.name} has no binary in ${library.binaries} for ${binary.tag}, where React Native loads ${binary.file}. Build it against React Native's extension SDK.`));
    }
    for (const name of names(library)) {
      if (name in owners && owners[name] !== library.name) {
        errors.push(`${owners[name]} and ${library.name} both link a native library named ${name}.`);
        continue;
      }
      owners[name] = library.name;
      const builds = candidates.get(library).filter(binary => binary.name === name);
      for (const tag of [...new Set([...builds.map(binary => binary.tag), ...Object.keys(reactNative)])].sort()) {
        const tagged = builds.filter(binary => binary.tag === tag);
        if (tagged.length === 0) {
          errors.push(`${library.name} has no lib${name} binary in ${library.binaries} for ${tag}, where React Native loads ${reactNative[tag].file}. Build it against React Native's extension SDK.`);
          continue;
        }
        const binary = pickBinary(library, tagged, reactNative[tag], errors);
        if (binary != null) {
          binaries.push({...binary, library: library.name});
        }
      }
    }
  }
  return {binaries, errors};
}

function libraryNames(binaries) {
  return [...new Set(binaries.map(binary => binary.name))];
}

function settingValue(names) {
  return names.length === 0 ? null : `PackedStringArray(${names.map(name => JSON.stringify(name)).join(', ')})`;
}

function splitSection(text, name) {
  const start = text.search(new RegExp(`^\\[${name}\\]$`, 'm'));
  if (start === -1) {
    return {rest: text, section: ''};
  }
  const next = text.slice(start + 1).search(/^\[/m);
  const end = next === -1 ? text.length : start + 1 + next;
  return {rest: text.slice(0, start) + text.slice(end), section: text.slice(start, end)};
}

function joinSections(...sections) {
  return sections
    .map(section => section.trim())
    .filter(section => section !== '')
    .join('\n\n') + '\n';
}

// The files listed for each feature tag, as [path, destination] pairs, and the lines that
// list none.
function parseDependencies(dependencies) {
  const tags = {};
  const others = [];
  for (const line of dependencies.split('\n').slice(1)) {
    const match = /^(\S+)\s*=\s*\{(.*)\}\s*$/.exec(line);
    if (match == null) {
      if (line.trim() !== '') {
        others.push(line);
      }
      continue;
    }
    tags[match[1]] = [...match[2].matchAll(/"([^"]*)"\s*:\s*"([^"]*)"/g)].map(entry => [entry[1], entry[2]]);
  }
  return {tags, others};
}

// Godot exports the files listed under [dependencies] with the extension's own library. The
// section keeps the entries autolinking didn't write.
function dependenciesSection(existing, binaries, owned) {
  const {tags, others} = parseDependencies(existing);
  for (const tag of Object.keys(tags)) {
    tags[tag] = tags[tag].filter(([file]) => !owned.has(file));
  }
  for (const binary of binaries) {
    (tags[binary.tag] ??= []).push([`bin/${binary.file}`, '']);
  }
  return formatDependencies({tags, others});
}

function formatDependencies({tags, others}) {
  const lines = Object.keys(tags)
    .sort()
    .filter(tag => tags[tag].length > 0)
    .map(tag => `${tag} = {${tags[tag].map(([file, destination]) => `${JSON.stringify(file)}: ${JSON.stringify(destination)}`).join(', ')}}`);
  return lines.length + others.length === 0 ? '' : '[dependencies]\n\n' + [...others, ...lines].join('\n') + '\n';
}

// The libraries of a react_native.gdextension, as [feature tag, line] pairs.
function libraryLines(text) {
  return [...splitSection(text, 'libraries').section.matchAll(/^([\w.]+)\s*=.*$/gm)].map(([line, tag]) => [tag, line]);
}

// Merges the react_native.gdextension files of one React Native version: the libraries and
// dependencies of them all, with the last one's configuration.
function mergeExtensions(texts) {
  const libraries = Object.fromEntries(texts.flatMap(libraryLines));
  const merged = {tags: {}, others: []};
  for (const {tags, others} of texts.map(text => parseDependencies(splitSection(text, 'dependencies').section))) {
    merged.others.push(...others);
    for (const [tag, files] of Object.entries(tags)) {
      merged.tags[tag] = Object.entries({...Object.fromEntries(merged.tags[tag] ?? []), ...Object.fromEntries(files)});
    }
  }
  const configuration = splitSection(splitSection(texts.at(-1), 'dependencies').rest, 'libraries').rest;
  return joinSections(configuration, ['[libraries]', '', ...Object.values(libraries)].join('\n'), formatDependencies(merged));
}

function filesIn(directory) {
  return fs.readdirSync(directory, {recursive: true}).sort().filter(file => fs.statSync(path.join(directory, file)).isFile());
}

// Compares two files, or two folders by the files they hold.
function sameFile(a, b) {
  if (!fs.existsSync(b) || fs.statSync(a).isDirectory() !== fs.statSync(b).isDirectory()) {
    return false;
  }
  if (!fs.statSync(a).isDirectory()) {
    return fs.readFileSync(a).equals(fs.readFileSync(b));
  }
  const files = filesIn(a);
  return files.join('\n') === filesIn(b).join('\n') && files.every(file => sameFile(path.join(a, file), path.join(b, file)));
}

const ASIDE = '.old';

// Windows can't replace or delete a binary that a running editor loaded, but it
// can rename it. It stays aside until an install or a link finds it unused, beside
// those of earlier updates that the editor still has loaded.
function moveAside(file) {
  let aside = file + ASIDE;
  for (let count = 2; fs.existsSync(aside); ++count) {
    aside = `${file}.${count}${ASIDE}`;
  }
  fs.renameSync(file, aside);
  removeUnused(aside);
}

function removeUnused(file) {
  try {
    fs.rmSync(file, {recursive: true, force: true});
  } catch (error) {
    if (error.code !== 'EPERM') {
      throw error;
    }
  }
}

function removeAsides(godotRoot) {
  const bin = path.join(godotRoot, ADDON, 'bin');
  const files = fs.existsSync(bin) ? fs.readdirSync(bin) : [];
  files.filter(file => file.endsWith(ASIDE)).forEach(file => removeUnused(path.join(bin, file)));
}

// A running editor maps the old binary, which a rename leaves intact.
function replaceFile(source, destination) {
  if (!sameFile(source, destination)) {
    fs.mkdirSync(path.dirname(destination), {recursive: true});
    fs.rmSync(destination + '.tmp', {recursive: true, force: true});
    fs.cpSync(source, destination + '.tmp', {recursive: true, dereference: true});
    if (fs.statSync(source).isDirectory()) {
      fs.rmSync(destination, {recursive: true, force: true}); // A rename replaces no folder.
    }
    try {
      fs.renameSync(destination + '.tmp', destination);
    } catch (error) {
      if (error.code !== 'EPERM') {
        throw error;
      }
      moveAside(destination);
      fs.renameSync(destination + '.tmp', destination);
    }
  }
}

function binaryOwners(binaries) {
  return Object.fromEntries(binaries.map(binary => [binary.file, binary.library]));
}

function ownedFiles(binaries, locked) {
  return new Set([...binaries.map(binary => binary.file), ...Object.keys(locked)].map(file => `bin/${file}`));
}

// Lists what differs from linking the libraries' binaries, without changing anything.
// locked maps the binaries autolinking linked before to their libraries.
function staleNativeLibraries(godotRoot, libraries, locked, lockFile) {
  const {binaries, errors} = nativeBinaries(godotRoot, libraries);
  const bin = path.join(godotRoot, ADDON, 'bin');
  const problems = [...errors];
  problems.push(...binaries.filter(binary => !sameFile(binary.source, path.join(bin, binary.file))).map(binary => `res://addons/react_native/bin/${binary.file} differs from its native library`));
  const current = binaryOwners(binaries);
  if (JSON.stringify(locked) !== JSON.stringify(current)) {
    problems.push(`${lockFile} doesn't record the linked native library binaries`);
  }
  problems.push(
    ...Object.keys(locked)
      .filter(file => !(file in current) && fs.existsSync(path.join(bin, file)))
      .map(file => `res://addons/react_native/bin/${file} belongs to a library that is no longer installed`),
  );
  const {section: dependencies} = splitSection(fs.readFileSync(path.join(godotRoot, EXTENSION), 'utf8'), 'dependencies');
  if (dependencies.trim() !== dependenciesSection(dependencies, binaries, ownedFiles(binaries, locked)).trim()) {
    problems.push("react_native.gdextension doesn't list the native libraries' binaries");
  }
  const setting = readProjectSettings(godotRoot)[SETTING];
  if ((setting == null ? null : String(setting)) !== settingValue(libraryNames(binaries))) {
    problems.push(`the ${SETTING} setting doesn't list the native libraries`);
  }
  return problems;
}

// Copies the libraries' binaries next to libreact_native, which loads them in the order the
// setting lists them, lists them for export, and removes the locked ones no library links
// anymore. Returns the binaries it linked, with their libraries, for the lock file.
function linkNativeLibraries(godotRoot, libraries, locked) {
  const {binaries, errors} = nativeBinaries(godotRoot, libraries);
  if (errors.length > 0) {
    throw new Error(errors.join('\n'));
  }
  removeAsides(godotRoot);
  const current = binaryOwners(binaries);
  const bin = path.join(godotRoot, ADDON, 'bin');
  for (const file of Object.keys(locked).filter(file => !(file in current) && fs.existsSync(path.join(bin, file)))) {
    moveAside(path.join(bin, file));
  }
  for (const binary of binaries) {
    replaceFile(binary.source, path.join(bin, binary.file));
  }
  const extension = path.join(godotRoot, EXTENSION);
  const {rest, section} = splitSection(fs.readFileSync(extension, 'utf8'), 'dependencies');
  fs.writeFileSync(extension, joinSections(rest, dependenciesSection(section, binaries, ownedFiles(binaries, locked))));
  setProjectSetting(godotRoot, SETTING, settingValue(libraryNames(binaries)));
  return current;
}

module.exports = {ADDON, EXTENSION, libraryLines, linkNativeLibraries, mergeExtensions, removeAsides, replaceFile, staleNativeLibraries, usesExtension};

#!/usr/bin/env node
'use strict';

// Adds React Native to a Godot project: the JS project from the template, the
// Project Settings it needs, a first scene, React Native's addon and the
// official editor. In a project that has React Native, it installs the addon
// of the project's version and of the targets it is asked for.
const fs = require('fs');
const path = require('path');
const {execSync} = require('child_process');
const {parseArgs} = require('util');
const {PACKAGE_VERSION, installReleasedAddons, packageRelease, releaseName} = require('./addon.cjs');
const editor = require('./editor.cjs');
const {addProjectSettings, findGodotRoot, ignoreNodeModules, readProjectSettings, resPath} = require('./project.cjs');

const PACKAGE_ROOT = path.join(__dirname, '..');
const TEMPLATE_ROOT = path.join(__dirname, 'template');
const RENAMED_TEMPLATE_FILES = {'_package.json': 'package.json', '_gitignore': '.gitignore'};

function packageName(directory) {
  const name = path.basename(directory).toLowerCase().replace(/[^a-z0-9._-]+/g, '-').replace(/^[._-]+/, '');
  return name || 'godot-game';
}

function templateFiles() {
  return fs
    .readdirSync(TEMPLATE_ROOT, {recursive: true})
    .filter(file => file !== 'Main.tscn' && fs.statSync(path.join(TEMPLATE_ROOT, file)).isFile());
}

function refuseConflicts(jsRoot) {
  const conflicts = templateFiles()
    .map(file => path.join(jsRoot, RENAMED_TEMPLATE_FILES[file] ?? file))
    .filter(file => fs.existsSync(file));
  if (conflicts.length > 0) {
    throw new Error('These files already exist; move them away and run again:\n' + conflicts.join('\n'));
  }
}

function writeTemplate(jsRoot, values) {
  refuseConflicts(jsRoot);
  fs.mkdirSync(jsRoot, {recursive: true});
  for (const file of templateFiles()) {
    const content = fs.readFileSync(path.join(TEMPLATE_ROOT, file), 'utf8').replace(/\{\{(\w+)\}\}/g, (_match, key) => values[key]);
    const destination = path.join(jsRoot, RENAMED_TEMPLATE_FILES[file] ?? file);
    fs.mkdirSync(path.dirname(destination), {recursive: true});
    fs.writeFileSync(destination, content);
  }
}

function addMainScene(godotRoot) {
  if (readProjectSettings(godotRoot)['application/run/main_scene'] != null) {
    return;
  }
  const scene = path.join(godotRoot, 'Main.tscn');
  if (fs.existsSync(scene)) {
    console.warn('Main.tscn exists but is not the main scene; add a ReactNativeRootView to a scene yourself.');
    return;
  }
  fs.copyFileSync(path.join(TEMPLATE_ROOT, 'Main.tscn'), scene);
  addProjectSettings(godotRoot, {'application/run/main_scene': 'res://Main.tscn'});
}

function dependsOnReactNative(jsRoot) {
  const manifest = path.join(jsRoot, 'package.json');
  return fs.existsSync(manifest) && 'godot-react-native' in (JSON.parse(fs.readFileSync(manifest, 'utf8')).dependencies ?? {});
}

function createProject(godotRoot, jsRoot, dependency) {
  refuseConflicts(jsRoot);
  const projectFile = path.join(godotRoot, 'project.godot');
  if (!fs.existsSync(projectFile)) {
    fs.mkdirSync(godotRoot, {recursive: true});
    fs.writeFileSync(projectFile, `config_version=5\n\n[application]\n\nconfig/name=${JSON.stringify(path.basename(godotRoot))}\n`);
  }
  const manifest = JSON.parse(fs.readFileSync(path.join(PACKAGE_ROOT, 'package.json'), 'utf8'));
  const root = 'res://' + path.relative(godotRoot, jsRoot).replaceAll(path.sep, '/') + '/';
  addProjectSettings(godotRoot, {
    'react_native/project/root': root,
    'react_native/bundle/path': root + 'dist/index.bundle.js',
    'react_native/dev_server/enabled': true,
    'react_native/dev_server/entry': 'index',
  });
  addMainScene(godotRoot);
  // Last, because a project whose package.json names this package counts as created.
  writeTemplate(jsRoot, {
    contracts: root + 'contracts',
    name: packageName(godotRoot),
    react: manifest.peerDependencies.react,
    reactNative: manifest.peerDependencies['react-native'],
    reactNativeGodot: dependency,
    typesReact: manifest.devDependencies['@types/react'],
    typescript: manifest.devDependencies.typescript,
  });
}

const OTHER_LOCK_FILES = {'yarn.lock': 'yarn', 'pnpm-lock.yaml': 'pnpm', 'bun.lock': 'bun', 'bun.lockb': 'bun'};

// Finishes an install that npm didn't. npm writes its record of node_modules
// once every package is in place.
function installPackages(jsRoot) {
  const installed = path.join(jsRoot, 'node_modules', 'godot-react-native');
  const manifest = path.join(installed, 'package.json');
  const otherLockFile = Object.keys(OTHER_LOCK_FILES).find(file => fs.existsSync(path.join(jsRoot, file)));
  if (otherLockFile == null && !(fs.existsSync(manifest) && fs.existsSync(path.join(jsRoot, 'node_modules', '.package-lock.json')))) {
    execSync('npm install', {cwd: jsRoot, stdio: 'inherit'});
  } else if (!fs.existsSync(manifest)) {
    throw new Error(`Run ${OTHER_LOCK_FILES[otherLockFile]} install in ${jsRoot} first.`);
  }
  ignoreNodeModules(jsRoot);
  const release = releaseName(JSON.parse(fs.readFileSync(manifest, 'utf8')).version, editor.readPlatform(installed)?.build);
  if (release !== packageRelease()) {
    throw new Error(`${jsRoot} uses godot-react-native ${release}, but this is ${packageRelease()}. Run npx godot-react-native from ${jsRoot}.`);
  }
}

async function main(args) {
  const {values: options} = parseArgs({
    args,
    options: {
      path: {type: 'string'},
      root: {type: 'string', default: 'react_native'},
      godot: {type: 'string'},
      targets: {type: 'string', default: ''},
      package: {type: 'string'},
      addon: {type: 'string'},
    },
  });
  const platform = editor.readPlatform();
  if (platform == null) {
    throw new Error('This godot-react-native was not packed for a release, so it has no addon to install. Pack it with scripts/package_npm.sh.');
  }
  const godotRoot = path.resolve(options.path ?? findGodotRoot('.') ?? '.');
  const configuredRoot = fs.existsSync(path.join(godotRoot, 'project.godot')) ? readProjectSettings(godotRoot)['react_native/project/root'] : null;
  const jsRoot = path.resolve(configuredRoot ? resPath(godotRoot, configuredRoot) : path.join(godotRoot, options.root));
  if (!dependsOnReactNative(jsRoot)) {
    const localPackage = options.package && 'file:' + path.relative(jsRoot, path.resolve(options.package)).replaceAll(path.sep, '/');
    createProject(godotRoot, jsRoot, localPackage ?? platform.package ?? PACKAGE_VERSION);
  }
  installPackages(jsRoot);
  await installReleasedAddons(godotRoot, {targets: options.targets.split(',').filter(Boolean), archives: options.addon && path.resolve(options.addon)});
  const editorPath = await editor.resolveEditor({godot: options.godot});
  console.info(`
React Native is ready in ${jsRoot}.
Godot editor: ${editorPath}

From ${jsRoot}:
  npx react-native run-godot           run the game
  npx react-native run-godot --editor  open the Godot editor
`);
}

if (require.main === module) {
  main(process.argv.slice(2)).catch(error => {
    console.error(error.message);
    process.exitCode = 1;
  });
}

module.exports = {addMainScene, main, packageName, writeTemplate};

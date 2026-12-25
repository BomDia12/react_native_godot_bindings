'use strict';

const test = require('node:test');
const assert = require('node:assert/strict');
const crypto = require('node:crypto');
const fs = require('node:fs');
const http = require('node:http');
const os = require('node:os');
const path = require('node:path');
const {spawnSync} = require('node:child_process');
const {autolink, dependencyConfig} = require('../cli/autolink.cjs');
const {buildBundle, findEntry, segmentConfig, segmentPath} = require('../cli/build.cjs');
const editorModule = require('../cli/editor.cjs');
const {downloadEditor, hostPlatform, resolveEditor} = editorModule;
const {PACKAGE_VERSION, installAddons, installReleasedAddons, requireMatchingAddon} = require('../cli/addon.cjs');
const {addMainScene, main: init, packageName, writeTemplate} = require('../cli/init.cjs');
const {addProjectSettings, ignoreNodeModules, loadGodotProject, readProjectSettings} = require('../cli/project.cjs');
const {commands} = require('../cli/index.cjs');
const {importProject, isMetroRunning, runEditor} = require('../cli/run.cjs');
const {download} = require('../cli/download.cjs');
const {installTemplates} = require('../cli/templates.cjs');

function godotProject(settings) {
  const root = fs.mkdtempSync(path.join(os.tmpdir(), 'rn-godot-cli-'));
  fs.writeFileSync(path.join(root, 'project.godot'), settings);
  return root;
}

test('project settings are read from project.godot with Godot defaults', () => {
  const root = godotProject('config_version=5\n\n[react_native]\n\nproject/root="res://ui"\ndev_server/enabled=true\ndev_server/port=9000\n');
  const project = loadGodotProject(path.join(root, 'ui', 'components'));
  assert.equal(project.godotRoot, root);
  assert.equal(project.jsRoot, path.join(root, 'ui'));
  assert.equal(project.bundlePath, path.join(root, 'dist', 'godot.bundle.js'));
  assert.equal(project.entry, 'index');
  assert.deepEqual(project.devServer, {enabled: true, host: 'localhost', port: 9000});
  assert.equal(loadGodotProject(os.tmpdir()), null);
});

test('adding settings keeps existing values and other lines', () => {
  const root = godotProject('; comment\nconfig_version=5\n\n[application]\n\nconfig/name="Game"\n\n[react_native]\n\ndev_server/enabled=false\n\n[rendering]\n\nx=1\n');
  addProjectSettings(root, {
    'react_native/dev_server/enabled': true,
    'react_native/project/root': 'res://react_native/',
    'application/run/main_scene': 'res://Main.tscn',
    'display/window/size/viewport_width': 800,
  });
  const text = fs.readFileSync(path.join(root, 'project.godot'), 'utf8');
  assert.match(text, /^; comment\n/);
  assert.match(text, /\[react_native\]\n\ndev_server\/enabled=false\nproject\/root="res:\/\/react_native\/"\n\n\[rendering\]/);
  assert.match(text, /config\/name="Game"\nrun\/main_scene="res:\/\/Main.tscn"\n/);
  assert.match(text, /\[display\]\n\nwindow\/size\/viewport_width=800\n$/);
  assert.equal(readProjectSettings(root)['react_native/dev_server/enabled'], false);
});

test('project settings are read and added in a project.godot with Windows line endings', () => {
  const root = godotProject('config_version=5\r\n\r\n[react_native]\r\n\r\nproject/root="res://ui"\r\n');
  addProjectSettings(root, {'react_native/project/root': 'res://react_native/', 'react_native/dev_server/port': 9000});
  const project = loadGodotProject(root);
  assert.equal(project.jsRoot, path.join(root, 'ui'));
  assert.equal(project.devServer.port, 9000);
  assert.equal(fs.readFileSync(path.join(root, 'project.godot'), 'utf8'), 'config_version=5\n\n[react_native]\n\nproject/root="res://ui"\ndev_server/port=9000\n');
});

test('strings in project.godot can hold any character and span lines', () => {
  const root = godotProject('; "\n[application]\n\nconfig/description="A\ttab, a \\"quote\\", a \\\\ and\n[display]\nname=\"not a setting\\"\n"\nconfig/name="\\u00e9\\t\\U01F600"\n\n[react_native]\n\nbundle/segments=PackedStringArray("a\tb", "c")\n'.replace('name="not', 'name=\\"not'));
  addProjectSettings(root, {'application/run/main_scene': 'res://Main.tscn', 'display/x': 1});
  assert.deepEqual(readProjectSettings(root), {
    'application/config/description': 'A\ttab, a "quote", a \\ and\n[display]\nname="not a setting"\n',
    'application/config/name': 'é\t😀',
    'application/run/main_scene': 'res://Main.tscn',
    'react_native/bundle/segments': 'PackedStringArray("a\tb", "c")',
    'display/x': 1,
  });
  assert.deepEqual(loadGodotProject(root).segments, ['a\tb', 'c']);
});

test('entries resolve with or without their extension', () => {
  const root = fs.mkdtempSync(path.join(os.tmpdir(), 'rn-godot-entry-'));
  fs.writeFileSync(path.join(root, 'index.tsx'), '');
  fs.writeFileSync(path.join(root, 'godot.entry.js'), '');
  assert.equal(findEntry(root, 'index'), 'index.tsx');
  assert.equal(findEntry(root, 'godot.entry'), 'godot.entry.js');
  assert.equal(findEntry(root, 'godot.entry.js'), 'godot.entry.js');
  assert.throws(() => findEntry(root, 'missing'), /No entry file/);
});

test('the template refuses to overwrite files and fills its placeholders', () => {
  const root = fs.mkdtempSync(path.join(os.tmpdir(), 'rn-godot-template-'));
  const values = {contracts: 'res://react_native/contracts', name: 'game', react: '1', reactNative: '2', reactNativeGodot: '1.2.3', typesReact: '3', typescript: '4'};
  writeTemplate(root, values);
  const manifest = JSON.parse(fs.readFileSync(path.join(root, 'package.json'), 'utf8'));
  assert.equal(manifest.dependencies['godot-react-native'], '1.2.3');
  assert.ok(fs.existsSync(path.join(root, '.gitignore')));
  assert.match(fs.readFileSync(path.join(root, 'godot', 'registry.ts'), 'utf8'), /contracts in res:\/\/react_native\/contracts\. Do not edit/);
  assert.ok(!fs.existsSync(path.join(root, 'Main.tscn')));
  assert.throws(() => writeTemplate(root, values), /already exist/);
  assert.equal(packageName('/games/My Game!'), 'my-game-');
});

test('a main scene is added only when the project has none', () => {
  const root = godotProject('config_version=5\n');
  addMainScene(root);
  assert.equal(readProjectSettings(root)['application/run/main_scene'], 'res://Main.tscn');
  assert.match(fs.readFileSync(path.join(root, 'Main.tscn'), 'utf8'), /type="ReactNativeRootView"/);
  const configured = godotProject('[application]\n\nrun/main_scene="res://Game.tscn"\n');
  addMainScene(configured);
  assert.ok(!fs.existsSync(path.join(configured, 'Main.tscn')));
});

test('node_modules is hidden from Godot once it exists', () => {
  const root = fs.mkdtempSync(path.join(os.tmpdir(), 'rn-godot-ignore-'));
  ignoreNodeModules(root);
  assert.ok(!fs.existsSync(path.join(root, 'node_modules')));
  fs.mkdirSync(path.join(root, 'node_modules'));
  ignoreNodeModules(root);
  assert.ok(fs.existsSync(path.join(root, 'node_modules', '.gdignore')));
});

test('an explicit editor takes precedence and must exist', async () => {
  const editor = path.join(fs.mkdtempSync(path.join(os.tmpdir(), 'rn-godot-editor-')), 'godot');
  fs.writeFileSync(editor, '');
  assert.equal(await resolveEditor({godot: editor}), editor);
  await assert.rejects(resolveEditor({godot: editor + '-missing'}), /not found/);
});

function withoutEditorVariable(t) {
  const editorVariable = process.env.GODOT_EDITOR;
  delete process.env.GODOT_EDITOR;
  t.after(() => editorVariable != null && (process.env.GODOT_EDITOR = editorVariable));
}

const EXTENSION_CONFIG = '[configuration]\n\nentry_symbol = "react_native_library_init"\n\n[libraries]\n\nlinux.editor.x86_64 = "bin/libreact_native.linux.editor.x86_64.so"\n';

function installExtension(root) {
  fs.mkdirSync(path.join(root, 'addons', 'react_native', 'bin'), {recursive: true});
  fs.writeFileSync(path.join(root, 'addons', 'react_native', 'react_native.gdextension'), EXTENSION_CONFIG);
}

// A stand-in for a binary that ReactNativeLibrary or the extension build wrote, which holds
// its ABI id as react_native_abi.h's RN_ABI_TAG.
function writeBinary(file, abi) {
  fs.mkdirSync(path.dirname(file), {recursive: true});
  fs.writeFileSync(file, `${path.basename(file)}\0${abi == null ? '' : `RN_ABI_ID=${abi}\0`}`);
}

function serve(t, body) {
  return new Promise(resolve => {
    const server = http.createServer((_request, response) => {
      server.requests += 1;
      response.end(body);
    });
    server.requests = 0;
    t.after(() => server.close());
    t.after(() => server.closeAllConnections());
    t.mock.method(console, 'info', () => {});
    server.listen(0, '127.0.0.1', () => resolve(server));
  });
}

function useDirectory(t, variable) {
  const directory = fs.mkdtempSync(path.join(os.tmpdir(), 'rn-godot-home-'));
  const previous = process.env[variable];
  process.env[variable] = directory;
  t.after(() => (previous == null ? delete process.env[variable] : (process.env[variable] = previous)));
  return directory;
}

function sha512(contents) {
  return crypto.createHash('sha512').update(contents).digest('hex');
}

function zipArchive(files) {
  const root = fs.mkdtempSync(path.join(os.tmpdir(), 'rn-godot-archive-'));
  for (const [name, contents] of Object.entries(files)) {
    fs.mkdirSync(path.dirname(path.join(root, 'files', name)), {recursive: true});
    fs.writeFileSync(path.join(root, 'files', name), contents);
  }
  const archive = path.join(root, 'archive.zip');
  const entries = fs.readdirSync(path.join(root, 'files')).map(name => path.join(root, 'files', name));
  assert.equal(spawnSync('python3', ['-m', 'zipfile', '-c', archive, ...entries]).status, 0);
  return archive;
}

test('the official editor is downloaded once and checked against the package', {skip: process.platform !== 'linux'}, async t => {
  const archive = fs.readFileSync(zipArchive({'Godot_v4.7.2-stable_linux.x86_64': 'editor'}));
  const server = await serve(t, archive);
  const cache = useDirectory(t, 'XDG_CACHE_HOME');
  const release = {url: `http://127.0.0.1:${server.address().port}/editor.zip`, sha512: sha512(archive)};
  const platform = {godot: '4.7.2', editors: {[hostPlatform()]: release}};
  await assert.rejects(downloadEditor({...platform, editors: {[hostPlatform()]: {...release, sha512: sha512('another build')}}}), /isn't the file this godot-react-native was released with/);
  const editor = await downloadEditor(platform);
  assert.equal(editor, path.join(cache, 'godot-react-native', 'godot-4.7.2', 'Godot_v4.7.2-stable_linux.x86_64'));
  assert.ok(fs.statSync(editor).mode & 0o100);
  assert.equal(await downloadEditor(platform), editor);
  assert.equal(server.requests, 2);
  await assert.rejects(downloadEditor({...platform, editors: {}}), /doesn't support Godot editors on/);
});

test('export templates install from a file into the folder of their version', {skip: process.platform !== 'linux'}, async t => {
  const root = path.join(useDirectory(t, 'XDG_DATA_HOME'), 'godot', 'export_templates');
  fs.mkdirSync(path.join(root, '4.7.2.stable'), {recursive: true});
  fs.writeFileSync(path.join(root, '4.7.2.stable', 'stale'), '');
  const file = zipArchive({'templates/version.txt': '4.7.2.stable\n', 'templates/linux_debug.x86_64': 'debug'});
  assert.equal(await installTemplates({file}), path.join(root, '4.7.2.stable'));
  assert.deepEqual(fs.readdirSync(root), ['4.7.2.stable']);
  assert.deepEqual(fs.readdirSync(path.join(root, '4.7.2.stable')).sort(), ['linux_debug.x86_64', 'version.txt']);

  await assert.rejects(installTemplates({file: zipArchive({'templates/linux_debug.x86_64': 'debug'})}), /has no templates\/version\.txt/);
  assert.deepEqual(fs.readdirSync(root), ['4.7.2.stable']);
});

test('the official export templates are downloaded once and checked against the package', {skip: process.platform !== 'linux'}, async t => {
  const root = path.join(useDirectory(t, 'XDG_DATA_HOME'), 'godot', 'export_templates');
  const archive = fs.readFileSync(zipArchive({'templates/version.txt': '4.7.2.stable'}));
  const server = await serve(t, archive);
  const platform = {godot: '4.7.2', templates: {url: `http://127.0.0.1:${server.address().port}/templates.tpz`, sha512: sha512('another build')}};
  t.mock.method(editorModule, 'readPlatform', () => platform);
  await assert.rejects(installTemplates(), /isn't the file this godot-react-native was released with/);
  assert.deepEqual(fs.readdirSync(root), []);
  platform.templates.sha512 = sha512(archive);
  assert.equal(await installTemplates(), path.join(root, '4.7.2.stable'));
  assert.equal(await installTemplates(), path.join(root, '4.7.2.stable'));
  assert.equal(server.requests, 2);
});

function addonExtension(target, version, build) {
  return `[configuration]\nversion = "${version}"\n${build == null ? '' : `build = "${build}"\n`}entry_symbol = "react_native_library_init"\n\n[libraries]\n\n${target}.debug = "bin/libreact_native.${target}.so"\n\n[dependencies]\n\n${target}.debug = {"bin/libruntime.${target}.so": ""}\n`;
}

// Writes the archives of a release and returns their directory.
function releasedAddons(t, targets, version = PACKAGE_VERSION, build) {
  const directory = fs.mkdtempSync(path.join(os.tmpdir(), 'rn-godot-release-'));
  const addon = {};
  for (const target of targets) {
    const name = `react_native-${target}.zip`;
    fs.renameSync(
      zipArchive({
        'addons/react_native/react_native.gdextension': addonExtension(target, version, build),
        [`addons/react_native/bin/libreact_native.${target}.so`]: `${target} ${build ?? version}`,
        'addons/react_native/LICENSE': 'MIT',
      }),
      path.join(directory, name),
    );
    addon[target] = {url: `http://127.0.0.1:1/${name}`, sha512: ''};
  }
  t.mock.method(editorModule, 'readPlatform', () => ({addon, build}));
  return directory;
}

test("targets are added beside the project's installed targets and native libraries", {skip: process.platform !== 'linux'}, async t => {
  const root = godotProject('config_version=5\n');
  const archives = releasedAddons(t, ['linux', 'android']);
  const addon = file => fs.readFileSync(path.join(root, 'addons', 'react_native', file), 'utf8');
  await installReleasedAddons(root, {archives});
  assert.equal(addon('react_native.gdextension'), addonExtension('linux', PACKAGE_VERSION));
  assert.equal(addon('LICENSE'), 'MIT');
  assert.equal(fs.readFileSync(path.join(root, '.godot', 'extension_list.cfg'), 'utf8'), 'res://addons/react_native/react_native.gdextension\n');

  const linked = addon('react_native.gdextension').replace('.so": ""}', '.so": "", "bin/librn_meter.so": ""}');
  fs.writeFileSync(path.join(root, 'addons', 'react_native', 'react_native.gdextension'), linked);
  await installReleasedAddons(root, {targets: ['android'], archives});
  assert.equal(
    addon('react_native.gdextension'),
    `[configuration]\nversion = "${PACKAGE_VERSION}"\nentry_symbol = "react_native_library_init"\n\n[libraries]\n\nlinux.debug = "bin/libreact_native.linux.so"\nandroid.debug = "bin/libreact_native.android.so"\n\n` +
      '[dependencies]\n\nandroid.debug = {"bin/libruntime.android.so": ""}\nlinux.debug = {"bin/libruntime.linux.so": "", "bin/librn_meter.so": ""}\n',
  );
  await assert.rejects(installReleasedAddons(root, {targets: ['web'], archives}), /has no addon for web\. It has linux, android\./);
  // An up-to-date project downloads nothing, or the unreachable release would fail.
  await installReleasedAddons(root);
});

// Fails as Windows does for files that a running program loaded: they can be
// renamed, but not replaced or deleted.
function loadBinaries(t, loaded) {
  const refuse = file => {
    if (loaded.has(file)) {
      throw Object.assign(new Error(`EPERM: operation not permitted, '${file}'`), {code: 'EPERM'});
    }
  };
  const {renameSync, rmSync} = fs;
  t.mock.method(fs, 'renameSync', (source, destination) => {
    refuse(destination);
    renameSync(source, destination);
    if (loaded.delete(source)) {
      loaded.add(destination);
    }
  });
  t.mock.method(fs, 'rmSync', (file, options) => {
    refuse(file);
    rmSync(file, options);
  });
}

test('an addon is updated while an editor on Windows has it loaded', {skip: process.platform !== 'linux'}, async t => {
  const root = godotProject('config_version=5\n');
  await installReleasedAddons(root, {archives: releasedAddons(t, ['linux'])});
  const bin = path.join(root, 'addons', 'react_native', 'bin');
  const binary = path.join(bin, 'libreact_native.linux.so');
  fs.writeFileSync(binary, 'the loaded one');
  const loaded = new Set([binary]);
  loadBinaries(t, loaded);
  await installReleasedAddons(root, {archives: releasedAddons(t, ['linux'])});
  assert.equal(fs.readFileSync(binary, 'utf8'), `linux ${PACKAGE_VERSION}`);
  assert.equal(fs.readFileSync(binary + '.old', 'utf8'), 'the loaded one');
  // The editor still has the first one loaded when the next update comes.
  loaded.add(binary);
  fs.writeFileSync(binary, 'the second one');
  await installReleasedAddons(root, {archives: releasedAddons(t, ['linux'])});
  assert.equal(fs.readFileSync(binary, 'utf8'), `linux ${PACKAGE_VERSION}`);
  assert.deepEqual(fs.readdirSync(bin).map(file => fs.readFileSync(path.join(bin, file), 'utf8')).sort(), [`linux ${PACKAGE_VERSION}`, 'the loaded one', 'the second one']);
  loaded.clear();
  await installReleasedAddons(root, {archives: releasedAddons(t, ['linux'])});
  assert.deepEqual(fs.readdirSync(bin), ['libreact_native.linux.so']);
});

test('an addon and a godot-react-native of different versions are refused', {skip: process.platform !== 'linux'}, async t => {
  const root = godotProject('config_version=5\n');
  await assert.rejects(installReleasedAddons(root, {archives: releasedAddons(t, ['linux'], '0.0.1')}), new RegExp(`addon to install is version 0\\.0\\.1, but godot-react-native is version ${PACKAGE_VERSION}`));
  assert.ok(!fs.existsSync(path.join(root, 'addons')));

  const archives = releasedAddons(t, ['linux', 'android']);
  await installReleasedAddons(root, {targets: ['android'], archives});
  requireMatchingAddon(root);
  const extension = path.join(root, 'addons', 'react_native', 'react_native.gdextension');
  fs.writeFileSync(extension, fs.readFileSync(extension, 'utf8').replace(PACKAGE_VERSION, '0.0.1'));
  assert.throws(() => requireMatchingAddon(root), /res:\/\/addons\/react_native is version 0\.0\.1, but godot-react-native is/);
  // Updating replaces every target the project has.
  fs.writeFileSync(path.join(root, 'addons', 'react_native', 'bin', 'libreact_native.android.so'), 'android 0.0.1');
  await installReleasedAddons(root, {archives});
  requireMatchingAddon(root);
  assert.equal(fs.readFileSync(path.join(root, 'addons', 'react_native', 'bin', 'libreact_native.android.so'), 'utf8'), `android ${PACKAGE_VERSION}`);
});

// main publishes builds of one version until it is released.
test("another build of a version replaces an earlier one's addon", {skip: process.platform !== 'linux'}, async t => {
  const library = root => fs.readFileSync(path.join(root, 'addons', 'react_native', 'bin', 'libreact_native.linux.so'), 'utf8');
  for (const earlier of [undefined, 'aaaaaaaaaaaa']) {
    const root = godotProject('config_version=5\n');
    await installReleasedAddons(root, {targets: ['android'], archives: releasedAddons(t, ['linux', 'android'], PACKAGE_VERSION, earlier)});
    requireMatchingAddon(root);

    const release = releasedAddons(t, ['linux', 'android'], PACKAGE_VERSION, 'bbbbbbbbbbbb');
    assert.throws(() => requireMatchingAddon(root), new RegExp(`but godot-react-native is version ${PACKAGE_VERSION} \\(build bbbbbbbbbbbb\\)`));
    const {addon} = editorModule.readPlatform();
    for (const target of Object.keys(addon)) {
      const archive = fs.readFileSync(path.join(release, `react_native-${target}.zip`));
      const server = await serve(t, archive);
      addon[target] = {url: `http://127.0.0.1:${server.address().port}/react_native-${target}.zip`, sha512: sha512(archive)};
    }
    t.mock.method(editorModule, 'readPlatform', () => ({addon, build: 'bbbbbbbbbbbb'}));
    await installReleasedAddons(root);
    requireMatchingAddon(root);
    assert.equal(library(root), 'linux bbbbbbbbbbbb');
    assert.equal(fs.readFileSync(path.join(root, 'addons', 'react_native', 'bin', 'libreact_native.android.so'), 'utf8'), 'android bbbbbbbbbbbb');
    const archives = releasedAddons(t, ['linux', 'android'], PACKAGE_VERSION, 'aaaaaaaaaaaa');
    t.mock.method(editorModule, 'readPlatform', () => ({addon, build: 'bbbbbbbbbbbb'}));
    await assert.rejects(installReleasedAddons(root, {archives}), /addon to install is version \S+ \(build aaaaaaaaaaaa\), but/);
  }
});

// Puts an npm in PATH that dies once this package is in place, until the
// returned function is called.
function fakeNpm(t) {
  const directory = fs.mkdtempSync(path.join(os.tmpdir(), 'rn-godot-npm-'));
  const working = path.join(directory, 'working');
  const installed = 'node_modules/godot-react-native';
  fs.writeFileSync(path.join(directory, 'npm'), `#!/bin/sh\nmkdir -p ${installed} && echo '{"version": "${PACKAGE_VERSION}"}' > ${installed}/package.json\n[ -n "$FAKE_BUILD" ] && echo "{\\"build\\": \\"$FAKE_BUILD\\"}" > ${installed}/godot-platform.json\n[ -e ${working} ] && echo '{}' > node_modules/.package-lock.json\n`, {mode: 0o755});
  const previous = process.env.PATH;
  process.env.PATH = directory + path.delimiter + previous;
  t.after(() => (process.env.PATH = previous));
  return () => fs.writeFileSync(working, '');
}

test("another build than the project's leaves the project's addon alone", {skip: process.platform !== 'linux'}, async t => {
  const root = path.join(fs.mkdtempSync(path.join(os.tmpdir(), 'rn-godot-rerun-')), 'game');
  const editor = path.join(path.dirname(root), 'godot');
  fs.writeFileSync(editor, '');
  t.mock.method(console, 'info', () => {});
  fakeNpm(t)();
  process.env.FAKE_BUILD = 'aaaaaaaaaaaa';
  t.after(() => delete process.env.FAKE_BUILD);
  const {readPlatform} = editorModule;
  const run = async build => {
    const archives = releasedAddons(t, ['linux'], PACKAGE_VERSION, build);
    const {addon} = editorModule.readPlatform();
    t.mock.method(editorModule, 'readPlatform', packageRoot => (packageRoot ? readPlatform(packageRoot) : {addon, build}));
    await init(['--path', root, '--addon', archives, '--godot', editor]);
  };
  await run('aaaaaaaaaaaa');
  await assert.rejects(run('bbbbbbbbbbbb'), /uses godot-react-native version \S+ \(build aaaaaaaaaaaa\), but this is version \S+ \(build bbbbbbbbbbbb\)\. Run npx godot-react-native from/);
  assert.equal(fs.readFileSync(path.join(root, 'addons', 'react_native', 'bin', 'libreact_native.linux.so'), 'utf8'), 'linux aaaaaaaaaaaa');
});

test('a project whose npm install failed is finished by running again', {skip: process.platform !== 'linux'}, async t => {
  const root = path.join(fs.mkdtempSync(path.join(os.tmpdir(), 'rn-godot-resume-')), 'game');
  const editor = path.join(path.dirname(root), 'godot');
  fs.writeFileSync(editor, '');
  const args = ['--path', root, '--addon', releasedAddons(t, ['linux']), '--godot', editor];
  t.mock.method(console, 'info', () => {});
  const repair = fakeNpm(t);
  await assert.rejects(init(args), /npm install/);
  repair();
  await init(args);
  const project = loadGodotProject(root);
  assert.equal(project.bundlePath, path.join(root, 'react_native', 'dist', 'index.bundle.js'));
  assert.equal(project.devServer.enabled, true);
  assert.equal(readProjectSettings(root)['application/run/main_scene'], 'res://Main.tscn');
  assert.ok(fs.existsSync(path.join(root, 'Main.tscn')));
  assert.ok(fs.existsSync(path.join(root, 'react_native', 'node_modules', '.package-lock.json')));
  assert.ok(fs.existsSync(path.join(root, 'react_native', 'node_modules', '.gdignore')));
  assert.ok(fs.existsSync(path.join(root, 'addons', 'react_native', 'react_native.gdextension')));
});

test("a project of another package manager is installed with it, not with npm", {skip: process.platform !== 'linux'}, async t => {
  const root = godotProject('config_version=5\n');
  const jsRoot = path.join(root, 'react_native');
  fs.mkdirSync(jsRoot);
  fs.writeFileSync(path.join(jsRoot, 'package.json'), '{"dependencies": {"godot-react-native": "1.0.0"}}');
  fs.writeFileSync(path.join(jsRoot, 'pnpm-lock.yaml'), '');
  await assert.rejects(init(['--path', root, '--addon', releasedAddons(t, ['linux'])]), /Run pnpm install in .*react_native first/);
  assert.ok(!fs.existsSync(path.join(jsRoot, 'node_modules')));
});

test('a new project leaves everything alone when its files would replace others', {skip: process.platform !== 'linux'}, async t => {
  const settings = 'config_version=5\n';
  const root = godotProject(settings);
  fs.mkdirSync(path.join(root, 'react_native'));
  fs.writeFileSync(path.join(root, 'react_native', 'App.tsx'), 'mine');
  await assert.rejects(init(['--path', root, '--addon', releasedAddons(t, ['linux'])]), /already exist.*\n.*App\.tsx/);
  assert.equal(fs.readFileSync(path.join(root, 'project.godot'), 'utf8'), settings);
  assert.deepEqual(fs.readdirSync(path.join(root, 'react_native')), ['App.tsx']);
});

test('a failed download says why', async t => {
  t.mock.method(console, 'info', () => {});
  const file = path.join(fs.mkdtempSync(path.join(os.tmpdir(), 'rn-godot-download-')), 'file');
  await assert.rejects(download({url: 'http://127.0.0.1:1/file', sha512: ''}, file), /Downloading http:\/\/127\.0\.0\.1:1\/file failed: (?!fetch failed)./);
  const server = http.createServer((_request, response) => {
    response.writeHead(200, {'Content-Length': 10});
    response.write('part');
    setTimeout(() => response.destroy(), 50);
  });
  t.after(() => server.close());
  await new Promise(resolve => server.listen(0, '127.0.0.1', resolve));
  await assert.rejects(download({url: `http://127.0.0.1:${server.address().port}/file`, sha512: ''}, file), /failed: other side closed/);
});

test('Metro is reused only for the project it serves', async t => {
  const jsRoot = fs.realpathSync(fs.mkdtempSync(path.join(os.tmpdir(), 'rn-godot-métro ')));
  const link = jsRoot + '-link';
  fs.symlinkSync(jsRoot, link, 'junction');
  const server = http.createServer((_request, response) => {
    if (server.served != null) {
      response.setHeader('X-React-Native-Project-Root', encodeURI(server.served));
    }
    response.end('packager-status:running');
  });
  t.after(() => server.close());
  t.after(() => server.closeAllConnections());
  await new Promise(resolve => server.listen(0, '127.0.0.1', resolve));
  const {port} = server.address();
  const project = root => ({jsRoot: root, devServer: {host: '127.0.0.1', port}});
  server.served = jsRoot;
  assert.equal(await isMetroRunning(project(jsRoot)), true);
  assert.equal(await isMetroRunning(project(link)), true);
  server.served = '/other/game';
  await assert.rejects(isMetroRunning(project(jsRoot)), new RegExp(`Port ${port} is taken by Metro for /other/game\\. Stop it`));
  server.served = null;
  await assert.rejects(isMetroRunning(project(jsRoot)), /Metro for another project/);
  assert.equal(await isMetroRunning({jsRoot, devServer: {host: '127.0.0.1', port: 1}}), false);
});

test('running a project without the addon says how to install it', async () => {
  const root = godotProject('config_version=5\n');
  const run = commands.find(command => command.name.startsWith('run-godot'));
  await assert.rejects(run.func([[]], {root}, {godot: process.execPath}), /has no res:\/\/addons\/react_native\. Run npx godot-react-native to install it/);
});

test('an editor that cannot start or import fails with a clear error', async () => {
  const root = fs.mkdtempSync(path.join(os.tmpdir(), 'rn-godot-broken-editor-'));
  const notExecutable = path.join(root, 'godot');
  fs.writeFileSync(notExecutable, '');
  await assert.rejects(runEditor(notExecutable, []), /Could not start the Godot editor .*godot: spawn .* EACCES/);
  const failing = path.join(root, 'failing-godot');
  fs.writeFileSync(failing, '#!/bin/sh\nexit 3\n', {mode: 0o755});
  assert.throws(() => importProject(failing, root), /Godot could not import .*: exit code 3/);
});

test('a build removes the assets no bundle in its directory uses anymore', {timeout: 120000}, async t => {
  const root = fs.mkdtempSync(path.join(__dirname, 'fixtures', 'assets-'));
  t.after(() => fs.rmSync(root, {recursive: true, force: true}));
  const write = (file, contents) => fs.writeFileSync(path.join(root, file), contents);
  const pixel = shade => Buffer.concat([Buffer.from('iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAYAAAAfFcSJAAAADUlEQVR42mNk+M9QDwADhgGAWjR9awAAAABJRU5ErkJggg==', 'base64'), Buffer.from(shade)]);
  write('package.json', '{}');
  write('metro.config.js', `module.exports = require('../../../metro.cjs').createGodotMetroConfig(__dirname);`);
  write('one.png', pixel('one'));
  write('other.png', pixel('other'));
  write('index.js', `require('./one.png');`);
  write('other.js', `require('./other.png');`);
  const assets = () => fs.readdirSync(path.join(root, 'dist', 'assets'), {recursive: true}).filter(file => file.endsWith('.png')).map(file => String(fs.readFileSync(path.join(root, 'dist', 'assets', file)).subarray(-5))).sort();
  await buildBundle({projectRoot: root, entry: 'index', out: 'dist/index.bundle.js', dev: true});
  await buildBundle({projectRoot: root, entry: 'other', out: 'dist/other.bundle.js', dev: true});
  write('one.png', pixel('newer'));
  await buildBundle({projectRoot: root, entry: 'index', out: 'dist/index.bundle.js', dev: true});
  assert.deepEqual(assets(), ['newer', 'other']);
});

test('a build into a folder of the game keeps the files it did not write', {timeout: 120000}, async t => {
  const root = fs.mkdtempSync(path.join(__dirname, 'fixtures', 'shared-'));
  t.after(() => fs.rmSync(root, {recursive: true, force: true}));
  const write = (file, contents) => {
    fs.mkdirSync(path.dirname(path.join(root, file)), {recursive: true});
    fs.writeFileSync(path.join(root, file), contents);
  };
  write('app/package.json', '{}');
  write('app/metro.config.js', `module.exports = require('../../../../metro.cjs').createGodotMetroConfig(__dirname);`);
  write('app/one.png', Buffer.from('iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAYAAAAfFcSJAAAADUlEQVR42mNk+M9QDwADhgGAWjR9awAAAABJRU5ErkJggg==', 'base64'));
  write('app/index.js', `require('./one.png');`);
  write('ui/assets/sprites/hero.png', 'hero');
  write('ui/assets/theme.tres', 'theme');
  const build = () => buildBundle({projectRoot: path.join(root, 'app'), entry: 'index', out: '../ui/index.bundle.js', dev: true});
  await build();
  const [asset] = JSON.parse(fs.readFileSync(path.join(root, 'ui', 'index.bundle.js.assets-manifest.json'), 'utf8'));
  const folder = path.dirname(asset.variants[0].path);
  write(`ui/${asset.variants[0].path}.import`, 'settings');
  write('app/index.js', '');
  await build();
  assert.ok(!fs.existsSync(path.join(root, 'ui', folder)));
  assert.equal(fs.readFileSync(path.join(root, 'ui', 'assets', 'sprites', 'hero.png'), 'utf8'), 'hero');
  assert.equal(fs.readFileSync(path.join(root, 'ui', 'assets', 'theme.tres'), 'utf8'), 'theme');
});

test('a bundle cannot share its directory with the JavaScript project', async () => {
  const root = fs.mkdtempSync(path.join(os.tmpdir(), 'rn-godot-bundle-'));
  const jsRoot = path.join(root, 'react_native');
  for (const out of [path.join(root, 'game.bundle.js'), 'index.bundle.js']) {
    await assert.rejects(buildBundle({projectRoot: jsRoot, entry: 'index', out}), /must be in a directory of its own/);
  }
});

function library(root, name, platform) {
  const directory = path.join(root, 'libraries', name);
  fs.mkdirSync(path.join(directory, 'godot', 'addons', name), {recursive: true});
  fs.writeFileSync(path.join(directory, 'godot', 'addons', name, 'plugin.cfg'), '[plugin]\n');
  fs.writeFileSync(path.join(directory, 'package.json'), JSON.stringify({name, version: '1.0.0'}));
  return {platforms: {godot: dependencyConfig(directory, platform)}};
}

// Stands in for the editor: records its arguments and enables or disables the
// plugins in project.godot as Godot would.
function fakeEditor(root) {
  const editor = path.join(root, 'godot');
  fs.writeFileSync(
    editor,
    `#!/usr/bin/env node
const fs = require('fs');
const args = process.argv.slice(2);
fs.appendFileSync(${JSON.stringify(path.join(root, 'editor-args'))}, args.join(' ') + '\\n');
const file = args[args.indexOf('--path') + 1] + '/project.godot';
const value = flag => (args.find(arg => arg.startsWith(flag + '=')) ?? '=').split('=')[1].split(',').filter(Boolean);
const text = fs.readFileSync(file, 'utf8');
let enabled = [...text.matchAll(/res:\\/\\/addons\\/([^/]+)\\/plugin\\.cfg/g)].map(match => match[1]);
enabled = [...enabled.filter(name => !value('--react-native-disable-plugins').includes(name)), ...value('--react-native-enable-plugins')];
const list = 'enabled=PackedStringArray(' + enabled.map(name => '"res://addons/' + name + '/plugin.cfg"').join(', ') + ')';
fs.writeFileSync(file, text.replace(/\\n\\[editor_plugins\\]\\n\\nenabled=.*\\n/, '\\n') + '\\n[editor_plugins]\\n\\n' + list + '\\n');
`,
    {mode: 0o755},
  );
  return editor;
}

test('autolinking owns the addons it copies', async () => {
  const root = godotProject('config_version=5\n\n[react_native]\n\nproject/root="res://"\n');
  const godot = fakeEditor(root);
  const project = loadGodotProject(root);
  const config = {root, dependencies: {'lib-a': library(root, 'lib_a', {addon: 'godot/addons/lib_a'}), plain: {root, platforms: {godot: null}}}};

  assert.deepEqual(await autolink(project, config, {godot}), []);
  assert.ok(fs.existsSync(path.join(root, 'addons', 'lib_a', 'plugin.cfg')));
  assert.deepEqual(JSON.parse(fs.readFileSync(path.join(root, 'godot-autolinking.lock.json'), 'utf8')), {addons: {lib_a: 'lib-a'}});
  assert.match(fs.readFileSync(path.join(root, 'editor-args'), 'utf8'), /--react-native-enable-plugins=lib_a/);

  fs.writeFileSync(path.join(root, 'addons', 'lib_a', 'plugin.cfg.uid'), 'uid://kept');
  assert.deepEqual(await autolink(project, config, {check: true, godot}), []);

  fs.mkdirSync(path.join(root, 'addons', 'lib_b'));
  const withB = {root, dependencies: {...config.dependencies, 'lib-b': library(root, 'lib_b', {addon: 'godot/addons/lib_b'})}};
  await assert.rejects(autolink(project, withB, {godot}), /res:\/\/addons\/lib_b already exists and was not linked/);

  await autolink(project, {root, dependencies: {}}, {godot});
  assert.ok(!fs.existsSync(path.join(root, 'addons', 'lib_a')));
  assert.ok(fs.existsSync(path.join(root, 'addons', 'lib_b')));
  assert.match(fs.readFileSync(path.join(root, 'editor-args'), 'utf8'), /--react-native-disable-plugins=lib_a/);
});

test('autolinking checks addon ownership, and rejects colliding addons', async () => {
  const root = godotProject('config_version=5\n\n[react_native]\n\nproject/root="res://"\n');
  const godot = fakeEditor(root);
  const project = loadGodotProject(root);
  const scriptOnly = library(root, 'scores', {addon: 'godot/addons/scores'});
  await autolink(project, {root, dependencies: {scores: scriptOnly}}, {godot});
  fs.rmSync(path.join(root, 'godot-autolinking.lock.json'));
  assert.deepEqual(await autolink(project, {root, dependencies: {scores: scriptOnly}}, {check: true, godot}), ["godot-autolinking.lock.json doesn't record the linked addons"]);

  const twin = library(path.join(root, 'other'), 'scores', {addon: 'godot/addons/scores'});
  await assert.rejects(autolink(project, {root, dependencies: {scores: scriptOnly, twin}}, {godot}), /scores and twin both link an addon named scores/);
});

// A project with React Native's extension, whose binaries map to their ABI ids.
function extensionProject(reactNative) {
  const root = godotProject('config_version=5\n\n[react_native]\n\nproject/root="res://"\n');
  installExtension(root);
  for (const [file, abi] of Object.entries(reactNative)) {
    writeBinary(path.join(root, 'addons', 'react_native', 'bin', file), abi);
  }
  return root;
}

// A library whose godot/bin holds the given binaries, mapped to their ABI ids, and the
// <name>.react_native.json in which ReactNativeLibrary records the packages each links against.
function nativeLibrary(root, name, binaries, {module = null, dependencies = [], metadata = true} = {}) {
  const linked = library(root, name, {module: module && `godot/${module}`, binaries: 'godot/bin'});
  const directory = path.join(root, 'libraries', name, 'godot');
  if (module != null) {
    fs.mkdirSync(path.join(directory, module), {recursive: true});
  }
  const bin = path.join(directory, 'bin');
  fs.mkdirSync(bin, {recursive: true});
  for (const [file, abi] of Object.entries(binaries)) {
    writeBinary(path.join(bin, file), abi);
    const binaryName = /lib(\w+)\.\w+\.(?:editor|template_)/.exec(file)?.[1];
    if (metadata && binaryName != null) {
      fs.writeFileSync(path.join(bin, `${binaryName}.react_native.json`), JSON.stringify({dependencies}));
    }
  }
  return linked;
}

const EDITOR = 'linux.editor.x86_64.so';
const DEBUG = 'linux.template_debug.x86_64.so';

test('autolinking copies native library binaries into an installed extension and lists them', async t => {
  withoutEditorVariable(t);
  const root = extensionProject({[`libreact_native.${EDITOR}`]: 'e1', [`libreact_native.${DEBUG}`]: 'd1'});
  const project = loadGodotProject(root);
  const meter = nativeLibrary(root, 'meter', {[`librn_meter.${EDITOR}`]: 'e1', [`librn_meter.${DEBUG}`]: 'd1', 'README.md': null}, {module: 'rn_meter'});
  const scores = nativeLibrary(root, 'scores', {[`librn_scores.${EDITOR}`]: 'e1', [`librn_scores.${DEBUG}`]: 'd1'});
  const binary = file => path.join(root, 'addons', 'react_native', 'bin', file);
  const gdextension = () => fs.readFileSync(path.join(root, 'addons', 'react_native', 'react_native.gdextension'), 'utf8');
  const lock = () => JSON.parse(fs.readFileSync(path.join(root, 'godot-autolinking.lock.json'), 'utf8'));

  await autolink(project, {root, dependencies: {meter, scores}});
  assert.equal(fs.readFileSync(binary(`librn_meter.${DEBUG}`), 'utf8'), `librn_meter.${DEBUG}\0RN_ABI_ID=d1\0`);
  assert.ok(fs.existsSync(binary(`librn_scores.${EDITOR}`)) && !fs.existsSync(binary('README.md')));
  assert.equal(
    gdextension(),
    EXTENSION_CONFIG +
      '\n[dependencies]\n\n' +
      `linux.debug.x86_64 = {"bin/librn_meter.${DEBUG}": "", "bin/librn_scores.${DEBUG}": ""}\n` +
      `linux.editor.x86_64 = {"bin/librn_meter.${EDITOR}": "", "bin/librn_scores.${EDITOR}": ""}\n`,
  );
  assert.equal(readProjectSettings(root)['react_native/native_libraries'], 'PackedStringArray("rn_meter", "rn_scores")');
  assert.deepEqual(lock().binaries, {
    [`librn_meter.${DEBUG}`]: 'meter',
    [`librn_meter.${EDITOR}`]: 'meter',
    [`librn_scores.${DEBUG}`]: 'scores',
    [`librn_scores.${EDITOR}`]: 'scores',
  });

  assert.deepEqual(await autolink(project, {root, dependencies: {meter, scores}}, {check: true}), []);
  fs.appendFileSync(path.join(root, 'libraries', 'scores', 'godot', 'bin', `librn_scores.${EDITOR}`), 'rebuilt');
  assert.deepEqual(await autolink(project, {root, dependencies: {meter, scores}}, {check: true}), [
    `res://addons/react_native/bin/librn_scores.${EDITOR} differs from its native library`,
  ]);

  await autolink(project, {root, dependencies: {meter}});
  assert.ok(!fs.existsSync(binary(`librn_scores.${EDITOR}`)));
  assert.ok(gdextension().endsWith(`linux.editor.x86_64 = {"bin/librn_meter.${EDITOR}": ""}\n`));
  assert.deepEqual(Object.values(lock().binaries), ['meter', 'meter']);
  assert.deepEqual(await autolink(project, {root, dependencies: {meter, scores}}, {check: true}), [
    `res://addons/react_native/bin/librn_scores.${DEBUG} differs from its native library`,
    `res://addons/react_native/bin/librn_scores.${EDITOR} differs from its native library`,
    "godot-autolinking.lock.json doesn't record the linked native library binaries",
    "react_native.gdextension doesn't list the native libraries' binaries",
    "the react_native/native_libraries setting doesn't list the native libraries",
  ]);

  // Left by an editor on Windows that had it loaded.
  fs.writeFileSync(binary(`librn_scores.${EDITOR}.old`), '');
  await autolink(project, {root, dependencies: {}});
  assert.ok(!fs.existsSync(binary(`librn_scores.${EDITOR}.old`)));
  assert.equal(gdextension(), EXTENSION_CONFIG);
  assert.ok(!fs.existsSync(binary(`librn_meter.${EDITOR}`)));
  assert.equal(readProjectSettings(root)['react_native/native_libraries'], undefined);
  assert.equal(lock().binaries, undefined);

  const twin = nativeLibrary(root, 'twin', {[`librn_meter.${EDITOR}`]: 'e1', [`librn_meter.${DEBUG}`]: 'd1'});
  await assert.rejects(autolink(project, {root, dependencies: {meter, twin}}), /meter and twin both link a native library named rn_meter/);

  const unbuilt = library(root, 'unbuilt', {module: 'godot/rn_module'});
  await assert.rejects(autolink(project, {root, dependencies: {unbuilt}}), /unbuilt has a native module but no binaries/);
});

test('autolinking removes only the binaries it linked, also after the extension is reinstalled', async t => {
  withoutEditorVariable(t);
  const root = extensionProject({[`libreact_native.${EDITOR}`]: 'e1'});
  const project = loadGodotProject(root);
  const meter = nativeLibrary(root, 'meter', {[`librn_meter.${EDITOR}`]: 'e1'});
  const scores = nativeLibrary(root, 'scores', {[`librn_scores.${EDITOR}`]: 'e1'});
  const extensionFile = path.join(root, 'addons', 'react_native', 'react_native.gdextension');
  const bin = path.join(root, 'addons', 'react_native', 'bin');
  const foreign = '"bin/libfmod.so": "", "bin/libsteam_api.so": "lib"';
  fs.writeFileSync(extensionFile, EXTENSION_CONFIG + `\n[dependencies]\n\nlinux.editor.x86_64 = {${foreign}}\n`);
  fs.writeFileSync(path.join(bin, 'libfmod.so'), 'fmod');

  await autolink(project, {root, dependencies: {meter, scores}});
  assert.equal(
    fs.readFileSync(extensionFile, 'utf8'),
    EXTENSION_CONFIG + `\n[dependencies]\n\nlinux.editor.x86_64 = {${foreign}, "bin/librn_meter.${EDITOR}": "", "bin/librn_scores.${EDITOR}": ""}\n`,
  );
  assert.deepEqual(await autolink(project, {root, dependencies: {meter, scores}}, {check: true}), []);

  await autolink(project, {root, dependencies: {meter}});
  assert.equal(fs.readFileSync(extensionFile, 'utf8'), EXTENSION_CONFIG + `\n[dependencies]\n\nlinux.editor.x86_64 = {${foreign}, "bin/librn_meter.${EDITOR}": ""}\n`);
  assert.ok(fs.existsSync(path.join(bin, 'libfmod.so')) && !fs.existsSync(path.join(bin, `librn_scores.${EDITOR}`)));

  // A project can restore the addon without its [dependencies].
  fs.writeFileSync(extensionFile, EXTENSION_CONFIG);
  assert.deepEqual(await autolink(project, {root, dependencies: {}}, {check: true}), [
    "godot-autolinking.lock.json doesn't record the linked native library binaries",
    `res://addons/react_native/bin/librn_meter.${EDITOR} belongs to a library that is no longer installed`,
    "the react_native/native_libraries setting doesn't list the native libraries",
  ]);
  await autolink(project, {root, dependencies: {}});
  assert.ok(fs.existsSync(path.join(bin, 'libfmod.so')) && !fs.existsSync(path.join(bin, `librn_meter.${EDITOR}`)));
  assert.equal(fs.readFileSync(extensionFile, 'utf8'), EXTENSION_CONFIG);
});

test('autolinking needs a binary of each native library for every target React Native is installed for', async t => {
  withoutEditorVariable(t);
  const root = extensionProject({[`libreact_native.${EDITOR}`]: 'e1', [`libreact_native.${DEBUG}`]: 'd1'});
  const project = loadGodotProject(root);
  const editorOnly = nativeLibrary(root, 'meter', {[`librn_meter.${EDITOR}`]: 'e1'}, {module: 'rn_meter'});
  const unbuilt = nativeLibrary(root, 'scores', {});
  const config = {root, dependencies: {meter: editorOnly, scores: unbuilt}};
  const bin = name => path.join(root, 'libraries', name, 'godot', 'bin');
  const expected = [
    `meter has no librn_meter binary in ${bin('meter')} for linux.debug.x86_64, where React Native loads libreact_native.${DEBUG}. Build it against React Native's extension SDK.`,
    `scores has no binary in ${bin('scores')} for linux.debug.x86_64, where React Native loads libreact_native.${DEBUG}. Build it against React Native's extension SDK.`,
    `scores has no binary in ${bin('scores')} for linux.editor.x86_64, where React Native loads libreact_native.${EDITOR}. Build it against React Native's extension SDK.`,
  ];
  await assert.rejects(autolink(project, config), {message: expected.join('\n')});
  assert.deepEqual((await autolink(project, config, {check: true})).slice(0, expected.length), expected);
});

test('autolinking links only binaries built against the installed React Native', async t => {
  withoutEditorVariable(t);
  const root = extensionProject({[`libreact_native.${EDITOR}`]: 'e1'});
  const project = loadGodotProject(root);
  const stale = nativeLibrary(root, 'meter', {[`librn_meter.${EDITOR}`]: 'e0'});
  const unmarked = nativeLibrary(root, 'scores', {[`librn_scores.${EDITOR}`]: null});
  const config = {root, dependencies: {meter: stale, scores: unmarked}};
  const expected = [
    `meter's librn_meter.${EDITOR} was built for React Native ABI e0, not ABI e1 of res://addons/react_native/bin/libreact_native.${EDITOR}, so rebuild it against that React Native's SDK.`,
    `scores's librn_scores.${EDITOR} has no React Native ABI id, so build it with ReactNativeLibrary against the SDK of res://addons/react_native/bin/libreact_native.${EDITOR}.`,
  ];
  await assert.rejects(autolink(project, config), {message: expected.join('\n')});
  assert.ok(!fs.existsSync(path.join(root, 'addons', 'react_native', 'bin', `librn_meter.${EDITOR}`)));
  assert.deepEqual((await autolink(project, config, {check: true})).slice(0, expected.length), expected);

  // The libraries' ASan builds, which ReactNativeLibrary writes into asan/, link into an ASan build of React Native.
  const linked = () => fs.readFileSync(path.join(root, 'addons', 'react_native', 'bin', `librn_sanitized.${EDITOR}`), 'utf8');
  const sanitized = nativeLibrary(root, 'sanitized', {[`librn_sanitized.${EDITOR}`]: 'e1', [`asan/librn_sanitized.${EDITOR}`]: 'a1'});
  await autolink(project, {root, dependencies: {sanitized}});
  assert.match(linked(), /RN_ABI_ID=e1/);
  writeBinary(path.join(root, 'addons', 'react_native', 'bin', `libreact_native.${EDITOR}`), 'a1');
  await autolink(project, {root, dependencies: {sanitized}});
  assert.match(linked(), /RN_ABI_ID=a1/);
});

test('a binary for every architecture is listed without an architecture tag', async t => {
  withoutEditorVariable(t);
  const root = extensionProject({'libreact_native.macos.editor.universal.dylib': 'e1'});
  const meter = nativeLibrary(root, 'meter', {'librn_meter.macos.editor.universal.dylib': 'e1'});
  await autolink(loadGodotProject(root), {root, dependencies: {meter}});
  const extension = fs.readFileSync(path.join(root, 'addons', 'react_native', 'react_native.gdextension'), 'utf8');
  assert.ok(extension.endsWith('\nmacos.editor = {"bin/librn_meter.macos.editor.universal.dylib": ""}\n'));
});

test('autolinking links xcframeworks whose slices match the installed React Native', async t => {
  withoutEditorVariable(t);
  const xcframework = (name, abis) =>
    Object.fromEntries(Object.entries(abis).map(([slice, abi]) => [`lib${name}.ios.template_debug.xcframework/${slice}/lib${name}.ios.template_debug.framework/lib${name}.ios.template_debug`, abi]));
  const slices = {'ios-arm64': 'd1', 'ios-x86_64-simulator': 's1'};
  const root = extensionProject(xcframework('react_native', slices));
  const project = loadGodotProject(root);
  const link = (name, abis) => ({root, dependencies: {[name]: nativeLibrary(root, name, xcframework(`rn_${name}`, abis))}});
  const directory = path.join(root, 'addons', 'react_native', 'bin', 'librn_meter.ios.template_debug.xcframework');
  const simulator = Object.keys(xcframework('rn_meter', {'ios-x86_64-simulator': 's1'}))[0];

  const meter = link('meter', slices);
  await autolink(project, meter);
  assert.match(fs.readFileSync(path.join(path.dirname(directory), simulator), 'utf8'), /RN_ABI_ID=s1/);
  const extension = fs.readFileSync(path.join(root, 'addons', 'react_native', 'react_native.gdextension'), 'utf8');
  assert.ok(extension.endsWith('\nios.debug = {"bin/librn_meter.ios.template_debug.xcframework": ""}\n'));
  assert.deepEqual(await autolink(project, meter, {check: true}), []);

  fs.appendFileSync(path.join(root, 'libraries', 'meter', 'godot', 'bin', simulator), 'rebuilt');
  assert.deepEqual(await autolink(project, meter, {check: true}), ['res://addons/react_native/bin/librn_meter.ios.template_debug.xcframework differs from its native library']);
  await autolink(project, meter);
  assert.match(fs.readFileSync(path.join(path.dirname(directory), simulator), 'utf8'), /rebuilt$/);

  await assert.rejects(autolink(project, link('device', {'ios-arm64': 'd1'})), /was built for React Native ABI d1 \(ios-arm64\), not ABI d1 \(ios-arm64\), s1 \(ios-x86_64-simulator\)/);
  await assert.rejects(autolink(project, link('stale', {...slices, 'ios-arm64': 'd0'})), /was built for React Native ABI d0 \(ios-arm64\), s1/);

  await autolink(project, {root, dependencies: {}});
  assert.ok(!fs.existsSync(directory));
});

test('native libraries load after the packages their builds link against', async t => {
  withoutEditorVariable(t);
  const root = extensionProject({[`libreact_native.${EDITOR}`]: 'e1'});
  const project = loadGodotProject(root);
  const consumer = nativeLibrary(root, 'consumer', {[`librn_consumer.${EDITOR}`]: 'e1'}, {dependencies: ['provider']});
  const provider = nativeLibrary(root, 'provider', {[`librn_provider.${EDITOR}`]: 'e1'}, {module: 'rn_provider'});
  const plain = nativeLibrary(root, 'a-plain', {[`librn_plain.${EDITOR}`]: 'e1'});
  await autolink(project, {root, dependencies: {consumer, provider, 'a-plain': plain}});
  assert.equal(readProjectSettings(root)['react_native/native_libraries'], 'PackedStringArray("rn_plain", "rn_provider", "rn_consumer")');

  const cyclic = nativeLibrary(root, 'cyclic', {[`librn_cyclic.${EDITOR}`]: 'e1'}, {dependencies: ['looped']});
  const looped = nativeLibrary(root, 'looped', {[`librn_looped.${EDITOR}`]: 'e1'}, {dependencies: ['cyclic']});
  await assert.rejects(autolink(project, {root, dependencies: {cyclic, looped}}), /depend on each other in a cycle: cyclic -> looped -> cyclic/);
});

test('autolinking warns about native code without a Godot implementation', async t => {
  const root = godotProject('config_version=5\n\n[react_native]\n\nproject/root="res://"\n');
  const warn = t.mock.method(console, 'warn', () => {});
  const installed = name => ({root: path.dirname(require.resolve(name + '/package.json')), platforms: {godot: null}});
  const directory = (name, ...children) => {
    children.forEach(child => fs.mkdirSync(path.join(root, name, child), {recursive: true}));
    return path.join(root, name);
  };
  const dependencies = {
    '@react-native-async-storage/async-storage': installed('@react-native-async-storage/async-storage'),
    '@react-native-community/slider': installed('@react-native-community/slider'),
    'react-native-screens': {root: directory('react-native-screens', 'android', 'ios'), platforms: {godot: null}},
    zustand: {root: directory('zustand', 'esm'), platforms: {godot: null}},
    ported: {root: directory('ported', 'android'), ...library(root, 'ported', {addon: 'godot/addons/ported'})},
  };
  await autolink(loadGodotProject(root), {root, dependencies}, {godot: fakeEditor(root)});
  assert.deepEqual(
    warn.mock.calls.map(call => call.arguments[0]),
    ["react-native-screens has native code and no Godot implementation; its native components won't work."],
  );
});

test('autolinking needs the build record of each binary and links the packages it names', async t => {
  withoutEditorVariable(t);
  const root = extensionProject({[`libreact_native.${EDITOR}`]: 'e1'});
  const project = loadGodotProject(root);
  const consumer = nativeLibrary(root, 'consumer', {[`librn_consumer.${EDITOR}`]: 'e1'}, {dependencies: ['provider']});
  const unrecorded = nativeLibrary(root, 'unrecorded', {[`librn_unrecorded.${EDITOR}`]: 'e1'}, {metadata: false});
  const config = {root, dependencies: {consumer, unrecorded}};
  const bin = name => path.join(root, 'libraries', name, 'godot', 'bin');
  const expected = [
    "consumer's librn_consumer links against provider, which this project doesn't link, so install provider here too.",
    `unrecorded's librn_unrecorded has no rn_unrecorded.react_native.json beside it in ${bin('unrecorded')}, so rebuild it with ReactNativeLibrary.`,
  ];
  await assert.rejects(autolink(project, config), {message: expected.join('\n')});
  assert.ok(!fs.existsSync(path.join(root, 'addons', 'react_native', 'bin', `librn_consumer.${EDITOR}`)));
  assert.deepEqual((await autolink(project, config, {check: true})).slice(0, expected.length), expected);
});

test('a segment leaves out its base bundle, the prelude and polyfills, but runs its entry', () => {
  const root = fs.mkdtempSync(path.join(os.tmpdir(), 'rn-godot-segment-'));
  const base = path.join(root, 'dist', 'index.bundle.js');
  assert.throws(() => segmentConfig({}, root, base), /Build the bundle .* before its segments/);
  fs.mkdirSync(path.dirname(base));
  fs.writeFileSync(base + '.dependencies.json', JSON.stringify(['node_modules/react/index.js']));
  const {processModuleFilter, getModulesRunBeforeMainModule} = segmentConfig({}, root, base).serializer;
  const module = (modulePath, type) => ({path: modulePath, output: [{type}]});
  assert.ok(processModuleFilter(module(path.join(root, 'segment.js'), 'js/module')));
  assert.ok(processModuleFilter(module('require-' + path.join(root, 'segment.js'), 'js/script/virtual')));
  assert.ok(!processModuleFilter(module(path.join(root, 'node_modules/react/index.js'), 'js/module')));
  assert.ok(!processModuleFilter(module('__prelude__', 'js/script/virtual')));
  assert.ok(!processModuleFilter(module(path.join(root, 'polyfill.js'), 'js/script')));
  assert.deepEqual(getModulesRunBeforeMainModule(), []);
  assert.equal(segmentPath(base, 'shop.entry.tsx'), path.join(root, 'dist', 'shop.entry.segment.js'));
});

test('autolinking re-enables updated plugins', async () => {
  const root = godotProject('config_version=5\n\n[react_native]\n\nproject/root="res://"\n');
  const godot = fakeEditor(root);
  const project = loadGodotProject(root);
  const config = {root, dependencies: {scores: library(root, 'scores', {addon: 'godot/addons/scores'})}};
  await autolink(project, config, {godot});
  fs.appendFileSync(path.join(root, 'libraries', 'scores', 'godot', 'addons', 'scores', 'plugin.cfg'), 'version="2"\n');
  fs.writeFileSync(path.join(root, 'editor-args'), '');
  await autolink(project, config, {godot});
  assert.match(fs.readFileSync(path.join(root, 'editor-args'), 'utf8'), /disable-plugins=scores[\s\S]*enable-plugins=scores/);
  assert.deepEqual(await autolink(project, config, {check: true, godot}), []);
});

test('autolinking rejects colliding or reserved codegen names and incomplete codegen configs', async () => {
  const root = godotProject('config_version=5\n\n[react_native]\n\nproject/root="res://"\n');
  const project = loadGodotProject(root);
  const native = (name, module, codegen) => ({platforms: {godot: {root, module: path.join(root, module), addon: null, codegen: {name: codegen, sources: root}}}});
  await assert.rejects(autolink(project, {root, dependencies: {spec: native('spec', 'a/rn_a', 'ReactNativeGodotSpec')}}), /godot-react-native and spec both use the codegen name ReactNativeGodotSpec/);
  await assert.rejects(autolink(project, {root, dependencies: {one: native('one', 'a/rn_a', 'Shared'), two: native('two', 'b/rn_b', 'Shared')}}), /one and two both use the codegen name Shared/);

  const library = path.join(root, 'incomplete');
  fs.mkdirSync(library);
  fs.writeFileSync(path.join(library, 'package.json'), JSON.stringify({name: 'incomplete', version: '1.0.0', codegenConfig: {name: 'Incomplete'}}));
  assert.throws(() => dependencyConfig(library, {module: 'godot/rn_incomplete'}), /incomplete has a codegenConfig without jsSrcsDir/);
});

test('module IDs are stable per path, and two paths with the same ID fail the build', () => {
  const {createModuleIdFactory} = require('../metro.cjs').createGodotMetroConfig(path.resolve(__dirname, '..')).serializer;
  const ids = createModuleIdFactory();
  assert.equal(ids(path.join(__dirname, 'a.js')), createModuleIdFactory()(path.join(__dirname, 'a.js')));
  const seen = new Map();
  for (let i = 0; ; i++) {
    const modulePath = path.join(__dirname, `m${i}.js`);
    const id = createModuleIdFactory()(modulePath);
    if (seen.has(id)) {
      const colliding = createModuleIdFactory();
      colliding(seen.get(id));
      assert.throws(() => colliding(modulePath), /have the same module ID/);
      break;
    }
    seen.set(id, modulePath);
  }
});

test('a segment module that takes a base module ID fails the build', () => {
  const packageRoot = path.resolve(__dirname, '..');
  const config = require('../metro.cjs').createGodotMetroConfig(packageRoot);
  const seen = new Map();
  let pair = null;
  for (let i = 0; pair == null; i++) {
    const file = `tests/s${i}.js`;
    const id = config.serializer.createModuleIdFactory()(path.join(packageRoot, file));
    pair = seen.has(id) ? [seen.get(id), file] : null;
    seen.set(id, file);
  }
  const base = path.join(fs.mkdtempSync(path.join(os.tmpdir(), 'rn-godot-base-')), 'index.bundle.js');
  fs.writeFileSync(base + '.dependencies.json', JSON.stringify([pair[0]]));
  const ids = segmentConfig(config, packageRoot, base).serializer.createModuleIdFactory();
  assert.throws(() => ids(path.join(packageRoot, pair[1])), /have the same module ID/);
});

// A three-function script: functions start on lines 1, 5 and 9, and return or
// throw on lines 2, 6 and 10.
const THREE_FUNCTIONS = 'function first(a) {\n  return a + 1;\n}\n\nfunction second(b) {\n  return first(b) * 2;\n}\n\nfunction third(c) {\n  throw new Error("third " + second(c));\n}\n\nthird(1);\n';

// A staged bundle as Metro leaves it, with a map from the start of each line to
// the start of the same line of three.js, so positions resolve to column 1.
function stagedBundle() {
  const root = fs.mkdtempSync(path.join(os.tmpdir(), 'rn-godot-hermes-'));
  const bundle = path.join(root, 'dist', 'game.bundle.js');
  fs.mkdirSync(path.dirname(bundle));
  fs.writeFileSync(bundle, THREE_FUNCTIONS);
  const lines = THREE_FUNCTIONS.split('\n').length;
  fs.writeFileSync(bundle + '.map', JSON.stringify({version: 3, sources: ['three.js'], names: [], mappings: ['AAAA', ...Array(lines - 1).fill('AACA')].join(';')}));
  return {root, bundle};
}

test('release bundles compile to bytecode unless asked not to, and development bundles never do', () => {
  const {compilesToBytecode} = require('../cli/build.cjs');
  assert.equal(compilesToBytecode({dev: false}), true);
  assert.equal(compilesToBytecode({dev: false, bytecode: false}), false);
  assert.equal(compilesToBytecode({dev: true}), false);
  assert.equal(compilesToBytecode({dev: true, bytecode: true}), false);
});

test('a release bundle becomes bytecode with a map composed from Metro and hermesc', () => {
  const {BYTECODE_MAGIC, compileBytecode, isBytecode} = require('../cli/hermes.cjs');
  const {symbolicateLog} = require('../cli/symbolicate.cjs');
  const {root, bundle} = stagedBundle();
  compileBytecode({projectRoot: root, bundle, sourceMap: bundle + '.map'});
  assert.ok(isBytecode(bundle));
  assert.deepEqual(fs.readFileSync(bundle).subarray(0, 8), BYTECODE_MAGIC);
  const log = 'Error: third\n    at third (address at /game/game.bundle.js:1:113)\n    at second (/game/game.bundle.js:1:81)\n    at first (/game/game.bundle.js:1:73)\nnot a frame';
  assert.equal(
    symbolicateLog(log.replaceAll('\n', '\r\n'), path.dirname(bundle)),
    'Error: third\n    at third (three.js:10:1)\n    at second (three.js:6:1)\n    at first (three.js:2:1)\nnot a frame',
  );
});

test('bytecode for unchanged JavaScript comes from the cache', {skip: process.platform !== 'linux'}, t => {
  const {compileBytecode, findHermesc} = require('../cli/hermes.cjs');
  const {root, bundle} = stagedBundle();
  const calls = path.join(root, 'calls');
  const stub = path.join(root, 'hermesc');
  fs.writeFileSync(stub, `#!/bin/sh\necho call >> "${calls}"\nexec "${findHermesc(root).executable}" "$@"\n`, {mode: 0o755});
  process.env.HERMESC = stub;
  t.after(() => delete process.env.HERMESC);
  const map = fs.readFileSync(bundle + '.map');
  compileBytecode({projectRoot: root, bundle, sourceMap: bundle + '.map'});
  const bytecode = fs.readFileSync(bundle);
  fs.writeFileSync(bundle, THREE_FUNCTIONS);
  fs.writeFileSync(bundle + '.map', map);
  compileBytecode({projectRoot: root, bundle, sourceMap: bundle + '.map'});
  assert.equal(fs.readFileSync(calls, 'utf8'), 'call\n');
  assert.deepEqual(fs.readFileSync(bundle), bytecode);
  fs.writeFileSync(bundle, THREE_FUNCTIONS + 'second(2);\n');
  fs.writeFileSync(bundle + '.map', map);
  compileBytecode({projectRoot: root, bundle, sourceMap: bundle + '.map'});
  assert.equal(fs.readFileSync(calls, 'utf8'), 'call\ncall\n');
});

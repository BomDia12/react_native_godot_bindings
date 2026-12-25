'use strict';

const fs = require('fs');
const path = require('path');
const {spawn, spawnSync} = require('child_process');
const {buildProject} = require('./build.cjs');
const {generateContracts} = require('./contracts.cjs');
const {resolveEditor} = require('./editor.cjs');
const {ignoreNodeModules} = require('./project.cjs');

const METRO_START_TIMEOUT_MS = 60000;

// Whether Metro serves the project, as opposed to not running. Metro for
// another project is an error, because the game would run that one's bundle.
async function isMetroRunning({jsRoot, devServer: {host, port}}) {
  let response;
  try {
    response = await fetch(`http://${host}:${port}/status`, {signal: AbortSignal.timeout(1000)});
    if ((await response.text()) !== 'packager-status:running') {
      return false;
    }
  } catch {
    return false;
  }
  const served = decodeURI(response.headers.get('X-React-Native-Project-Root') ?? '');
  if (served !== fs.realpathSync(jsRoot)) {
    throw new Error(`Port ${port} is taken by Metro for ${served || 'another project'}. Stop it, or change react_native/dev_server/port.`);
  }
  return true;
}

async function startMetro(project) {
  const metro = spawn(
    process.execPath,
    [path.join(__dirname, '..', 'scripts', 'start.cjs'), '--project-root', project.jsRoot, '--host', project.devServer.host, '--port', String(project.devServer.port)],
    {stdio: ['ignore', 'inherit', 'inherit']},
  );
  const deadline = Date.now() + METRO_START_TIMEOUT_MS;
  while (!(await isMetroRunning(project))) {
    if (metro.exitCode != null || Date.now() > deadline) {
      metro.kill();
      throw new Error('Metro did not start.');
    }
    await new Promise(resolve => setTimeout(resolve, 250));
  }
  return metro;
}

function importProject(editor, godotRoot) {
  const result = spawnSync(editor, ['--headless', '--editor', '--import', '--path', godotRoot], {stdio: 'inherit'});
  if (result.status !== 0) {
    throw new Error(`Godot could not import ${godotRoot}: ${result.error?.message ?? `exit code ${result.status ?? result.signal}`}`);
  }
}

function runEditor(editor, args) {
  return new Promise((resolve, reject) => {
    spawn(editor, args, {stdio: 'inherit'})
      .on('error', error => reject(new Error(`Could not start the Godot editor ${editor}: ${error.message}`)))
      .on('exit', code => resolve(code ?? 1));
  });
}

// Runs the game, or opens the editor, against Metro when the project uses the
// developer server and against a fresh bundle file otherwise.
async function runGodot(project, {packager = true, editor: openEditor = false, godot, godotArgs = []}) {
  ignoreNodeModules(project.jsRoot);
  const editor = await resolveEditor({godot});
  generateContracts(project, editor);
  const usesMetro = packager && project.devServer.enabled;
  let metro = null;
  if (usesMetro && !(await isMetroRunning(project))) {
    metro = await startMetro(project);
  } else if (!usesMetro) {
    await buildProject(project);
  }
  try {
    if (!fs.existsSync(path.join(project.godotRoot, '.godot', 'imported'))) {
      importProject(editor, project.godotRoot);
    }
    const args = ['--path', project.godotRoot, ...(openEditor ? ['--editor'] : []), ...(usesMetro ? [] : ['--react-native-no-dev-server']), ...godotArgs];
    process.exitCode = await runEditor(editor, args);
  } finally {
    metro?.kill();
  }
}

module.exports = {importProject, isMetroRunning, runEditor, runGodot};

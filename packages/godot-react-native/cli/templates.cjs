'use strict';

const fs = require('fs');
const os = require('os');
const path = require('path');
const {download, extractZip, withStaging} = require('./download.cjs');
const editor = require('./editor.cjs');

// Godot's data folder on each host.
function godotDataRoot() {
  if (process.platform === 'win32') {
    return path.join(process.env.APPDATA, 'Godot');
  }
  if (process.platform === 'darwin') {
    return path.join(os.homedir(), 'Library', 'Application Support', 'Godot');
  }
  const dataHome = process.env.XDG_DATA_HOME;
  return path.join(dataHome && path.isAbsolute(dataHome) ? dataHome : path.join(os.homedir(), '.local', 'share'), 'godot');
}

function exportTemplatesRoot() {
  return path.join(godotDataRoot(), 'export_templates');
}

// Installs Godot's official export templates, from a file or by downloading the ones that match the editor.
async function installTemplates({file} = {}) {
  const root = exportTemplatesRoot();
  const platform = editor.readPlatform();
  if (file == null && platform == null) {
    throw new Error('This godot-react-native was not packed for a release, so it names no export templates. Pass --file <tpz>.');
  }
  if (file == null && fs.existsSync(path.join(root, `${platform.godot}.stable`, 'version.txt'))) {
    return path.join(root, `${platform.godot}.stable`);
  }
  return withStaging(root, async staging => {
    const archive = file == null ? path.join(staging, 'templates.tpz') : path.resolve(file);
    if (file == null) {
      await download(platform.templates, archive);
    }
    const extracted = path.join(staging, 'extracted');
    extractZip(archive, extracted);
    const versionFile = path.join(extracted, 'templates', 'version.txt');
    if (!fs.existsSync(versionFile)) {
      throw new Error(`${archive} is not an export templates archive: it has no templates/version.txt.`);
    }
    const version = fs.readFileSync(versionFile, 'utf8').trim();
    if (!/^\w+\.\w+(\.\w+)+$/.test(version)) {
      throw new Error(`${archive} names an invalid template version: ${version}.`);
    }
    const destination = path.join(root, version);
    fs.rmSync(destination, {recursive: true, force: true});
    fs.renameSync(path.join(extracted, 'templates'), destination);
    return destination;
  });
}

module.exports = {exportTemplatesRoot, installTemplates};

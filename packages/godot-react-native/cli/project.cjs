'use strict';

const fs = require('fs');
const path = require('path');

const SETTING_DEFAULTS = {
  'react_native/project/root': 'res://react_native/',
  'react_native/bundle/path': 'res://dist/godot.bundle.js',
  'react_native/dev_server/enabled': false,
  'react_native/dev_server/host': 'localhost',
  'react_native/dev_server/port': 8081,
  'react_native/dev_server/entry': 'index',
  'react_native/bundle/segments': 'PackedStringArray()',
};

function findGodotRoot(start) {
  for (let directory = path.resolve(start); ; directory = path.dirname(directory)) {
    if (fs.existsSync(path.join(directory, 'project.godot'))) {
      return directory;
    }
    if (path.dirname(directory) === directory) {
      return null;
    }
  }
}

const ESCAPES = {b: '\b', f: '\f', n: '\n', r: '\r', t: '\t'};

// Godot strings hold any character but \ and ", which it escapes.
function unescapeString(text) {
  return text.replace(/\\(?:u([\da-fA-F]{4})|U([\da-fA-F]{6})|(.))/gs, (_match, short, long, character) =>
    character == null ? String.fromCodePoint(parseInt(short ?? long, 16)) : (ESCAPES[character] ?? character),
  );
}

// Reads the plain values this platform uses from Godot's ConfigFile syntax.
function parseValue(text) {
  const value = text.trim();
  if (/^".*"$/s.test(value)) {
    return unescapeString(value.slice(1, -1));
  }
  if (value === 'true' || value === 'false') {
    return value === 'true';
  }
  const number = Number(value);
  return Number.isNaN(number) ? value : number;
}

function formatValue(value) {
  return typeof value === 'string' ? JSON.stringify(value) : String(value);
}

function endsInsideString(line) {
  return !line.startsWith(';') && line.replace(/"(?:[^"\\]|\\.)*"/gs, '').includes('"');
}

// The lines of project.godot, with a string's lines kept in one. Git for
// Windows checks files out with CRLF line endings by default.
function readLines(godotRoot) {
  const lines = [];
  let insideString = false;
  for (const line of fs.readFileSync(path.join(godotRoot, 'project.godot'), 'utf8').replace(/[\r\n]*$/, '').split(/\r?\n/)) {
    lines.push(insideString ? `${lines.pop()}\n${line}` : line);
    insideString = endsInsideString(lines.at(-1));
  }
  return lines;
}

function readProjectSettings(godotRoot) {
  const settings = {};
  let section = '';
  for (const line of readLines(godotRoot)) {
    const header = /^\[([^\]]+)\]\s*$/.exec(line);
    const entry = /^([^=;#\s][^=]*)=(.*)$/s.exec(line);
    if (header) {
      section = header[1];
    } else if (entry) {
      settings[section + '/' + entry[1].trim()] = parseValue(entry[2]);
    }
  }
  return settings;
}

function writeLines(godotRoot, lines) {
  fs.writeFileSync(path.join(godotRoot, 'project.godot'), lines.join('\n') + '\n');
}

function splitName(name) {
  const section = name.slice(0, name.indexOf('/'));
  return {section, key: name.slice(section.length + 1)};
}

// The lines of a section's entries, from its header to the next section.
function sectionRange(lines, section) {
  const start = lines.indexOf('[' + section + ']');
  if (start === -1) {
    return null;
  }
  let end = start + 1;
  while (end < lines.length && !lines[end].startsWith('[')) {
    end += 1;
  }
  return {start, end};
}

function insertEntry(lines, section, entry) {
  const range = sectionRange(lines, section);
  if (range == null) {
    lines.push('', '[' + section + ']', '', entry);
    return;
  }
  let end = range.end;
  while (end > range.start + 1 && lines[end - 1] === '') {
    end -= 1;
  }
  lines.splice(end, 0, entry);
}

// Adds settings that project.godot doesn't set yet, leaving every other line as
// it was, so a project the developer already configured keeps its choices.
function addProjectSettings(godotRoot, additions) {
  const existing = readProjectSettings(godotRoot);
  const lines = readLines(godotRoot);
  for (const [name, value] of Object.entries(additions)) {
    if (!(name in existing)) {
      const {section, key} = splitName(name);
      insertEntry(lines, section, key + '=' + formatValue(value));
    }
  }
  writeLines(godotRoot, lines);
}

// Sets a setting to a value written in Godot's syntax, or removes it when the value is null.
function setProjectSetting(godotRoot, name, value) {
  const {section, key} = splitName(name);
  const lines = readLines(godotRoot);
  const range = sectionRange(lines, section);
  const index = range == null ? -1 : lines.slice(range.start, range.end).findIndex(line => line.startsWith(key + '='));
  if (index !== -1) {
    lines.splice(range.start + index, 1, ...(value == null ? [] : [key + '=' + value]));
  } else if (value != null) {
    insertEntry(lines, section, key + '=' + value);
  }
  writeLines(godotRoot, lines);
}

function resPath(godotRoot, resourcePath) {
  if (!resourcePath.startsWith('res://')) {
    throw new Error('Expected a res:// path: ' + resourcePath);
  }
  return path.join(godotRoot, resourcePath.slice('res://'.length));
}

function parseStringArray(value) {
  return [...String(value).matchAll(/"((?:[^"\\]|\\.)*)"/gs)].map(match => unescapeString(match[1]));
}

function loadGodotProject(start) {
  const godotRoot = findGodotRoot(start);
  if (godotRoot == null) {
    return null;
  }
  const settings = {...SETTING_DEFAULTS, ...readProjectSettings(godotRoot)};
  return {
    godotRoot,
    jsRoot: resPath(godotRoot, settings['react_native/project/root']),
    bundlePath: resPath(godotRoot, settings['react_native/bundle/path']),
    entry: settings['react_native/dev_server/entry'],
    segments: parseStringArray(settings['react_native/bundle/segments']),
    devServer: {
      enabled: settings['react_native/dev_server/enabled'],
      host: settings['react_native/dev_server/host'],
      port: settings['react_native/dev_server/port'],
    },
  };
}

function ignoreNodeModules(jsRoot) {
  const nodeModules = path.join(jsRoot, 'node_modules');
  const marker = path.join(nodeModules, '.gdignore');
  if (fs.existsSync(nodeModules) && !fs.existsSync(marker)) {
    fs.writeFileSync(marker, '');
  }
}

module.exports = {
  addProjectSettings,
  findGodotRoot,
  ignoreNodeModules,
  loadGodotProject,
  readProjectSettings,
  resPath,
  setProjectSetting,
};

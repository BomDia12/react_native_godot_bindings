'use strict';

const crypto = require('crypto');
const fs = require('fs');
const path = require('path');
const {spawnSync} = require('child_process');
const {Readable} = require('stream');
const {pipeline} = require('stream/promises');

// fetch says only that it failed, and keeps why in the cause.
function downloadError(url, error) {
  return new Error(`Downloading ${url} failed: ${error.cause?.message || error.cause?.code || error.message}.`, {cause: error});
}

// Downloads a file that godot-platform.json names and checks its SHA-512.
async function download({url, sha512}, file) {
  console.info('Downloading ' + url);
  const response = await fetch(url).catch(error => {
    throw downloadError(url, error);
  });
  if (!response.ok) {
    const hint = response.status === 404 ? ' Preview builds expire, so use a newer godot-react-native.' : '';
    throw new Error(`Downloading ${url} failed: HTTP ${response.status}.${hint}`);
  }
  const hash = crypto.createHash('sha512');
  const hashed = async function* (chunks) {
    for await (const chunk of chunks) {
      hash.update(chunk);
      yield chunk;
    }
  };
  await pipeline(Readable.fromWeb(response.body), hashed, fs.createWriteStream(file)).catch(error => {
    throw downloadError(url, error);
  });
  const digest = hash.digest('hex');
  if (digest !== sha512) {
    throw new Error(`${url} isn't the file this godot-react-native was released with: its SHA-512 is ${digest}.`);
  }
}

function extractZip(archive, destination) {
  fs.mkdirSync(destination, {recursive: true});
  // Windows and macOS ship bsdtar, which reads zip archives. Git for Windows puts GNU tar, which doesn't, first in PATH.
  const extractors = {
    win32: [[path.join(process.env.SystemRoot ?? 'C:\\Windows', 'System32', 'tar.exe'), ['-xf', archive, '-C', destination]]],
    darwin: [['tar', ['-xf', archive, '-C', destination]]],
  };
  const candidates = extractors[process.platform] ?? [
    ['unzip', ['-q', archive, '-d', destination]],
    ['python3', ['-m', 'zipfile', '-e', archive, destination]],
  ];
  for (const [command, args] of candidates) {
    const result = spawnSync(command, args, {stdio: 'inherit'});
    if (result.status === 0) {
      return;
    }
    if (result.error?.code !== 'ENOENT') {
      throw new Error('Could not extract ' + archive);
    }
  }
  throw new Error(`Extracting ${archive} needs ${candidates.map(([command]) => command).join(' or ')}.`);
}

// Runs a task with a temporary directory beside the task's output, so finished files move there with a rename.
async function withStaging(parent, task) {
  fs.mkdirSync(parent, {recursive: true});
  const staging = fs.mkdtempSync(path.join(parent, '.godot-react-native-'));
  try {
    return await task(staging);
  } finally {
    fs.rmSync(staging, {recursive: true, force: true});
  }
}

module.exports = {download, extractZip, withStaging};

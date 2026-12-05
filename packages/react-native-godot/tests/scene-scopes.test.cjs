'use strict';

const test = require('node:test');
const assert = require('node:assert/strict');
const path = require('node:path');
const {pathToFileURL} = require('node:url');

const scopesUrl = pathToFileURL(path.resolve(__dirname, '../src/scene-scopes.js')).href;

function recordingNative() {
  const native = {
    calls: [],
    emit: null,
    onChanged(callback) {
      native.calls.push('subscribe');
      native.emit = callback;
      return {
        remove() {
          native.calls.push('unsubscribe');
          native.emit = null;
        },
      };
    },
  };
  for (const name of ['watch', 'unwatch', 'listen', 'unlisten', 'watchModule', 'unwatchModule', 'listenModule', 'unlistenModule']) {
    native[name] = id => native.calls.push(`${name} ${id}`);
  }
  return native;
}

async function scopesOver(native) {
  const {createSceneScopes} = await import(scopesUrl);
  return createSceneScopes(native);
}

test('a scope watches and listens once however many hooks follow it', async () => {
  const native = recordingNative();
  const scopes = await scopesOver(native);
  const first = scopes.watchRoot(11, () => {});
  const second = scopes.watchRoot(11, () => {});
  const listener = scopes.listenRoot(11, () => {});
  const otherListener = scopes.listenRoot(11, () => {});
  first.remove();
  first.remove();
  listener.remove();
  assert.deepEqual(native.calls, ['subscribe', 'watch 11', 'listen 11']);
  second.remove();
  otherListener.remove();
  assert.deepEqual(native.calls, ['subscribe', 'watch 11', 'listen 11', 'unwatch 11', 'unlisten 11', 'unsubscribe']);
});

test('snapshots reach watchers and listeners, other changes only listeners, of their own scope', async () => {
  const native = recordingNative();
  const scopes = await scopesOver(native);
  const watched = [];
  const listened = [];
  const module = [];
  scopes.watchRoot(11, change => watched.push(change.sequence));
  scopes.listenRoot(11, change => listened.push(change.sequence));
  scopes.listenModule('Scoreboard', change => module.push(change.sequence));
  native.emit({rootTag: 11, event: 'snapshot', sequence: 1});
  native.emit({rootTag: 11, event: 'updated', sequence: 2});
  native.emit({rootTag: 21, event: 'snapshot', sequence: 3});
  native.emit({module: 'Scoreboard', event: 'scored', sequence: 4});
  assert.deepEqual(watched, [1]);
  assert.deepEqual(listened, [1, 2]);
  assert.deepEqual(module, [4]);
  assert.deepEqual(native.calls, ['subscribe', 'watch 11', 'listen 11', 'listenModule Scoreboard']);
});

test('a late watcher receives the latest snapshot, which is gone once the last watcher leaves', async () => {
  const native = recordingNative();
  const scopes = await scopesOver(native);
  const first = scopes.watchRoot(11, () => {});
  const listener = scopes.listenRoot(11, () => {});
  native.emit({rootTag: 11, event: 'snapshot', sequence: 5});
  const late = [];
  const second = scopes.watchRoot(11, change => late.push(change.sequence));
  assert.deepEqual(late, []);
  await Promise.resolve();
  assert.deepEqual(late, [5]);
  first.remove();
  second.remove();
  const after = [];
  scopes.watchRoot(11, change => after.push(change.sequence));
  assert.deepEqual(after, []);
  assert.deepEqual(native.calls, ['subscribe', 'watch 11', 'listen 11', 'unwatch 11', 'watch 11']);
  listener.remove();
});

test('a snapshot that arrives while nobody watches is not replayed', async () => {
  const native = recordingNative();
  const scopes = await scopesOver(native);
  scopes.listenRoot(11, () => {});
  scopes.watchRoot(11, () => {}).remove();
  native.emit({rootTag: 11, event: 'snapshot', sequence: 5});
  scopes.watchRoot(11, () => {});
  const late = [];
  scopes.watchRoot(11, change => late.push(change.sequence));
  await Promise.resolve();
  assert.deepEqual(late, []);
});

test('a watcher removed before its replay receives nothing', async () => {
  const native = recordingNative();
  const scopes = await scopesOver(native);
  scopes.watchRoot(11, () => {});
  native.emit({rootTag: 11, event: 'snapshot', sequence: 5});
  const late = [];
  scopes.watchRoot(11, change => late.push(change.sequence)).remove();
  await Promise.resolve();
  assert.deepEqual(late, []);
});

test('a callback removed during a change still lets the others run', async () => {
  const native = recordingNative();
  const scopes = await scopesOver(native);
  const received = [];
  let second = null;
  scopes.listenRoot(11, () => {
    received.push('first');
    second.remove();
  });
  second = scopes.listenRoot(11, () => received.push('second'));
  native.emit({rootTag: 11, event: 'updated', sequence: 1});
  native.emit({rootTag: 11, event: 'updated', sequence: 2});
  assert.deepEqual(received, ['first', 'second', 'first']);
});

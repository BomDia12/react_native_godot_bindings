'use strict';

const NATIVE = {
  root: {watchers: ['watch', 'unwatch'], listeners: ['listen', 'unlisten']},
  module: {watchers: ['watchModule', 'unwatchModule'], listeners: ['listenModule', 'unlistenModule']},
};

// Every hook and listener shares one subscription to the native changes, so
// each change is converted once and routed by scope. A scope watches its
// snapshots while it has watchers and listens to its signals while it has
// listeners.
export function createSceneScopes(native) {
  const scopes = new Map();
  let subscription = null;

  function dispatch(change) {
    const scope = scopes.get(change.module != null ? `module:${change.module}` : `root:${change.rootTag}`);
    if (scope === undefined) {
      return;
    }
    if (change.event === 'snapshot' && scope.watchers.size > 0) {
      scope.latest = change;
      [...scope.watchers].forEach(callback => callback(change));
    }
    [...scope.listeners].forEach(callback => callback(change));
  }

  function follow(kind, id, role, callback) {
    const key = `${kind}:${id}`;
    let scope = scopes.get(key);
    if (scope === undefined) {
      scope = {watchers: new Set(), listeners: new Set(), latest: null};
      scopes.set(key, scope);
      subscription ??= native.onChanged(dispatch);
    }
    const [start, stop] = NATIVE[kind][role];
    const callbacks = scope[role];
    const entry = change => callback(change);
    callbacks.add(entry);
    if (callbacks.size === 1) {
      native[start](id);
    } else if (role === 'watchers' && scope.latest !== null) {
      queueMicrotask(() => callbacks.has(entry) && callback(scope.latest));
    }
    return {
      remove() {
        if (!callbacks.delete(entry)) {
          return;
        }
        if (callbacks.size === 0) {
          native[stop](id);
          if (role === 'watchers') {
            scope.latest = null;
          }
        }
        if (scope.watchers.size === 0 && scope.listeners.size === 0) {
          scopes.delete(key);
          if (scopes.size === 0) {
            subscription.remove();
            subscription = null;
          }
        }
      },
    };
  }

  return {
    watchRoot: (rootTag, callback) => follow('root', rootTag, 'watchers', callback),
    listenRoot: (rootTag, callback) => follow('root', rootTag, 'listeners', callback),
    watchModule: (name, callback) => follow('module', name, 'watchers', callback),
    listenModule: (name, callback) => follow('module', name, 'listeners', callback),
  };
}

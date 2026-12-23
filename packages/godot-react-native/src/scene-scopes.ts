import type {SceneChange, Spec} from '../specs/NativeGodotScene';

type Scope = {watchers: Set<SceneCallback>; listeners: Set<SceneCallback>; latest: SceneChange | null};
type SceneCallback = (change: SceneChange) => void;
type SceneSubscription = {remove(): void};

const NATIVE = {
  root: {watchers: ['watch', 'unwatch'], listeners: ['listen', 'unlisten']},
  module: {watchers: ['watchModule', 'unwatchModule'], listeners: ['listenModule', 'unlistenModule']},
} as const;

// Every hook and listener shares one subscription to the native changes, so
// each change is converted once and routed by scope. A scope watches its
// snapshots while it has watchers and listens to its signals while it has
// listeners.
export function createSceneScopes(native: Spec) {
  const scopes = new Map<string, Scope>();
  let subscription: SceneSubscription | null = null;

  function dispatch(change: SceneChange) {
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

  function follow(kind: 'root' | 'module', id: number | string, role: 'watchers' | 'listeners', callback: SceneCallback): SceneSubscription {
    const key = `${kind}:${id}`;
    const scope: Scope = scopes.get(key) ?? {watchers: new Set(), listeners: new Set(), latest: null};
    if (!scopes.has(key)) {
      scopes.set(key, scope);
      subscription ??= native.onChanged(dispatch);
    }
    const [start, stop] = NATIVE[kind][role].map(method => native[method] as (id: number | string) => void);
    const callbacks = scope[role];
    const entry = (change: SceneChange) => callback(change);
    callbacks.add(entry);
    if (callbacks.size === 1) {
      start(id);
    } else if (role === 'watchers' && scope.latest !== null) {
      queueMicrotask(() => callbacks.has(entry) && callback(scope.latest!));
    }
    return {
      remove() {
        if (!callbacks.delete(entry)) {
          return;
        }
        if (callbacks.size === 0) {
          stop(id);
          if (role === 'watchers') {
            scope.latest = null;
          }
        }
        if (scope.watchers.size === 0 && scope.listeners.size === 0) {
          scopes.delete(key);
          if (scopes.size === 0) {
            subscription?.remove();
            subscription = null;
          }
        }
      },
    };
  }

  return {
    watchRoot: (rootTag: number, callback: SceneCallback) => follow('root', rootTag, 'watchers', callback),
    listenRoot: (rootTag: number, callback: SceneCallback) => follow('root', rootTag, 'listeners', callback),
    watchModule: (name: string, callback: SceneCallback) => follow('module', name, 'watchers', callback),
    listenModule: (name: string, callback: SceneCallback) => follow('module', name, 'listeners', callback),
  };
}

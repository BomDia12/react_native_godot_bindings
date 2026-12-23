'use strict';

import {useEffect, useState} from 'react';
import NativeGodotScene from '../specs/NativeGodotScene';
import scopes from './shared-scene-scopes';

export const getBinding = rootTag => NativeGodotScene.getBinding(rootTag);
export const read = (rootTag, handle) => NativeGodotScene.read(rootTag, handle);
export const call = (rootTag, handle, command, args = []) => NativeGodotScene.call(rootTag, handle, command, args);
export const callAsync = (rootTag, handle, command, args = []) => NativeGodotScene.callAsync(rootTag, handle, command, args);
export const onChanged = (rootTag, callback) => scopes.listenRoot(rootTag, callback);

// Follows the root's snapshots, which arrive with "snapshot" changes: the
// latest one when watching starts, and one per Godot frame in which the
// binding changed.
export const watchSnapshots = (rootTag, callback) => scopes.watchRoot(rootTag, callback);

// The root's latest snapshot, or null until the first one arrives and while
// the root has no binding.
export function useGodotScene(rootTag) {
  const [state, setState] = useState(null);
  useEffect(() => {
    let sequence = -1;
    const subscription = watchSnapshots(rootTag, change => {
      if (change.sequence <= sequence) {
        return;
      }
      sequence = change.sequence;
      setState(change.ready && change.snapshot ? {rootTag, handle: change.binding, value: change.snapshot.payload, sequence: change.snapshot.sequence} : null);
    });
    return () => subscription.remove();
  }, [rootTag]);
  return state;
}

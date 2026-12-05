'use strict';

import {useEffect, useState} from 'react';
import NativeGodotScene from '../specs/NativeGodotScene';
import scopes from './shared-scene-scopes';

export const onModuleChanged = (name, callback) => scopes.listenModule(name, callback);

function moduleFor(name, ready, binding) {
  return {
    ready,
    read: () => NativeGodotScene.readModule(name, binding),
    call: (command, ...args) => NativeGodotScene.callModule(name, binding, command, args),
    callAsync: (command, ...args) => NativeGodotScene.callModuleAsync(name, binding, command, args),
    onChanged: callback => onModuleChanged(name, callback),
  };
}

// The GDScript object registered with ReactNativeHost.register_module(name).
// A module registered again later needs a fresh getGodotModule().
export function getGodotModule(name) {
  const {ready, binding} = NativeGodotScene.getModule(name);
  return moduleFor(name, ready, binding);
}

// The module and its latest snapshot, or null until the first snapshot arrives
// and while it isn't registered.
export function useGodotModule(name) {
  const [state, setState] = useState(null);
  useEffect(() => {
    let sequence = -1;
    const subscription = scopes.watchModule(name, change => {
      if (change.sequence <= sequence) {
        return;
      }
      sequence = change.sequence;
      setState(change.ready && change.snapshot ? {module: moduleFor(name, true, change.binding), value: change.snapshot.payload, sequence: change.snapshot.sequence} : null);
    });
    return () => subscription.remove();
  }, [name]);
  return state;
}

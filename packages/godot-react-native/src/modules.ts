import {useEffect, useState} from 'react';
import NativeGodotScene from '../specs/NativeGodotScene';
import type {GodotSceneChange} from './scene';
import scopes from './shared-scene-scopes';

export type GodotModule = {
  ready: boolean;
  read<T = unknown>(): {payload: T; sequence: number};
  call<T = unknown>(command: string, ...args: unknown[]): T;
  callAsync<T = unknown>(command: string, ...args: unknown[]): Promise<T>;
  onChanged(callback: (change: GodotSceneChange) => void): {remove(): void};
};

export function onModuleChanged(name: string, callback: (change: GodotSceneChange) => void): {remove(): void} {
  return scopes.listenModule(name, callback);
}

function moduleFor(name: string, ready: boolean, binding: string): GodotModule {
  return {
    ready,
    read: <T,>() => NativeGodotScene.readModule(name, binding) as {payload: T; sequence: number},
    call: <T,>(command: string, ...args: unknown[]) => NativeGodotScene.callModule(name, binding, command, args) as T,
    callAsync: <T,>(command: string, ...args: unknown[]) => NativeGodotScene.callModuleAsync(name, binding, command, args) as Promise<T>,
    onChanged: callback => onModuleChanged(name, callback),
  };
}

/**
 * The GDScript object registered with ReactNativeHost.register_module(name).
 * A module registered again later needs a fresh getGodotModule().
 */
export function getGodotModule(name: string): GodotModule {
  const {ready, binding} = NativeGodotScene.getModule(name);
  // Godot refuses the calls of a module that isn't registered, whose binding is null.
  return moduleFor(name, ready, binding as string);
}

type ModuleSnapshot<T> = {module: GodotModule; value: T; sequence: number};

/**
 * The module and its latest snapshot. Null until the module's first snapshot
 * arrives, the render after mounting, and while it isn't registered.
 */
export function useGodotModule<T = unknown>(name: string): ModuleSnapshot<T> | null {
  const [state, setState] = useState<ModuleSnapshot<T> | null>(null);
  useEffect(() => {
    let sequence = -1;
    const subscription = scopes.watchModule(name, change => {
      if (change.sequence <= sequence) {
        return;
      }
      sequence = change.sequence;
      setState(change.binding != null && change.snapshot ? {module: moduleFor(name, true, change.binding), value: change.snapshot.payload as T, sequence: change.snapshot.sequence} : null);
    });
    return () => subscription.remove();
  }, [name]);
  return state;
}

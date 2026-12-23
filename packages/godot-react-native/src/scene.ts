import {useEffect, useState} from 'react';
import NativeGodotScene from '../specs/NativeGodotScene';
import type {GodotSceneSnapshot} from './godot';
import {toRootTag} from './root-tag';
import scopes from './shared-scene-scopes';

export type GodotSceneChange = {
  rootTag?: number;
  module?: string;
  binding: string | null;
  ready: boolean;
  sequence: number;
  event: string;
  payload?: unknown;
  /** A "snapshot" change of a watched root carries its snapshot, or the error that kept it from being read. */
  snapshot?: {sequence: number; payload: unknown};
  error?: {code: string; message: string};
};

/**
 * getBinding, read and call wait for Godot's main thread, which answers at its
 * next drain point, up to a frame later, and at once while a frame waits for
 * React work before it draws. Prefer callAsync and useGodotScene.
 */
export function getBinding(rootTag: number): {ready: boolean; binding: string | null; sequence: number} {
  return NativeGodotScene.getBinding(toRootTag(rootTag));
}

/** Waits for Godot's main thread, as getBinding does. */
export function read<T = unknown>(rootTag: number, handle: string): {payload: T; sequence: number} {
  return NativeGodotScene.read(toRootTag(rootTag), handle) as {payload: T; sequence: number};
}

/** Waits for Godot's main thread, as getBinding does. */
export function call<T = unknown>(rootTag: number, handle: string, command: string, args: readonly unknown[] = []): T {
  return NativeGodotScene.call(toRootTag(rootTag), handle, command, args as unknown[]) as T;
}

export function callAsync<T = unknown>(rootTag: number, handle: string, command: string, args: readonly unknown[] = []): Promise<T> {
  return NativeGodotScene.callAsync(toRootTag(rootTag), handle, command, args as unknown[]) as Promise<T>;
}

export function onChanged(rootTag: number, callback: (change: GodotSceneChange) => void): {remove(): void} {
  return scopes.listenRoot(rootTag, callback);
}

/**
 * Calls back with every "snapshot" change of the root while subscribed: one per
 * Godot frame in which the binding changed, starting soon after subscribing with
 * the latest one when another subscriber already has it.
 */
export function watchSnapshots(rootTag: number, callback: (change: GodotSceneChange) => void): {remove(): void} {
  return scopes.watchRoot(rootTag, callback);
}

/**
 * The root's latest snapshot. Null until the first one arrives, the render after
 * mounting, and while the root has no binding. Reading it makes no synchronous
 * call into Godot.
 */
export function useGodotScene<T = unknown>(rootTag: number): GodotSceneSnapshot<T> | null {
  const [state, setState] = useState<GodotSceneSnapshot<T> | null>(null);
  useEffect(() => {
    let sequence = -1;
    const subscription = watchSnapshots(rootTag, change => {
      if (change.sequence <= sequence) {
        return;
      }
      sequence = change.sequence;
      setState(change.binding != null && change.snapshot ? {rootTag, handle: change.binding, value: change.snapshot.payload as T, sequence: change.snapshot.sequence} : null);
    });
    return () => subscription.remove();
  }, [rootTag]);
  return state;
}

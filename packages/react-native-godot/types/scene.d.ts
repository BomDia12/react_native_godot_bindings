import type {GodotSceneSnapshot} from '../godot';

export type GodotSceneChange = {
  rootTag?: number;
  module?: string;
  binding: string | null;
  ready: boolean;
  sequence: number;
  event: string;
  payload?: unknown;
  // A "snapshot" change of a watched root carries its snapshot, or the error
  // that kept it from being read.
  snapshot?: {sequence: number; payload: unknown};
  error?: {code: string; message: string};
};

// Null until the first snapshot arrives, the render after mounting, and while
// the root has no binding. Reading it makes no synchronous call into Godot.
export function useGodotScene<T = unknown>(rootTag: number): GodotSceneSnapshot<T> | null;
// Calls back with every "snapshot" change of the root while subscribed, starting
// soon after subscribing with the latest one when another subscriber already has it.
export function watchSnapshots(rootTag: number, callback: (change: GodotSceneChange) => void): {remove(): void};
// getBinding, read and call wait for Godot's main thread, which answers at its
// next drain point, up to a frame later, and at once while a frame waits for
// React work before it draws. Prefer callAsync and useGodotScene.
export function getBinding(rootTag: number): {ready: boolean; binding: string | null; sequence: number; capability?: string; schemaVersion?: number};
export function read<T = unknown>(rootTag: number, handle: string): {payload: T; sequence: number};
export function call<T = unknown>(rootTag: number, handle: string, command: string, args?: readonly unknown[]): T;
export function callAsync<T = unknown>(rootTag: number, handle: string, command: string, args?: readonly unknown[]): Promise<T>;
export function onChanged(rootTag: number, callback: (change: GodotSceneChange) => void): {remove(): void};

/**
 * @flow strict
 * @format
 */

import type {RootTag, TurboModule} from 'react-native/Libraries/TurboModule/RCTExport';
import type {EventEmitter, UnsafeMixed, UnsafeObject} from 'react-native/Libraries/Types/CodegenTypes';

import * as TurboModuleRegistry from 'react-native/Libraries/TurboModule/TurboModuleRegistry';

export type SceneBinding = {
  ready: boolean,
  binding: ?string,
  sequence: number,
  capability?: string,
  schemaVersion?: number,
};

export type SceneSnapshot = {
  sequence: number,
  payload: UnsafeMixed,
};

export type SceneError = {
  code: string,
  message: string,
};

// A change carries the rootTag of a root binding or the module name of an
// application module. A watched scope's "snapshot" change carries its snapshot,
// or the error that kept it from being read.
export type SceneChange = {
  rootTag?: number,
  module?: string,
  binding: ?string,
  ready: boolean,
  sequence: number,
  event: string,
  payload?: UnsafeObject,
  snapshot?: SceneSnapshot,
  error?: SceneError,
};

export interface Spec extends TurboModule {
  +getBinding: (rootTag: RootTag) => SceneBinding;
  +read: (rootTag: RootTag, binding: string) => UnsafeObject;
  +call: (rootTag: RootTag, binding: string, command: string, args: Array<UnsafeMixed>) => UnsafeMixed;
  +callAsync: (rootTag: RootTag, binding: string, command: string, args: Array<UnsafeMixed>) => Promise<UnsafeMixed>;
  +getModule: (name: string) => SceneBinding;
  +readModule: (name: string, binding: string) => UnsafeObject;
  +callModule: (name: string, binding: string, command: string, args: Array<UnsafeMixed>) => UnsafeMixed;
  +callModuleAsync: (name: string, binding: string, command: string, args: Array<UnsafeMixed>) => Promise<UnsafeMixed>;
  +watch: (rootTag: RootTag) => void;
  +unwatch: (rootTag: RootTag) => void;
  +watchModule: (name: string) => void;
  +unwatchModule: (name: string) => void;
  +listen: (rootTag: RootTag) => void;
  +unlisten: (rootTag: RootTag) => void;
  +listenModule: (name: string) => void;
  +unlistenModule: (name: string) => void;
  +onChanged: EventEmitter<SceneChange>;
}

export default (TurboModuleRegistry.getEnforcing<Spec>('GodotSceneCxx'): Spec);

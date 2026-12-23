import type {CodegenTypes, RootTag, TurboModule} from 'react-native';
import {TurboModuleRegistry} from 'react-native';

export type SceneBinding = {
  ready: boolean;
  binding: string | null;
  sequence: number;
};

export type SceneSnapshot = {
  sequence: number;
  payload: CodegenTypes.UnsafeMixed;
};

export type SceneError = {
  code: string;
  message: string;
};

// A change carries the rootTag of a root binding or the module name of an
// application module. A watched scope's "snapshot" change carries its snapshot,
// or the error that kept it from being read.
export type SceneChange = {
  rootTag?: number;
  module?: string;
  binding: string | null;
  ready: boolean;
  sequence: number;
  event: string;
  payload?: CodegenTypes.UnsafeObject;
  snapshot?: SceneSnapshot;
  error?: SceneError;
};

export interface Spec extends TurboModule {
  readonly getBinding: (rootTag: RootTag) => SceneBinding;
  readonly read: (rootTag: RootTag, binding: string) => CodegenTypes.UnsafeObject;
  readonly call: (rootTag: RootTag, binding: string, command: string, args: Array<CodegenTypes.UnsafeMixed>) => CodegenTypes.UnsafeMixed;
  readonly callAsync: (rootTag: RootTag, binding: string, command: string, args: Array<CodegenTypes.UnsafeMixed>) => Promise<CodegenTypes.UnsafeMixed>;
  readonly getModule: (name: string) => SceneBinding;
  readonly readModule: (name: string, binding: string) => CodegenTypes.UnsafeObject;
  readonly callModule: (name: string, binding: string, command: string, args: Array<CodegenTypes.UnsafeMixed>) => CodegenTypes.UnsafeMixed;
  readonly callModuleAsync: (name: string, binding: string, command: string, args: Array<CodegenTypes.UnsafeMixed>) => Promise<CodegenTypes.UnsafeMixed>;
  readonly watch: (rootTag: RootTag) => void;
  readonly unwatch: (rootTag: RootTag) => void;
  readonly watchModule: (name: string) => void;
  readonly unwatchModule: (name: string) => void;
  readonly listen: (rootTag: RootTag) => void;
  readonly unlisten: (rootTag: RootTag) => void;
  readonly listenModule: (name: string) => void;
  readonly unlistenModule: (name: string) => void;
  readonly onChanged: CodegenTypes.EventEmitter<SceneChange>;
}

export default TurboModuleRegistry.getEnforcing<Spec>('GodotSceneCxx');

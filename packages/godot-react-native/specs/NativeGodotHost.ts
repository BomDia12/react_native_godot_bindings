import type {CodegenTypes, RootTag, TurboModule} from 'react-native';
import {TurboModuleRegistry} from 'react-native';

export type SafeAreaInsets = {
  top: number;
  left: number;
  bottom: number;
  right: number;
};

export type RootState = {
  visible: boolean;
  processing: boolean;
  focused: boolean;
  safeAreaInsets: SafeAreaInsets;
};

export type RootStateChange = {
  rootTag: number;
  visible: boolean;
  processing: boolean;
  focused: boolean;
  safeAreaInsets: SafeAreaInsets;
};

// A message for one root carries its tag; an application message carries null.
export type GodotMessage = {
  rootTag: number | null;
  name: string;
  payload?: CodegenTypes.UnsafeMixed;
};

export interface Spec extends TurboModule {
  readonly getRootState: (rootTag: RootTag) => RootState;
  readonly setBackHandlerEnabled: (enabled: boolean) => void;
  readonly postMessage: (rootTag: number | null, name: string, payload: CodegenTypes.UnsafeMixed) => void;
  readonly invokeDefaultBackPressHandler: () => void;
  readonly onRootStateChanged: CodegenTypes.EventEmitter<RootStateChange>;
  readonly onMessage: CodegenTypes.EventEmitter<GodotMessage>;
  readonly onDragChanged: CodegenTypes.EventEmitter<CodegenTypes.UnsafeMixed>;
}

export default TurboModuleRegistry.getEnforcing<Spec>('GodotHostCxx');

import type {CodegenTypes, TurboModule} from 'react-native';
import {TurboModuleRegistry} from 'react-native';

export interface Spec extends TurboModule {
  readonly watchAction: (name: string) => void;
  readonly unwatchAction: (name: string) => void;
  readonly getActions: () => CodegenTypes.UnsafeMixed;
  readonly getActionEvents: (name: string) => CodegenTypes.UnsafeMixed;
  readonly setActionEvents: (name: string, events: CodegenTypes.UnsafeMixed) => void;
  readonly resetAction: (name: string) => void;
  readonly captureNextEvent: (devices: CodegenTypes.UnsafeMixed) => Promise<CodegenTypes.UnsafeMixed>;
  readonly cancelCapture: () => void;
  readonly getLastDevice: () => string;
  readonly getJoypads: () => CodegenTypes.UnsafeMixed;
  readonly vibrateJoypad: (device: number, weak: number, strong: number, durationMs: number) => void;
  readonly stopJoypadVibration: (device: number) => void;
  readonly onAction: CodegenTypes.EventEmitter<CodegenTypes.UnsafeMixed>;
  readonly onLastDeviceChanged: CodegenTypes.EventEmitter<string>;
  readonly onJoypadsChanged: CodegenTypes.EventEmitter<CodegenTypes.UnsafeMixed>;
}

export default TurboModuleRegistry.getEnforcing<Spec>('GodotInputCxx');

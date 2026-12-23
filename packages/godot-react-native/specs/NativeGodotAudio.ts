import type {CodegenTypes, TurboModule} from 'react-native';
import {TurboModuleRegistry} from 'react-native';

export interface Spec extends TurboModule {
  readonly play: (source: string, bus: string, volumeDb: number, pitchScale: number) => void;
  readonly preload: (sources: CodegenTypes.UnsafeMixed) => Promise<void>;
  readonly stopAll: (bus: string | null) => void;
  readonly getBuses: () => CodegenTypes.UnsafeMixed;
  readonly setBusVolume: (name: string, linear: number) => void;
  readonly setBusMute: (name: string, muted: boolean) => void;
  readonly onBusesChanged: CodegenTypes.EventEmitter<CodegenTypes.UnsafeMixed>;
}

export default TurboModuleRegistry.getEnforcing<Spec>('GodotAudioCxx');

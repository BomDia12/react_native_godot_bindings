import type {ComponentType, RefAttributes} from 'react';
import type {HostInstance, NativeSyntheticEvent, ViewProps} from 'react-native';
import NativeGodotScene from '../specs/GodotSceneNativeComponent';
import './godot';

export type GodotSceneProps = ViewProps & {
  /** A res:// path to a PackedScene. */
  source: string;
  onLoad?: (event: NativeSyntheticEvent<{}>) => void;
  onError?: (event: NativeSyntheticEvent<{message: string}>) => void;
};

const GodotScene: ComponentType<GodotSceneProps & RefAttributes<HostInstance>> = NativeGodotScene;
export default GodotScene;

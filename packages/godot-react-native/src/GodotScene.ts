import type {ComponentType} from 'react';
import type {NativeSyntheticEvent, ViewProps} from 'react-native';
import NativeGodotScene from '../specs/GodotSceneNativeComponent';
import './godot';

export type GodotSceneProps = ViewProps & {
  /** A res:// path to a PackedScene. */
  source: string;
  onLoad?: (event: NativeSyntheticEvent<{}>) => void;
  onError?: (event: NativeSyntheticEvent<{message: string}>) => void;
};

const GodotScene: ComponentType<GodotSceneProps> = NativeGodotScene;
export default GodotScene;

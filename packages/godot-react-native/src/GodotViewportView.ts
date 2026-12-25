import type {ComponentType, RefAttributes} from 'react';
import type {HostInstance, NativeSyntheticEvent, ViewProps} from 'react-native';
import NativeGodotViewportView from '../specs/GodotViewportViewNativeComponent';
import './godot';

export type GodotViewportViewProps = ViewProps & {
  /** A name given to ReactNativeHost.register_viewport. */
  viewport: string;
  resizeMode?: 'cover' | 'contain' | 'stretch' | 'center' | 'repeat';
  /** Keeps the viewport's size at the view's size in pixels. */
  matchSize?: boolean;
  /** Sends pointer and key input on to the viewport. */
  forwardInput?: boolean;
  onLoad?: (event: NativeSyntheticEvent<null>) => void;
  onError?: (event: NativeSyntheticEvent<{message: string}>) => void;
};

const GodotViewportView: ComponentType<GodotViewportViewProps & RefAttributes<HostInstance>> = NativeGodotViewportView;
export default GodotViewportView;

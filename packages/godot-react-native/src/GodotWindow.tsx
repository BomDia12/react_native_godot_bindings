import React, {type ComponentType, type RefAttributes} from 'react';
import type {HostInstance, NativeSyntheticEvent, ViewProps} from 'react-native';
import NativeGodotWindow from '../specs/GodotWindowNativeComponent';
import './godot';

export type GodotWindowProps = ViewProps & {
  title?: string;
  width?: number;
  height?: number;
  visible?: boolean;
  onShow?: (event: NativeSyntheticEvent<null>) => void;
  onDismiss?: (event: NativeSyntheticEvent<null>) => void;
  onRequestClose?: (event: NativeSyntheticEvent<null>) => void;
  onResize?: (event: NativeSyntheticEvent<{width: number; height: number}>) => void;
};

const GodotWindow: ComponentType<GodotWindowProps & RefAttributes<HostInstance>> = React.forwardRef<HostInstance, GodotWindowProps>(function GodotWindow(
  {width = 640, height = 480, ...props},
  ref,
) {
  return <NativeGodotWindow {...props} ref={ref} windowWidth={width} windowHeight={height} />;
});
export default GodotWindow;

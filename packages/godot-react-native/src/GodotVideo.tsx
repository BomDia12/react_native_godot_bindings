import React, {type ComponentType, type RefAttributes} from 'react';
import type {HostInstance, NativeSyntheticEvent, ViewProps} from 'react-native';
import NativeGodotVideo, {Commands} from '../specs/GodotVideoNativeComponent';
import {godotResourcePath} from './asset-source';
import './godot';

export type GodotVideoProps = ViewProps & {
  /** A res:// path to a VideoStream, or a required asset. */
  source: string | number;
  autoplay?: boolean;
  paused?: boolean;
  loop?: boolean;
  volume?: number;
  bus?: string;
  expand?: boolean;
  onLoad?: (event: NativeSyntheticEvent<null>) => void;
  onEnd?: (event: NativeSyntheticEvent<null>) => void;
  onError?: (event: NativeSyntheticEvent<{message: string}>) => void;
};

const GodotVideo: ComponentType<GodotVideoProps & RefAttributes<HostInstance>> = React.forwardRef<HostInstance, GodotVideoProps>(function GodotVideo(
  {source, ...props},
  ref,
) {
  return <NativeGodotVideo {...props} ref={ref} source={godotResourcePath(source)} />;
});
export default GodotVideo;
export const GodotVideoCommands: {
  play(view: HostInstance): void;
  seek(view: HostInstance, seconds: number): void;
} = Commands;

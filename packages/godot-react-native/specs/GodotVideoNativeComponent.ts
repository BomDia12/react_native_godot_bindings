import type * as React from 'react';
import type {CodegenTypes, HostComponent, ViewProps} from 'react-native';
import {codegenNativeCommands, codegenNativeComponent} from 'react-native';

type ErrorEvent = {
  message: string;
};

interface NativeProps extends ViewProps {
  source: string;
  autoplay?: CodegenTypes.WithDefault<boolean, false>;
  paused?: CodegenTypes.WithDefault<boolean, false>;
  loop?: CodegenTypes.WithDefault<boolean, false>;
  volume?: CodegenTypes.WithDefault<CodegenTypes.Double, 1>;
  bus?: CodegenTypes.WithDefault<string, 'Master'>;
  expand?: CodegenTypes.WithDefault<boolean, true>;
  onLoad?: CodegenTypes.DirectEventHandler<null>;
  onEnd?: CodegenTypes.DirectEventHandler<null>;
  onError?: CodegenTypes.DirectEventHandler<ErrorEvent>;
}

type NativeType = HostComponent<NativeProps>;

interface NativeCommands {
  readonly play: (viewRef: React.ElementRef<NativeType>) => void;
  readonly seek: (viewRef: React.ElementRef<NativeType>, seconds: CodegenTypes.Double) => void;
}

export const Commands: NativeCommands = codegenNativeCommands<NativeCommands>({
  supportedCommands: ['play', 'seek'],
});

export default codegenNativeComponent<NativeProps>('GodotVideo') as NativeType;

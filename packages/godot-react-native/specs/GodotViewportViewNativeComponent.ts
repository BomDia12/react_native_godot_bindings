import type {CodegenTypes, HostComponent, ViewProps} from 'react-native';
import {codegenNativeComponent} from 'react-native';

type ErrorEvent = {
  message: string;
};

interface NativeProps extends ViewProps {
  viewport: string;
  resizeMode?: CodegenTypes.WithDefault<'cover' | 'contain' | 'stretch' | 'center' | 'repeat', 'cover'>;
  matchSize?: CodegenTypes.WithDefault<boolean, false>;
  forwardInput?: CodegenTypes.WithDefault<boolean, false>;
  onLoad?: CodegenTypes.DirectEventHandler<null>;
  onError?: CodegenTypes.DirectEventHandler<ErrorEvent>;
}

export default codegenNativeComponent<NativeProps>('GodotViewportView') as HostComponent<NativeProps>;

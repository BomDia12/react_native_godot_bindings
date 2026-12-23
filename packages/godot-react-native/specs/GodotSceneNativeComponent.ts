import type {CodegenTypes, HostComponent, ViewProps} from 'react-native';
import {codegenNativeComponent} from 'react-native';

type LoadErrorEvent = {
  message: string;
};

interface NativeProps extends ViewProps {
  source: string;
  onLoad?: CodegenTypes.DirectEventHandler<{}>;
  onError?: CodegenTypes.DirectEventHandler<LoadErrorEvent>;
}

export default codegenNativeComponent<NativeProps>('GodotScene') as HostComponent<NativeProps>;

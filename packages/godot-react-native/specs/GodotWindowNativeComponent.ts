import type {CodegenTypes, HostComponent, ViewProps} from 'react-native';
import {codegenNativeComponent} from 'react-native';

type ResizeEvent = {
  width: CodegenTypes.Double;
  height: CodegenTypes.Double;
};

interface NativeProps extends ViewProps {
  title?: CodegenTypes.WithDefault<string, 'React Native'>;
  windowWidth?: CodegenTypes.WithDefault<CodegenTypes.Double, 640>;
  windowHeight?: CodegenTypes.WithDefault<CodegenTypes.Double, 480>;
  visible?: CodegenTypes.WithDefault<boolean, true>;
  onShow?: CodegenTypes.DirectEventHandler<null>;
  onDismiss?: CodegenTypes.DirectEventHandler<null>;
  onRequestClose?: CodegenTypes.DirectEventHandler<null>;
  onResize?: CodegenTypes.DirectEventHandler<ResizeEvent>;
}

export default codegenNativeComponent<NativeProps>('GodotWindow', {
  interfaceOnly: true,
}) as HostComponent<NativeProps>;

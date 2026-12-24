import type {CodegenTypes, HostComponent, ViewProps} from 'react-native';
import {codegenNativeComponent} from 'react-native';

interface NativeProps extends ViewProps {
  value?: CodegenTypes.Double;
  minimumValue?: CodegenTypes.Double;
  maximumValue?: CodegenTypes.WithDefault<CodegenTypes.Double, 100>;
  step?: CodegenTypes.Double;
  fillMode?: CodegenTypes.WithDefault<'beginToEnd' | 'endToBegin' | 'topToBottom' | 'bottomToTop', 'beginToEnd'>;
  showPercentage?: CodegenTypes.WithDefault<boolean, false>;
}

export default codegenNativeComponent<NativeProps>('GodotProgressBar', {
  interfaceOnly: true,
}) as HostComponent<NativeProps>;

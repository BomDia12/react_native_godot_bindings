import type {CodegenTypes, ColorValue, HostComponent, ImageSource, ViewProps} from 'react-native';
import {codegenNativeComponent} from 'react-native';

interface NativeProps extends ViewProps {
  value?: CodegenTypes.Double;
  minimumValue?: CodegenTypes.Double;
  maximumValue?: CodegenTypes.WithDefault<CodegenTypes.Double, 100>;
  step?: CodegenTypes.Double;
  fillMode?: CodegenTypes.WithDefault<
    | 'leftToRight'
    | 'rightToLeft'
    | 'topToBottom'
    | 'bottomToTop'
    | 'clockwise'
    | 'counterClockwise'
    | 'bilinearLeftAndRight'
    | 'bilinearTopAndBottom'
    | 'clockwiseAndCounterClockwise',
    'leftToRight'
  >;
  underTexture?: ImageSource;
  progressTexture?: ImageSource;
  overTexture?: ImageSource;
  underTint?: ColorValue;
  progressTint?: ColorValue;
  overTint?: ColorValue;
  radialInitialAngle?: CodegenTypes.Double;
  radialFillDegrees?: CodegenTypes.WithDefault<CodegenTypes.Double, 360>;
  radialCenterOffsetX?: CodegenTypes.Double;
  radialCenterOffsetY?: CodegenTypes.Double;
  nineSliceStretch?: CodegenTypes.WithDefault<boolean, false>;
  stretchMarginLeft?: CodegenTypes.Int32;
  stretchMarginTop?: CodegenTypes.Int32;
  stretchMarginRight?: CodegenTypes.Int32;
  stretchMarginBottom?: CodegenTypes.Int32;
}

export default codegenNativeComponent<NativeProps>('GodotTextureProgressBar') as HostComponent<NativeProps>;

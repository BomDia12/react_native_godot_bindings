import React, {type ComponentType, type RefAttributes} from 'react';
import type {ColorValue, HostInstance, ImageSourcePropType, ViewProps} from 'react-native';
import resolveAssetSource from 'react-native/Libraries/Image/resolveAssetSource';
import NativeGodotTextureProgressBar from '../specs/GodotTextureProgressBarNativeComponent';
import './godot';

export type GodotTextureProgressBarProps = ViewProps & {
  value?: number;
  minimumValue?: number;
  maximumValue?: number;
  step?: number;
  fillMode?:
    | 'leftToRight'
    | 'rightToLeft'
    | 'topToBottom'
    | 'bottomToTop'
    | 'clockwise'
    | 'counterClockwise'
    | 'bilinearLeftAndRight'
    | 'bilinearTopAndBottom'
    | 'clockwiseAndCounterClockwise';
  underTexture?: ImageSourcePropType;
  progressTexture?: ImageSourcePropType;
  overTexture?: ImageSourcePropType;
  underTint?: ColorValue;
  progressTint?: ColorValue;
  overTint?: ColorValue;
  radialInitialAngle?: number;
  radialFillDegrees?: number;
  radialCenterOffset?: {x: number; y: number};
  nineSliceStretch?: boolean;
  stretchMargins?: {left?: number; top?: number; right?: number; bottom?: number};
};

const GodotTextureProgressBar: ComponentType<GodotTextureProgressBarProps & RefAttributes<HostInstance>> = React.forwardRef<HostInstance, GodotTextureProgressBarProps>(function GodotTextureProgressBar(
  {underTexture, progressTexture, overTexture, radialCenterOffset, stretchMargins, ...props},
  ref,
) {
  return (
    <NativeGodotTextureProgressBar
      {...props}
      ref={ref}
      underTexture={resolveAssetSource(underTexture)}
      progressTexture={resolveAssetSource(progressTexture)}
      overTexture={resolveAssetSource(overTexture)}
      radialCenterOffsetX={radialCenterOffset?.x}
      radialCenterOffsetY={radialCenterOffset?.y}
      stretchMarginLeft={stretchMargins?.left}
      stretchMarginTop={stretchMargins?.top}
      stretchMarginRight={stretchMargins?.right}
      stretchMarginBottom={stretchMargins?.bottom}
    />
  );
});

export default GodotTextureProgressBar;

import type {ComponentType} from 'react';
import type {ViewProps} from 'react-native';
import NativeGodotProgressBar from '../specs/GodotProgressBarNativeComponent';
import './godot';

export type GodotProgressBarProps = ViewProps & {
  value?: number;
  minimumValue?: number;
  maximumValue?: number;
  step?: number;
  fillMode?: 'beginToEnd' | 'endToBegin' | 'topToBottom' | 'bottomToTop';
  showPercentage?: boolean;
};

const GodotProgressBar: ComponentType<GodotProgressBarProps> = NativeGodotProgressBar;
export default GodotProgressBar;

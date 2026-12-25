import type {ComponentType, RefAttributes} from 'react';
import type {HostInstance, ViewProps} from 'react-native';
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

const GodotProgressBar: ComponentType<GodotProgressBarProps & RefAttributes<HostInstance>> = NativeGodotProgressBar;
export default GodotProgressBar;

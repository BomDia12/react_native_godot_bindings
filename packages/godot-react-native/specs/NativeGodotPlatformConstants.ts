import type {TurboModule} from 'react-native';
import {TurboModuleRegistry} from 'react-native';

export type ReactNativeVersion = {
  major: number;
  minor: number;
  patch: number;
  prerelease: string | null;
};

export type PlatformConstants = {
  isTesting: boolean;
  isDisableAnimations?: boolean;
  reactNativeVersion: ReactNativeVersion;
  Version: string;
  godotVersion: string;
  hostOS: string;
  assetScale: number;
  projectRoot: string;
  fastRefresh?: boolean;
};

export interface Spec extends TurboModule {
  readonly getConstants: () => PlatformConstants;
}

export default TurboModuleRegistry.getEnforcing<Spec>('PlatformConstants');

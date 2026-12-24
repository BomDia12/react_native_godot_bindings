// React Native's own types, with the Platform this package replaces. The shipped
// tsconfig.json resolves 'react-native' here.
import type {Platform as ReactNativePlatform} from 'react-native-types';

export * from 'react-native-types';

type OS = 'godot' | 'ios' | 'android' | 'macos' | 'windows' | 'web' | 'native';
type Spec<T> = {[os in OS]?: T};

type Selects = {
  /** Checks `godot`, then `native`, then `default`. */
  select<T>(spec: Spec<T> & ({godot: T} | {native: T} | {default: T})): T;
  select<T>(spec: Spec<T>): T | undefined;
};

type GodotPlatform = {
  OS: 'godot';
  /** The Godot version, as `constants.godotVersion`. */
  readonly Version: string;
  readonly constants: {
    isTesting: boolean;
    reactNativeVersion: {major: number; minor: number; patch: number; prerelease: string | null};
    Version: string;
    godotVersion: string;
    /** Godot's name for the operating system, such as `Linux` or `Android`. */
    hostOS: string;
    assetScale: number;
  };
  readonly isTesting: boolean;
  readonly isDisableAnimations: boolean;
  readonly isTV: boolean;
  readonly isVision: boolean;
};

// The other platforms stay, so code shared with them type-checks.
type OtherPlatform<P = typeof ReactNativePlatform> = P extends unknown ? Omit<P, 'select'> : never;

export declare const Platform: (GodotPlatform | OtherPlatform) & Selects;

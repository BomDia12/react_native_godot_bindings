import type {CodegenTypes, TurboModule} from 'react-native';
import {TurboModuleRegistry} from 'react-native';

export interface Spec extends TurboModule {
  readonly translate: (message: string, context: string) => string;
  readonly translatePlural: (message: string, plural: string, n: number, context: string) => string;
  readonly getLocale: () => string;
  readonly setLocale: (locale: string) => void;
  readonly getLoadedLocales: () => ReadonlyArray<string>;
  readonly onLocaleChanged: CodegenTypes.EventEmitter<string>;
}

export default TurboModuleRegistry.getEnforcing<Spec>('GodotTranslation');

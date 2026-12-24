import type {CodegenTypes, RootTag, TurboModule} from 'react-native';
import {TurboModuleRegistry} from 'react-native';

export type AlertButton = {
  text: string;
  style: string;
};

export type AlertRequest = {
  title: string;
  message: string;
  cancelable: boolean;
  buttons: Array<AlertButton>;
};

export type AlertResult = {
  buttonId: number | null;
  dismissed: boolean;
};

export type AlertPresentation = {
  requestId: string;
  rootTag: number;
  payload: AlertRequest;
};

export interface Spec extends TurboModule {
  readonly request: (rootTag: RootTag, payload: AlertRequest, mode: string) => Promise<AlertResult>;
  readonly reply: (rootTag: RootTag, requestId: string, result: AlertResult) => void;
  readonly decline: (rootTag: RootTag, requestId: string) => void;
  readonly onPresent: CodegenTypes.EventEmitter<AlertPresentation>;
}

export default TurboModuleRegistry.getEnforcing<Spec>('GodotAlert');

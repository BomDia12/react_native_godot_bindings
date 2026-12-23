import React, {type ComponentType, createContext, useContext, useEffect, useMemo} from 'react';
import {AppRegistry, type AlertButtonStyle} from 'react-native';
import NativeGodotAlert, {type AlertPresentation} from '../specs/NativeGodotAlert';
import type {GodotAlertPayload, GodotAlertResult, GodotRegistrationOptions} from './godot';
import {toRootTag} from './root-tag';

export type GodotAlert = (
  title?: string | null,
  message?: string | null,
  buttons?: readonly {text?: string; style?: AlertButtonStyle; onPress?: () => void}[],
  options?: {cancelable?: boolean; onDismiss?: () => void},
) => Promise<GodotAlertResult>;
type GodotRoot = {rootTag: number; alert: GodotAlert};
type Presenter = Extract<GodotRegistrationOptions['alerts'], Function>;

const RootContext = createContext<GodotRoot | null>(null);
const presenters = new Map<number, Presenter>();
let presentations: {remove(): void} | null = null;

function presentThroughJavaScript({requestId, rootTag, payload}: AlertPresentation) {
  const presenter = presenters.get(rootTag);
  if (presenter == null) {
    NativeGodotAlert.decline(toRootTag(rootTag), requestId);
    return;
  }
  Promise.resolve()
    .then(() => presenter(payload))
    .then(
      (result?: {handled?: boolean; buttonId?: number | null; dismissed?: boolean}) => {
        if (result?.handled === false) {
          NativeGodotAlert.decline(toRootTag(rootTag), requestId);
        } else {
          NativeGodotAlert.reply(toRootTag(rootTag), requestId, {buttonId: result?.buttonId ?? null, dismissed: Boolean(result?.dismissed)});
        }
      },
      error => {
        NativeGodotAlert.decline(toRootTag(rootTag), requestId);
        console.error(error);
      },
    );
}

function presentationMode(presenter: GodotRegistrationOptions['alerts']) {
  if (presenter === true) {
    return 'native';
  }
  return typeof presenter === 'function' ? 'custom' : 'bubble';
}

function rootAlert(rootTag: number, mode: string): GodotAlert {
  return (title, message, buttons, options) => {
    const callbacks = buttons?.length ? buttons : [{text: 'OK'}];
    const payload = {
      title: title ?? '',
      message: message ?? '',
      cancelable: options?.cancelable ?? false,
      buttons: callbacks.map(button => ({text: button.text ?? '', style: button.style ?? 'default'})),
    };
    return NativeGodotAlert.request(toRootTag(rootTag), payload, mode).then(nativeResult => {
      const result = nativeResult as GodotAlertResult;
      if (result.dismissed) {
        options?.onDismiss?.();
      } else {
        callbacks[result.buttonId]?.onPress?.();
      }
      return result;
    });
  };
}

export const GodotAppRegistry = {
  registerComponent(key: string, provider: () => ComponentType<{rootTag: number}>, options: GodotRegistrationOptions = {}): string {
    const Application = provider();
    const presenter = options.alerts ?? false;
    const mode = presentationMode(presenter);
    function RegisteredApplication(props: {rootTag: number}) {
      const {rootTag} = props;
      useEffect(() => {
        if (typeof presenter !== 'function') {
          return undefined;
        }
        presentations ??= NativeGodotAlert.onPresent(presentThroughJavaScript);
        presenters.set(rootTag, presenter);
        return () => {
          presenters.delete(rootTag);
        };
      }, [rootTag]);
      const root = useMemo(() => ({rootTag, alert: rootAlert(rootTag, mode)}), [rootTag]);
      return (
        <RootContext.Provider value={root}>
          <Application {...props} />
        </RootContext.Provider>
      );
    }
    return AppRegistry.registerComponent(key, () => RegisteredApplication, options.section ?? false);
  },
};

export function useGodotRoot(): GodotRoot | null {
  return useContext(RootContext);
}

export function useGodotAlert(): GodotAlert {
  const root = useGodotRoot();
  if (!root) {
    throw new Error('useGodotAlert requires GodotAppRegistry registration.');
  }
  return root.alert;
}

export default GodotAppRegistry;

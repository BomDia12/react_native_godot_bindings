import {useEffect, useRef, useState} from 'react';
import NativeGodotInput from '../specs/NativeGodotInput';

export type GodotInputEvent =
  | {type: 'key'; physicalKeycode: number; keycode: number; modifiers: GodotInputModifiers; label: string}
  | {type: 'mouseButton'; button: number; modifiers: GodotInputModifiers; label: string}
  | {type: 'joypadButton'; device: number; button: number; label: string}
  | {type: 'joypadMotion'; device: number; axis: number; axisValue: number; label: string};
export type GodotInputModifiers = {alt: boolean; ctrl: boolean; shift: boolean; meta: boolean};
export type GodotInputDevice = 'keyboard' | 'mouse' | 'joypad' | 'touch';
export type GodotActionEvent = {action: string; pressed: boolean; strength: number; echo: boolean};
export type GodotJoypad = {device: number; name: string};
type Subscription = {remove(): void};

export const GodotInput = {
  getActions: () => NativeGodotInput.getActions() as string[],
  getActionEvents: (action: string) => NativeGodotInput.getActionEvents(action) as GodotInputEvent[],
  setActionEvents: (action: string, events: readonly GodotInputEvent[]): void => NativeGodotInput.setActionEvents(action, events),
  resetAction: (action: string): void => NativeGodotInput.resetAction(action),
  captureNextEvent: ({devices = ['keyboard', 'mouse', 'joypad']}: {devices?: readonly GodotInputDevice[]} = {}) =>
    NativeGodotInput.captureNextEvent(devices) as Promise<GodotInputEvent>,
  cancelCapture: (): void => NativeGodotInput.cancelCapture(),
  getLastDevice: () => NativeGodotInput.getLastDevice() as GodotInputDevice,
  getJoypads: () => NativeGodotInput.getJoypads() as GodotJoypad[],
  vibrateJoypad: (device: number, {weak = 0, strong = 0, durationMs = 0}: {weak?: number; strong?: number; durationMs?: number} = {}): void =>
    NativeGodotInput.vibrateJoypad(device, weak, strong, durationMs),
  stopJoypadVibration: (device: number): void => NativeGodotInput.stopJoypadVibration(device),
  onAction(action: string, handler: (event: GodotActionEvent) => void): Subscription {
    NativeGodotInput.watchAction(action);
    const subscription = NativeGodotInput.onAction(change => {
      const event = change as GodotActionEvent;
      if (event.action === action) {
        handler(event);
      }
    });
    return {
      remove() {
        subscription.remove();
        NativeGodotInput.unwatchAction(action);
      },
    };
  },
  onLastDeviceChanged: (handler: (device: GodotInputDevice) => void): Subscription => NativeGodotInput.onLastDeviceChanged(handler as (device: string) => void),
  onJoypadsChanged: (handler: (joypads: GodotJoypad[]) => void): Subscription => NativeGodotInput.onJoypadsChanged(handler as (joypads: unknown) => void),
};

export function useInputAction(action: string, handler: (event: GodotActionEvent) => void): void {
  const latestHandler = useRef(handler);
  latestHandler.current = handler;
  useEffect(() => {
    const subscription = GodotInput.onAction(action, event => latestHandler.current(event));
    return () => subscription.remove();
  }, [action]);
}

export function useLastInputDevice(): GodotInputDevice {
  const [device, setDevice] = useState(GodotInput.getLastDevice);
  useEffect(() => {
    setDevice(GodotInput.getLastDevice());
    const subscription = GodotInput.onLastDeviceChanged(setDevice);
    return () => subscription.remove();
  }, []);
  return device;
}

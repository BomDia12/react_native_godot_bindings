import React from 'react';
import {
  Appearance,
  AppState,
  codegenNativeCommands,
  DeviceEventEmitter,
  DevMenu,
  Dimensions,
  EventEmitter,
  findNodeHandle,
  Keyboard,
  Linking,
  NativeAppEventEmitter,
  NativeEventEmitter,
  NativeModules,
  PixelRatio,
  Platform,
  processColor,
  ReactNativeVersion,
  RootTagContext,
  StyleSheet,
  Systrace,
  TurboModuleRegistry,
  UIManager,
  useAppState,
  useColorScheme,
  UTFSequence,
  Vibration,
  View,
} from 'react-native';
import {version} from 'react-native/package.json';

import {networkChecks} from './network';

const failures = [];
const rendered = {};
let view;

function expect(label, actual, expected) {
  if (JSON.stringify(actual) !== JSON.stringify(expected)) {
    failures.push(`${label} gave ${JSON.stringify(actual)}, expected ${JSON.stringify(expected)}`);
  }
}

async function expectRejection(label, promise, code) {
  expect(`${label}'s rejection`, await promise.then(() => null, error => error.code), code);
}

const checks = {
  processColor() {
    expect("processColor('red')", processColor('red'), 0xffff0000);
    expect("processColor('rgba(0, 255, 0, 0.5)')", processColor('rgba(0, 255, 0, 0.5)'), 0x8000ff00);
    expect('processColor of a word that is no color', processColor('nothing'), undefined);
  },
  versions() {
    expect('ReactNativeVersion', ReactNativeVersion.getVersionString(), version);
    const {major, minor, patch} = Platform.constants.reactNativeVersion;
    expect('Platform.constants.reactNativeVersion', `${major}.${minor}.${patch}`, version);
  },
  styleSheet() {
    expect('flatten', StyleSheet.flatten([{top: 1, left: 2}, [null, {top: 3}], false]), {top: 3, left: 2});
    expect('compose', StyleSheet.flatten(StyleSheet.compose({top: 1}, {top: 2})), {top: 2});
    expect('absoluteFill', StyleSheet.flatten(StyleSheet.absoluteFill), {position: 'absolute', left: 0, right: 0, top: 0, bottom: 0});
    expect('hairlineWidth', StyleSheet.hairlineWidth * PixelRatio.get() >= 1, true);
  },
  pixelRatio() {
    const {scale, fontScale} = Dimensions.get('window');
    expect('PixelRatio.get', PixelRatio.get(), scale);
    expect('PixelRatio.getFontScale', PixelRatio.getFontScale(), fontScale);
    expect('getPixelSizeForLayoutSize', PixelRatio.getPixelSizeForLayoutSize(10), Math.round(10 * scale));
    expect('roundToNearestPixel', PixelRatio.roundToNearestPixel(10.3), Math.round(10.3 * scale) / scale);
  },
  emitters() {
    const received = [];
    const emitter = new EventEmitter();
    const subscription = emitter.addListener('event', value => received.push(value));
    emitter.emit('event', 1);
    subscription.remove();
    emitter.emit('event', 2);
    expect('EventEmitter', received, [1]);
    expect('NativeAppEventEmitter', NativeAppEventEmitter === DeviceEventEmitter, true);
  },
  // The host emits every device event through DeviceEventEmitter, which React
  // Native gives it with registerCallableModule.
  async nativeEvents() {
    const received = [];
    const listen = value => received.push(value.colorScheme);
    const subscriptions = [
      DeviceEventEmitter.addListener('appearanceChanged', listen),
      new NativeEventEmitter(TurboModuleRegistry.get('Appearance')).addListener('appearanceChanged', listen),
    ];
    Appearance.setColorScheme('dark');
    await until('the appearance event', () => received.length === 2);
    subscriptions.forEach(subscription => subscription.remove());
    expect('appearanceChanged', received, ['dark', 'dark']);
    await until('useColorScheme', () => rendered.colorScheme === 'dark');
    Appearance.setColorScheme('light');
    await until('useColorScheme', () => rendered.colorScheme === 'light');
    Appearance.setColorScheme('unspecified');
  },
  nativeModules() {
    expect('NativeModules', NativeModules.PlatformConstants.getConstants().reactNativeVersion, TurboModuleRegistry.get('PlatformConstants').getConstants().reactNativeVersion);
    expect('a missing module', TurboModuleRegistry.get('Missing'), null);
  },
  async appState() {
    expect('AppState.currentState', AppState.currentState, 'active');
    for (const state of ['background', 'active']) {
      DeviceEventEmitter.emit('appStateDidChange', {app_state: state});
      await until(`useAppState to follow ${state}`, () => rendered.appState === state);
    }
  },
  structuredClone() {
    const original = {list: [1, {two: 2}], date: new Date(0), map: new Map([['key', new Set([1])]])};
    const clone = structuredClone(original);
    expect('structuredClone', [clone.list, clone.date.getTime(), [...clone.map.get('key')]], [[1, {two: 2}], 0, [1]]);
    expect('the clone of a nested object is the original', clone.list[1] === original.list[1], false);
    let error = null;
    try {
      structuredClone(() => {});
    } catch (thrown) {
      error = thrown;
    }
    expect('the error of a value that cannot be cloned', [error instanceof DOMException, error?.name], [true, 'DataCloneError']);
  },
  rootTag(tag) {
    expect('RootTagContext', rendered.rootTag, tag);
  },
  async uiManager() {
    expect("hasViewManagerConfig('RCTView')", UIManager.hasViewManagerConfig('RCTView'), true);
    expect("hasViewManagerConfig('Missing')", UIManager.hasViewManagerConfig('Missing'), false);
    const frame = await new Promise(resolve => UIManager.measure(findNodeHandle(view), (...values) => resolve(values.slice(0, 4))));
    expect('UIManager.measure', frame, [5, 6, 70, 80]);
  },
  codegenNativeCommands() {
    expect('codegenNativeCommands', Object.keys(codegenNativeCommands({supportedCommands: ['reset']})), ['reset']);
  },
  constants() {
    expect('UTFSequence.BULLET', UTFSequence.BULLET, '\u2022');
    expect('Systrace.isEnabled', Systrace.isEnabled(), false);
    expect('Systrace.trace', Systrace.trace('conformance', () => 'result'), 'result');
    expect('DevMenu.show', DevMenu.show(), undefined);
  },
  async linking() {
    expect('getInitialURL', await Linking.getInitialURL(), null);
    await expectRejection('canOpenURL', Linking.canOpenURL('https://localhost'), 'E_UNSUPPORTED');
    await expectRejection('openSettings', Linking.openSettings(), 'E_UNSUPPORTED');
    await expectRejection('openURL without a scheme', Linking.openURL('no scheme'), 'E_VALIDATION');
  },
  vibration() {
    for (const pattern of [400, [0, 400]]) {
      let code = null;
      try {
        Vibration.vibrate(pattern);
      } catch (error) {
        code = error.code;
      }
      expect(`vibrate(${pattern})`, code, 'E_UNSUPPORTED');
    }
    Vibration.cancel();
  },
  keyboard() {
    expect('Keyboard.isVisible', Keyboard.isVisible(), false);
    expect('Keyboard.metrics', Keyboard.metrics(), undefined);
  },
};

async function until(label, condition) {
  const deadline = Date.now() + 5000;
  while (!(await condition())) {
    if (Date.now() > deadline) {
      throw new Error(`timed out waiting for ${label}`);
    }
    await new Promise(resolve => setTimeout(resolve, 10));
  }
}

global.__publicApi = {
  failures: null,
  wentOffline: false,
  async run(rootTag, endpoints) {
    const all = {...checks, ...networkChecks(expect, until, endpoints, this)};
    for (const [name, check] of Object.entries(all)) {
      try {
        await check(rootTag);
      } catch (error) {
        failures.push(`${name} threw ${error?.stack ?? error}`);
      }
    }
    this.failures = failures;
  },
};

export default function PublicApi() {
  rendered.rootTag = React.useContext(RootTagContext);
  rendered.appState = useAppState();
  rendered.colorScheme = useColorScheme();
  return <View ref={node => (view = node)} style={{position: 'absolute', left: 5, top: 6, width: 70, height: 80}} />;
}

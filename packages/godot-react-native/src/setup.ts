import getDevServer from 'react-native/Libraries/Core/Devtools/getDevServer';
import resolveAssetSource from 'react-native/Libraries/Image/resolveAssetSource';
import {godotAssetSource} from './asset-source';
import './godot';

resolveAssetSource.setCustomSourceTransformer(godotAssetSource);

// React DevTools tracks host components by their public instance, which Fabric
// creates on first use, and releases them by the public instance they have
// when they unmount. A component whose public instance was created after
// DevTools first saw it is never released and keeps its whole surface alive.
// Creating the public instances before DevTools sees a commit keeps them stable.
if (__DEV__ && global.__REACT_DEVTOOLS_GLOBAL_HOOK__) {
  const HOST_COMPONENT = 5;
  const createPublicInstances = (first: any, getPublicInstance: (fiber: any) => unknown) => {
    for (let fiber = first; fiber != null; fiber = fiber.sibling) {
      if (fiber.tag === HOST_COMPONENT) {
        getPublicInstance(fiber);
      }
      createPublicInstances(fiber.child, getPublicInstance);
    }
  };
  const hook = global.__REACT_DEVTOOLS_GLOBAL_HOOK__;
  const onCommitFiberRoot = hook.onCommitFiberRoot;
  hook.onCommitFiberRoot = function (this: unknown, rendererID: unknown, root: any, ...rest: unknown[]) {
    // The renderer loads this module, so RendererProxy is only required once it commits.
    const {getPublicInstanceFromInternalInstanceHandle} = require('react-native/Libraries/ReactNative/RendererProxy');
    createPublicInstances(root.current.child, getPublicInstanceFromInternalInstanceHandle);
    return onCommitFiberRoot.call(this, rendererID, root, ...rest);
  };
}

// A notification over the game for every warning would be in the way of its
// input, so only uncaught errors open LogBox unless the app asks for more.
if (__DEV__) {
  require('react-native/Libraries/LogBox/LogBox').default.ignoreAllLogs();
}

// Other platforms start Fast Refresh from native code once Metro's bundle has
// loaded. Godot's host has no handle on React Native's callable modules.
if (__DEV__) {
  const {bundleLoadedFromServer, fullBundleUrl} = getDevServer();
  const server = bundleLoadedFromServer && /^(https?):\/\/([^/:]+)(?::(\d+))?\/([^?]+)/.exec(fullBundleUrl);
  if (server) {
    const [, scheme, host, port = '', bundleEntry] = server;
    const HMRClient = require('react-native/Libraries/Utilities/HMRClient').default;
    const Platform = require('react-native/Libraries/Utilities/Platform').default;
    HMRClient.setup('godot', bundleEntry, host, port, Platform.constants.fastRefresh !== false, scheme);
    // The editor turns react_native/dev_server/fast_refresh on and off without a reload.
    require('react-native/Libraries/EventEmitter/RCTDeviceEventEmitter').default.addListener('godotFastRefreshChanged', ({enabled}: {enabled: boolean}) =>
      enabled ? HMRClient.enable() : HMRClient.disable(),
    );
  }
}

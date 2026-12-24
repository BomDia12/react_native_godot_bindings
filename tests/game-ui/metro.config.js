const path = require('path');
const {createGodotMetroConfig} = require('godot-react-native/metro');

// The tests run the sample game's HUD as it ships. Its bare imports resolve as
// if this project made them, so both share this project's single React Native.
const sample = path.resolve(__dirname, '../../samples/game-ui');
const config = createGodotMetroConfig(__dirname);
const resolveRequest = config.resolver.resolveRequest;
const projectOrigin = path.join(__dirname, 'package.json');

module.exports = {
  ...config,
  watchFolders: [...config.watchFolders, sample],
  resolver: {
    ...config.resolver,
    resolveRequest: (context, moduleName, platform) => {
      const fromSample = !moduleName.startsWith('.') && context.originModulePath.startsWith(sample + path.sep);
      return resolveRequest(fromSample ? {...context, originModulePath: projectOrigin} : context, moduleName, platform);
    },
  },
};

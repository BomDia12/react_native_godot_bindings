const path = require('path');
const config = require('godot-react-native/metro').createGodotMetroConfig(__dirname);

const rnTester = path.join(__dirname, '../../extension/react_native_bindings/thirdparty/react-native/packages/rn-tester');

module.exports = {
  ...config,
  watchFolders: [...config.watchFolders, rnTester],
  resolver: {...config.resolver, extraNodeModules: {'rn-tester': rnTester}},
};

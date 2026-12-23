import {AppRegistry} from 'react-native';
import PublicApi from './api/PublicApi';
import DensityGallery from './DensityGallery';
import FabricHostMethods from './fabric/FabricHostMethods';
import LayoutTable from './layout/LayoutTable';
import RNTesterExamples from './RNTesterExamples';

AppRegistry.registerComponent('DensityGallery', () => DensityGallery);
AppRegistry.registerComponent('FabricHostMethods', () => FabricHostMethods);
AppRegistry.registerComponent('LayoutTable', () => LayoutTable);
AppRegistry.registerComponent('PublicApi', () => PublicApi);
AppRegistry.registerComponent('RNTesterExamples', () => RNTesterExamples);

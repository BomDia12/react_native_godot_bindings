// Generated from the Godot component contracts in res://contracts. Do not edit.
import {GodotAppRegistry} from 'godot-react-native/app-registry';
import {withGodotContract} from 'godot-react-native/contracts';
import EnemyHealthBar from '../components/EnemyHealthBar';
import EnemyRoster from '../components/EnemyRoster';

GodotAppRegistry.registerComponent('EnemyHealthBar', () => withGodotContract(EnemyHealthBar, {}));
GodotAppRegistry.registerComponent('EnemyRoster', () => withGodotContract(EnemyRoster, {mark: {prop: 'onMark', arguments: 1}, heal: {prop: 'onHeal', arguments: 2}, clear: {prop: 'onClear', arguments: 0}}));

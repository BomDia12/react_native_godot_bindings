import {AppRegistry} from 'react-native';

// Each screen loads its own package, so a package that fails to load fails only its own test.
AppRegistry.registerComponent('Animatable', () => require('./screens/animatable').default);
AppRegistry.registerComponent('Calendars', () => require('./screens/calendars').default);
AppRegistry.registerComponent('FlashList', () => require('./screens/flash_list').default);
AppRegistry.registerComponent('Formatting', () => require('./screens/formatting').default);
AppRegistry.registerComponent('HookForm', () => require('./screens/hook_form').default);
AppRegistry.registerComponent('I18next', () => require('./screens/i18next').default);
AppRegistry.registerComponent('LegendList', () => require('./screens/legend_list').default);
AppRegistry.registerComponent('Navigation', () => require('./screens/navigation').default);
AppRegistry.registerComponent('Query', () => require('./screens/query').default);
AppRegistry.registerComponent('Router', () => require('./screens/router').default);
AppRegistry.registerComponent('StyledComponents', () => require('./screens/styled_components').default);
AppRegistry.registerComponent('ToastMessage', () => require('./screens/toast_message').default);
AppRegistry.registerComponent('Zustand', () => require('./screens/zustand').default);

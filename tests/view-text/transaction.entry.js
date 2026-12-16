import React from 'react';
import {AppRegistry, Text, View} from 'react-native';

let updateTransactionApp = null;

const initialState = {
  items: ['alpha', 'beta', 'gamma'],
  alphaText: 'alpha',
  wide: false,
  wrapped: true,
};

function TransactionApp() {
  const [state, setState] = React.useState(initialState);
  const alphaRef = React.useRef(null);
  updateTransactionApp = action => {
    setState(current => {
      switch (action) {
        case 'update-leaf':
          return {...current, alphaText: 'alpha*'};
        case 'reorder':
          return {...current, items: ['gamma', 'alpha', 'beta']};
        case 'remove':
          return {...current, items: current.items.filter(item => item !== 'beta')};
        case 'insert':
          return {...current, items: ['gamma', 'delta', 'alpha']};
        case 'style':
          return {...current, items: ['alpha', 'gamma', 'delta'], wide: true};
        case 'unwrap':
          return {...current, wrapped: false};
        default:
          return current;
      }
    });
  };
  global.__godotTransactionSetNativeProps = () => {
    alphaRef.current?.setNativeProps({opacity: 0.4});
  };

  return (
    <View nativeID="row" style={{flex: 1, flexDirection: 'row', gap: 4}}>
      {state.items.map(item => (
        <View
          key={item}
          ref={item === 'alpha' ? alphaRef : null}
          focusable={item === 'alpha'}
          pointerEvents={state.wide && item === 'alpha' ? 'box-only' : 'auto'}
          style={{
            width: state.wide && item === 'alpha' ? 72 : 56,
            height: 40,
            borderWidth: 1,
            backgroundColor: state.wide && item === 'alpha' ? '#ff0000' : undefined,
          }}>
          <Text>{item === 'alpha' ? state.alphaText : item}</Text>
        </View>
      ))}
      {/* Without its tooltip the wrapper is flattened, so its child moves to the row in the commit that deletes it. */}
      <View tooltip={state.wrapped ? 'Wrapper' : undefined}>
        <View nativeID="moved" style={{width: 12, height: 12, borderWidth: 1}} />
      </View>
    </View>
  );
}

global.__godotTransactionAction = action => {
  updateTransactionApp?.(action);
};

AppRegistry.registerComponent('GodotTransactionApp', () => TransactionApp);

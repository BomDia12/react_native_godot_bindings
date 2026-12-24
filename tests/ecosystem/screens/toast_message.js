import {StyleSheet, View} from 'react-native';
import Toast from 'react-native-toast-message';
import {Button} from './controls';

const events = [];
globalThis.__toast = {events};

const show = options =>
  Toast.show({
    type: 'success',
    text1: 'Saved',
    text2: 'Your game is safe',
    onShow: () => events.push('show'),
    onHide: () => events.push('hide'),
    onPress: () => events.push('press'),
    ...options,
  });

export default function ToastMessage() {
  return (
    <View style={styles.fill}>
      <View style={styles.buttons}>
        <Button testID="show_briefly" title="Show briefly" onPress={() => show({visibilityTime: 1000})} />
        <Button testID="show" title="Show" onPress={() => show({autoHide: false})} />
      </View>
      <Toast />
    </View>
  );
}

const styles = StyleSheet.create({
  fill: {flex: 1},
  buttons: {marginTop: 300},
});

import {Pressable, StyleSheet, Text} from 'react-native';

export function Button({testID, title, onPress}) {
  return (
    <Pressable testID={testID} onPress={onPress} style={styles.button}>
      <Text>{title}</Text>
    </Pressable>
  );
}

const styles = StyleSheet.create({
  button: {width: 200, height: 40, backgroundColor: '#cccccc'},
});

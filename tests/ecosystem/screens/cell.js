import {useEffect} from 'react';
import {Text, View} from 'react-native';

export const cellHeight = index => 30 + (index % 3) * 10;

export function createCells() {
  return {mounted: 0, mounts: 0};
}

export function Cell({cells, index}) {
  useEffect(() => {
    cells.mounts++;
    cells.mounted++;
    return () => {
      cells.mounted--;
    };
  }, [cells]);
  return (
    <View testID={'cell_' + index} style={{height: cellHeight(index)}}>
      <Text>Row {index}</Text>
    </View>
  );
}

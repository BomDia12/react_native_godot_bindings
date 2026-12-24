import {FlashList} from '@shopify/flash-list';
import {useRef} from 'react';
import {StyleSheet, View} from 'react-native';
import {Cell, createCells} from './cell';

const cells = createCells();
const rows = Array.from({length: 1000}, (_, index) => index);

export default function FlashListScreen() {
  const list = useRef(null);
  globalThis.__list = {cells, scrollToIndex: index => list.current.scrollToIndex({index, animated: false})};
  return (
    <View style={styles.list}>
      <FlashList
        ref={list}
        testID="list"
        data={rows}
        getItemType={index => index % 3}
        keyExtractor={String}
        renderItem={({item}) => <Cell cells={cells} index={item} />}
      />
    </View>
  );
}

const styles = StyleSheet.create({
  list: {width: 300, height: 400},
});

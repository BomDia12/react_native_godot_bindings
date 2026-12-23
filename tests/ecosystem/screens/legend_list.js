import {LegendList} from '@legendapp/list/react-native';
import {useRef, useState} from 'react';
import {StyleSheet} from 'react-native';
import {Cell, createCells} from './cell';

const PAGE = 200;
const cells = createCells();
const page = start => Array.from({length: PAGE}, (_, index) => start + index);

export default function LegendListScreen() {
  const list = useRef(null);
  const [rows, setRows] = useState(() => page(0));
  globalThis.__list = {
    cells,
    rows: rows.length,
    prepend: () => setRows(current => [...page(current[0] - PAGE), ...current]),
    scrolledTo: null,
    scrollToIndex: async index => {
      await list.current.scrollToIndex({index, animated: false});
      globalThis.__list.scrolledTo = index;
    },
  };
  return (
    <LegendList
      ref={list}
      testID="list"
      style={styles.list}
      data={rows}
      estimatedItemSize={40}
      keyExtractor={String}
      maintainVisibleContentPosition={{data: true}}
      onEndReached={() => setRows(current => [...current, ...page(current.at(-1) + 1)])}
      recycleItems
      renderItem={({item}) => <Cell cells={cells} index={item} />}
    />
  );
}

const styles = StyleSheet.create({
  list: {width: 300, height: 400},
});

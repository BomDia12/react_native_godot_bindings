import React, {useLayoutEffect, useRef} from 'react';
import {StyleSheet, View} from 'react-native';
import table from './table';

const results = (global.__layoutTable = {frames: {}, withoutControl: [], measured: null});

function TableView({id, node, hosts}) {
  results.frames[id] = node.frame;
  if (node.style.display === 'none' || node.style.display === 'contents') {
    results.withoutControl.push(id);
  }
  return (
    <View
      ref={host => {
        hosts.set(id, host);
      }}
      nativeID={id}
      collapsable={false}
      style={node.style}>
      {node.children.map((child, index) => (
        <TableView key={index} id={`${id} > ${index}`} node={child} hosts={hosts} />
      ))}
    </View>
  );
}

export default function LayoutTable() {
  const hosts = useRef(new Map()).current;
  useLayoutEffect(() => {
    const measured = {};
    hosts.forEach((host, id) => host.measure((x, y, width, height) => (measured[id] = [x, y, width, height])));
    results.measured = measured;
  }, [hosts]);
  return (
    <View style={styles.cells}>
      {Object.entries(table).map(([name, node]) => (
        <View key={name} collapsable={false} style={styles.cell}>
          <TableView id={name} node={node} hosts={hosts} />
        </View>
      ))}
    </View>
  );
}

const styles = StyleSheet.create({
  cells: {flexDirection: 'row', flexWrap: 'wrap'},
  cell: {width: 100, height: 100},
});

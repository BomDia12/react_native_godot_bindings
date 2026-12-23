import {useState} from 'react';
import {StyleSheet, Text, View} from 'react-native';
import {Calendar} from 'react-native-calendars';

export default function Calendars() {
  const [selected, setSelected] = useState('nothing');
  const [month, setMonth] = useState('unchanged');
  return (
    <View style={styles.screen}>
      <Text testID="selected">{selected}</Text>
      <Text testID="month">{month}</Text>
      <Calendar
        testID="calendar"
        enableSwipeMonths
        initialDate="2026-01-15"
        minDate="2026-01-05"
        markedDates={{[selected]: {selected: true, selectedColor: '#ff8800'}}}
        onDayPress={({dateString}) => setSelected(dateString)}
        onMonthChange={({year, month: number}) => setMonth(`${year}-${number}`)}
      />
    </View>
  );
}

const styles = StyleSheet.create({
  screen: {width: 400},
});

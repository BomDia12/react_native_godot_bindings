import {useRef, useState} from 'react';
import {StyleSheet, View} from 'react-native';
import * as Animatable from 'react-native-animatable';
import {Button} from './controls';

const events = [];
globalThis.__animatable = {events};

export default function AnimatableScreen() {
  const box = useRef(null);
  const [wide, setWide] = useState(false);
  const slideOut = async () => {
    const {finished} = await box.current.slideOutRight(400);
    events.push('slideOutRight:' + finished);
  };
  return (
    <View>
      <Animatable.View
        ref={box}
        testID="box"
        animation="fadeIn"
        delay={300}
        duration={400}
        onAnimationBegin={() => events.push('fadeIn:begin')}
        onAnimationEnd={({finished}) => events.push('fadeIn:' + finished)}
        style={styles.box}
      />
      <Animatable.View testID="bar" transition="width" duration={400} style={[styles.box, {width: wide ? 300 : 100}]} />
      <Button testID="slide" title="Slide out" onPress={slideOut} />
      <Button testID="widen" title="Widen" onPress={() => setWide(true)} />
    </View>
  );
}

const styles = StyleSheet.create({
  box: {width: 100, height: 60, backgroundColor: '#336699'},
});

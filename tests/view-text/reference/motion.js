import React, {useEffect, useRef, useState} from 'react';
import {Animated, Easing, LayoutAnimation, View, useAnimatedValue} from 'react-native';

const DURATION = 1000;
const DISTANCE = 200;

const motion = (global.__reference.motion = {duration: DURATION, distance: DISTANCE, finished: {}});

function Box({id, style}) {
  return <Animated.View nativeID={id} style={[{width: 20, height: 20, backgroundColor: '#336699'}, style]} />;
}

export default function Motion() {
  const native = useAnimatedValue(0);
  const script = useAnimatedValue(0);
  const [left, setLeft] = useState(0);
  const finish = useRef(name => result => (motion.finished[name] = result?.finished ?? true)).current;
  useEffect(() => {
    const timing = (value, useNativeDriver) =>
      Animated.timing(value, {toValue: DISTANCE, duration: DURATION, easing: Easing.inOut(Easing.quad), useNativeDriver});
    motion.start = {
      native: () => timing(native, true).start(finish('native')),
      script: () => timing(script, false).start(finish('script')),
      layout: () => {
        LayoutAnimation.configureNext({duration: DURATION, update: {type: 'linear'}}, finish('layout'));
        setLeft(DISTANCE);
      },
    };
  }, [finish, native, script]);
  return (
    <View>
      <Box id="motion-native" style={{transform: [{translateX: native}]}} />
      <Box id="motion-script" style={{transform: [{translateX: script}]}} />
      <Box id="motion-layout" style={{marginLeft: left}} />
    </View>
  );
}

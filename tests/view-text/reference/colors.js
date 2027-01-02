import React from 'react';
import {Button, Image, Modal, StyleSheet, Text, TextInput, View} from 'react-native';
import Slider from '@react-native-community/slider';

const TINT = '#33cc66';
const FAINT = '#33cc6680';

const icon = require('./icon.png');
const picture = require('./picture.png');

// Android draws a tinted image in the tint alone, with the image's alpha.
const IMAGES = {
  icon: {source: icon, size: 32, tintColor: TINT},
  faint: {source: icon, size: 32, tintColor: FAINT},
  picture: {source: picture, size: 96, tintColor: TINT},
  wide: {source: icon, size: 32, width: 60, tintColor: TINT},
  untinted: {source: icon, size: 32},
};

const colors = (global.__reference.colors = {
  tint: TINT,
  images: Object.fromEntries(Object.entries(IMAGES).map(([name, {source, ...image}]) => [name, {...image, large: source === picture}])),
});

export default function Colors() {
  const [asks, setAsks] = React.useState(false);
  colors.ask = setAsks;
  return (
    <View style={styles.row}>
      <Text nativeID="color-default">
        Default <Text style={styles.black}>black</Text>
      </Text>
      <Text nativeID="color-black" style={styles.black}>
        Black
      </Text>
      <Text nativeID="color-sized" style={styles.sized}>
        Sized
      </Text>
      <Button title="Play" onPress={() => {}} />
      <Button title="Locked" disabled />
      <Button title="Danger" color="#aa2222" />
      {[false, true].map(multiline => (
        <React.Fragment key={String(multiline)}>
          <TextInput nativeID={`color-input-${multiline}`} multiline={multiline} defaultValue="Text" editable={false} style={styles.tinted} />
          <TextInput nativeID={`default-input-${multiline}`} multiline={multiline} defaultValue="Text" editable={false} />
        </React.Fragment>
      ))}
      {Object.entries(IMAGES).map(([name, {source, size, width = size, tintColor}]) => (
        <Image key={name} nativeID={'image-' + name} source={source} style={{width, height: size, tintColor}} />
      ))}
      <Image nativeID="image-round" source={picture} style={styles.round} />
      <Image nativeID="image-tiled" source={icon} resizeMode="repeat" style={styles.tiled} />
      <Slider nativeID="slider" style={styles.slider} thumbImage={icon} thumbTintColor={TINT} />
      <Modal visible={asks}>
        <Text nativeID="modal-text">Ready?</Text>
      </Modal>
    </View>
  );
}

const styles = StyleSheet.create({
  row: {flexDirection: 'row', width: 1100, gap: 6, alignItems: 'flex-start'},
  black: {color: 'black'},
  sized: {fontSize: 20},
  tinted: {color: TINT},
  round: {width: 96, height: 96, borderRadius: 48, tintColor: TINT},
  tiled: {width: 64, height: 32, tintColor: TINT},
  slider: {width: 60, height: 32},
});

import {Image, StyleSheet, Text, View} from 'react-native';
import bunny from 'rn-tester/js/assets/bunny.png';

// Edges that fall between pixels, text, images and rounded corners, which each
// pixel density draws differently.
export default function DensityGallery() {
  return (
    <View style={styles.gallery}>
      <View style={styles.row}>
        {['#d33', '#3a3', '#33d'].map(backgroundColor => (
          <View key={backgroundColor} style={[styles.third, {backgroundColor}]} />
        ))}
      </View>
      <View style={styles.hairline} />
      <Text style={styles.text}>
        Density <Text style={styles.bold}>gallery</Text>
      </Text>
      <View style={styles.row}>
        <View style={styles.box} />
        <Image source={bunny} style={styles.image} />
        <Image source={bunny} style={[styles.image, styles.overlay]} />
        <View style={styles.transformed} />
      </View>
      <View style={styles.row}>
        <Image source={bunny} style={[styles.wide, {objectFit: 'contain', tintColor: '#3a3'}]} />
        <Image source={bunny} style={[styles.wide, {objectFit: 'fill'}]} />
        <Image source={bunny} style={[styles.wide, styles.overlay, {objectFit: 'contain'}]} />
      </View>
    </View>
  );
}

const styles = StyleSheet.create({
  gallery: {width: 200, height: 180, padding: 10.25, gap: 8, backgroundColor: 'white'},
  row: {flexDirection: 'row', gap: 8},
  third: {flex: 1, height: 10.5},
  hairline: {height: StyleSheet.hairlineWidth, backgroundColor: 'black'},
  text: {fontSize: 13, color: 'black'},
  bold: {fontWeight: 'bold', color: '#33d'},
  box: {width: 40, height: 40, borderRadius: 9, borderWidth: 1.5, borderColor: '#d33', backgroundColor: '#fe8', boxShadow: '1px 2px 3px gray'},
  transformed: {width: 20, height: 20, backgroundColor: '#33d', transformOrigin: 'top left', transform: [{matrix: [0.8, 0.6, 0, -0.6, 0.8, 0, 10, 4, 1]}]},
  image: {width: 40, height: 40, borderRadius: 12},
  overlay: {borderRadius: 12, overlayColor: '#8cf', backgroundColor: '#eee'},
  wide: {width: 50, height: 30, backgroundColor: '#eee'},
});

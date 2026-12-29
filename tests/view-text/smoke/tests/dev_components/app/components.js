import React from 'react';
import {
  ActivityIndicator,
  Button,
  FlatList,
  Image,
  ImageBackground,
  KeyboardAvoidingView,
  Modal,
  Pressable,
  ScrollView,
  SectionList,
  Switch,
  Text,
  TextInput,
  TouchableHighlight,
  TouchableOpacity,
  TouchableWithoutFeedback,
  View,
  VirtualizedList,
  VirtualizedSectionList,
  experimental_LayoutConformance as LayoutConformance,
} from 'react-native';
import Slider from '@react-native-community/slider';
import GodotProgressBar from 'godot-react-native/GodotProgressBar';
import GodotRichText from 'godot-react-native/GodotRichText';
import GodotScene from 'godot-react-native/GodotScene';
import GodotTextureProgressBar from 'godot-react-native/GodotTextureProgressBar';
import GodotVideo from 'godot-react-native/GodotVideo';
import GodotViewportView from 'godot-react-native/GodotViewportView';
import GodotWindow from 'godot-react-native/GodotWindow';
import {TouchButton} from 'godot-react-native/touch';

const badge = require('../assets/primary/badge.png');
const box = {width: 200, height: 100, backgroundColor: '#336699', borderRadius: 8};
const sections = [{title: 'Potions', data: ['Red', 'Blue']}];
const row = ({item}) => <Text>{item}</Text>;
const sectionHeader = ({section}) => <Text>{section.title}</Text>;

// One ordinary use of every component the compatibility matrix supports, by its
// exported name. Each puts what a click should reach at the stage's top left.
export default {
  ActivityIndicator: () => <ActivityIndicator size="large" color="#ff8800" />,
  Button: ({record}) => <Button title="Start" onPress={() => record('press')} />,
  FlatList: () => <FlatList style={box} data={['Sword', 'Shield']} keyExtractor={item => item} renderItem={row} />,
  GodotProgressBar: () => <GodotProgressBar value={40} maximumValue={100} style={box} />,
  GodotRichText: () => <GodotRichText bbcode="[b]Quest[/b] complete" style={box} />,
  GodotScene: () => <GodotScene source="res://smoke/tests/dev_components/Hosted.tscn" style={box} />,
  GodotTextureProgressBar: () => <GodotTextureProgressBar value={40} progressTexture={badge} style={box} />,
  GodotVideo: () => <GodotVideo source="res://smoke/tests/game_components/clip.ogv" paused style={box} />,
  GodotViewportView: () => <GodotViewportView viewport="dev_components" style={box} />,
  GodotWindow: () => (
    <GodotWindow title="Map" width={200} height={100} visible={false}>
      <Text>Map</Text>
    </GodotWindow>
  ),
  Image: () => <Image source={badge} style={box} />,
  ImageBackground: () => (
    <ImageBackground source={badge} style={box}>
      <Text>Badge</Text>
    </ImageBackground>
  ),
  KeyboardAvoidingView: () => (
    <KeyboardAvoidingView behavior="padding" style={box}>
      <Text>Name</Text>
    </KeyboardAvoidingView>
  ),
  Modal: ({record}) => (
    <Modal transparent onRequestClose={() => {}}>
      <View style={{padding: 20}}>
        <Pressable onPress={() => record('press')} style={box} />
      </View>
    </Modal>
  ),
  Pressable: ({record}) => <Pressable onPress={() => record('press')} style={({pressed}) => [box, pressed && {opacity: 0.5}]} />,
  ScrollView: () => (
    <ScrollView style={box}>
      <Text style={{height: 300}}>Long</Text>
    </ScrollView>
  ),
  SectionList: () => (
    <SectionList style={box} sections={sections} keyExtractor={item => item} renderItem={row} renderSectionHeader={sectionHeader} />
  ),
  Slider: ({record}) => <Slider style={{width: 200}} onSlidingComplete={() => record('press')} />,
  Switch: ({record}) => <Switch value={false} onValueChange={() => record('press')} />,
  Text: ({record}) => (
    <Text onPress={() => record('press')} style={box}>
      Text <Text style={{fontWeight: 'bold'}}>bold</Text>
    </Text>
  ),
  TextInput: ({record}) => (
    <View>
      <TextInput
        style={box}
        placeholder="Name"
        onFocus={() => record('press')}
        onBlur={() => record('blur')}
        onChangeText={text => record('text ' + text)}
      />
      <TextInput multiline defaultValue="Two\nlines" style={box} />
    </View>
  ),
  TouchButton: ({record}) => <TouchButton onPress={() => record('press')} style={box} />,
  TouchableHighlight: ({record}) => (
    <TouchableHighlight onPress={() => record('press')}>
      <View style={box} />
    </TouchableHighlight>
  ),
  TouchableOpacity: ({record}) => <TouchableOpacity onPress={() => record('press')} style={box} />,
  TouchableWithoutFeedback: ({record}) => (
    <TouchableWithoutFeedback onPress={() => record('press')}>
      <View style={box} />
    </TouchableWithoutFeedback>
  ),
  View: () => <View style={box} />,
  VirtualizedList: () => (
    <VirtualizedList
      style={box}
      data={['Sword', 'Shield']}
      getItem={(data, index) => data[index]}
      getItemCount={data => data.length}
      keyExtractor={item => item}
      renderItem={row}
    />
  ),
  VirtualizedSectionList: () => (
    <VirtualizedSectionList
      style={box}
      sections={sections}
      getItem={(data, index) => data[index]}
      getItemCount={data => data.length}
      keyExtractor={item => item}
      renderItem={row}
      renderSectionHeader={sectionHeader}
    />
  ),
  experimental_LayoutConformance: () => (
    <LayoutConformance mode="strict">
      <View style={box} />
    </LayoutConformance>
  ),
};

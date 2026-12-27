import React, {useState} from 'react';
import {AppRegistry, ScrollView, TextInput} from 'react-native';

global.__textInput = {contentHeights: []};

function TextInputApp() {
  const [value, setValue] = useState('');
  const [phone, setPhone] = useState({});
  global.__textInput.setValue = setValue;
  global.__textInput.setPhone = setPhone;
  return (
    <ScrollView contentContainerStyle={{alignItems: 'flex-start'}}>
      <TextInput
        nativeID="notes"
        multiline
        style={{width: 200}}
        onContentSizeChange={event => global.__textInput.contentHeights.push(event.nativeEvent.contentSize.height)}
      />
      <TextInput nativeID="controlled" multiline style={{width: 200, padding: 8, fontSize: 24}} value={value} onChangeText={setValue} />
      <TextInput nativeID="hint" multiline style={{width: 200}} placeholder={'one\ntwo\nthree'} />
      <TextInput nativeID="styled" multiline style={{width: 100, lineHeight: 40, textTransform: 'uppercase'}} defaultValue="a line that wraps" />
      <TextInput nativeID="fitted" />
      <TextInput nativeID="phone" style={{width: 200}} defaultValue="1234" {...phone} />
      <TextInput nativeID="phoneNotes" multiline style={{width: 200}} defaultValue="1234" {...phone} />
    </ScrollView>
  );
}

AppRegistry.registerComponent('TextInputApp', () => TextInputApp);

import React, {useContext, useEffect} from 'react';
import {AppRegistry, View} from 'react-native';
import {RootTagContext} from 'react-native/Libraries/ReactNative/RootTag';
import {onGodotMessage, postGodotMessage, useGodotMessage, usePostGodotMessage} from 'godot-react-native/messages';
import {getGodotModule} from 'godot-react-native/modules';
import {useScoreboard} from 'godot-react-native-script-example';

const communication = (global.__communication = {rootMessages: [], applicationMessages: [], scores: [], scoreboards: {}, asyncScores: []});

// Application messages come back with the same payload under another name.
onGodotMessage('broadcast', payload => {
  communication.applicationMessages.push(payload);
  postGodotMessage('broadcast-ack', payload);
});

function MessagesApp() {
  const post = usePostGodotMessage();
  useGodotMessage('ping', payload => {
    communication.rootMessages.push(payload);
    post('pong', payload);
  });
  useEffect(() => {
    const subscription = onGodotMessage('early-broadcast', () => {
      communication.earlyBroadcasts = (communication.earlyBroadcasts ?? 0) + 1;
    });
    return () => subscription.remove();
  }, []);
  return <View style={{flex: 1}} />;
}

function ModuleApp() {
  const rootTag = useContext(RootTagContext);
  const scoreboard = useScoreboard();
  if (scoreboard) {
    communication.scores.push(scoreboard.score);
    communication.scoreboards[rootTag] = scoreboard;
  }
  return <View style={{flex: 1, backgroundColor: '#223344'}} />;
}

global.__scoreboardAdd = (rootTag, points) => communication.scoreboards[rootTag].add(points);
global.__scoreboardAddLater = (rootTag, points) => {
  communication.scoreboards[rootTag].addLater(points).then(score => communication.asyncScores.push(score));
};
global.__moduleReady = name => getGodotModule(name).ready;
const postingError = (name, payload) => {
  try {
    postGodotMessage(name, payload);
    return null;
  } catch (error) {
    return `${error.code} ${error.message}`;
  }
};
global.__postObjectMessage = () => postingError('object', {node: {$godot: 'Object', handle: '1'}});
global.__postCyclicMessage = () => {
  const item = {name: 'sword'};
  item.owner = {items: [item]};
  return postingError('cyclic', item);
};
global.__postNulName = () => postingError('ping\0', null);

AppRegistry.registerComponent('GodotMessagesApp', () => MessagesApp);
AppRegistry.registerComponent('GodotModuleApp', () => ModuleApp);

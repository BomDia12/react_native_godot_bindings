'use strict';
import React from 'react';
import UpstreamScrollView from 'react-native/Libraries/Components/ScrollView/ScrollView';

// The upstream component drops pagingEnabled outside iOS and Android, so a page
// goes to the native view as an interval, which it takes for its own length.
const PAGE = -1;

function ScrollView({pagingEnabled, snapToInterval, snapToOffsets, ...props}) {
  return (
    <UpstreamScrollView
      {...props}
      snapToInterval={snapToInterval ?? (pagingEnabled === true && snapToOffsets == null ? PAGE : undefined)}
      snapToOffsets={snapToOffsets}
    />
  );
}
ScrollView.displayName = 'ScrollView';
ScrollView.Context = UpstreamScrollView.Context;

export default ScrollView;

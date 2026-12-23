'use strict';

import processBackgroundImage from 'react-native/Libraries/StyleSheet/processBackgroundImage';

// ReactCommon reads color 0 as "no color", which marks a transition hint, so
// transparent stops use another color without any opacity.
const TRANSPARENT = 0x00000001;

export default backgroundImage =>
  processBackgroundImage(backgroundImage).map(image => ({
    ...image,
    colorStops: image.colorStops.map(stop =>
      stop.color === 0 ? {...stop, color: TRANSPARENT} : stop,
    ),
  }));

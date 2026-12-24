'use strict';

import ReactNativeStyleAttributes, {
  colorAttribute,
} from 'react-native/Libraries/Components/View/ReactNativeStyleAttributes';

const optionalRecord = value => {
  if (value == null) {
    return null;
  }
  const result = {};
  for (const key of Object.keys(value)) {
    if (value[key] !== undefined) {
      result[key] = value[key];
    }
  }
  return result;
};

const bubble = name => ({
  phasedRegistrationNames: {
    captured: name + 'Capture',
    bubbled: name,
  },
});

const enterLeave = name => ({
  phasedRegistrationNames: {
    captured: name + 'Capture',
    bubbled: name,
    skipBubbling: true,
  },
});

const bubblingEventTypes = {
  topBlur: bubble('onBlur'),
  topClick: bubble('onClick'),
  topMiddleClick: bubble('onMiddleClick'),
  topRightClick: bubble('onRightClick'),
  topFocus: bubble('onFocus'),
  topKeyDown: bubble('onKeyDown'),
  topKeyUp: bubble('onKeyUp'),
  topTouchCancel: bubble('onTouchCancel'),
  topTouchEnd: bubble('onTouchEnd'),
  topTouchMove: bubble('onTouchMove'),
  topTouchStart: bubble('onTouchStart'),
  topPointerCancel: bubble('onPointerCancel'),
  topPointerDown: bubble('onPointerDown'),
  topPointerEnter: enterLeave('onPointerEnter'),
  topPointerLeave: enterLeave('onPointerLeave'),
  topPointerMove: bubble('onPointerMove'),
  topPointerOut: bubble('onPointerOut'),
  topPointerOver: bubble('onPointerOver'),
  topPointerUp: bubble('onPointerUp'),
  topGotPointerCapture: bubble('onGotPointerCapture'),
  topLostPointerCapture: bubble('onLostPointerCapture'),
};

const directEventTypes = {
  topLayout: {registrationName: 'onLayout'},
  topGodotContextMenuAction: {registrationName: 'onGodotContextMenuAction'},
  topGodotDrop: {registrationName: 'onGodotDrop'},
  topGodotDragEnd: {registrationName: 'onGodotDragEnd'},
  topAccessibilityAction: {registrationName: 'onAccessibilityAction'},
};

const validAttributes = {
  allowFontScaling: true,
  maxFontSizeMultiplier: true,
  ...ReactNativeStyleAttributes,
  style: ReactNativeStyleAttributes,
  backgroundColor: colorAttribute,
  borderColor: colorAttribute,
  color: colorAttribute,
  collapsable: true,
  collapsableChildren: true,
  display: true,
  focusable: true,
  hasTVPreferredFocus: true,
  hitSlop: true,
  nextFocusDown: true,
  nextFocusForward: true,
  nextFocusLeft: true,
  nextFocusRight: true,
  nextFocusUp: true,
  nativeID: true,
  onClick: true,
  onClickCapture: true,
  onMiddleClick: true,
  onMiddleClickCapture: true,
  onRightClick: true,
  onRightClickCapture: true,
  godotContextMenu: true,
  godotThemeType: true,
  godotStyleBox: true,
  godotMaterial: true,
  godotShaderParameters: true,
  tooltip: true,
  godotDragData: true,
  godotDragPreview: {process: source => require('react-native/Libraries/Image/resolveAssetSource').default(source)},
  godotDropTypes: true,
  onGodotDrop: true,
  onGodotDragEnd: true,
  onGodotContextMenuAction: true,
  accessible: true,
  accessibilityLabel: true,
  accessibilityRole: true,
  role: true,
  accessibilityHint: true,
  accessibilityState: {process: optionalRecord},
  accessibilityValue: {process: optionalRecord},
  accessibilityActions: {process: value => value?.map(optionalRecord)},
  accessibilityElementsHidden: true,
  accessibilityLiveRegion: true,
  accessibilityViewIsModal: true,
  importantForAccessibility: true,
  onAccessibilityAction: true,
  onFocus: true,
  onBlur: true,
  onKeyDown: true,
  onKeyUp: true,
  onLayout: true,
  onStartShouldSetResponder: true,
  onStartShouldSetResponderCapture: true,
  onMoveShouldSetResponder: true,
  onMoveShouldSetResponderCapture: true,
  onPointerCancel: true,
  onPointerDown: true,
  onPointerEnter: true,
  onPointerEnterCapture: true,
  onPointerLeave: true,
  onPointerLeaveCapture: true,
  onPointerMove: true,
  onPointerMoveCapture: true,
  onPointerOut: true,
  onPointerOutCapture: true,
  onPointerOver: true,
  onPointerOverCapture: true,
  onPointerUp: true,
  onTouchCancel: true,
  onTouchEnd: true,
  onTouchMove: true,
  onTouchStart: true,
  opacity: true,
  overflow: true,
  pointerEvents: true,
  testID: true,
};

export default {bubblingEventTypes, directEventTypes, validAttributes};

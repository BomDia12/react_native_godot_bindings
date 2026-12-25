'use strict';

import parsePlatformColorArgs from 'react-native/Libraries/StyleSheet/parsePlatformColorArgs';

const toByte = channel => Math.round(Math.min(Math.max(channel, 0), 1) * 255);

// Each name is a color of the root's Godot theme, as 'Type/name'. The first the
// theme has is used, and it follows the theme.
export const PlatformColor = (...args) => ({theme_colors: parsePlatformColorArgs(args).names});

// Colors that come from Godot, such as a contract's, become React Native's
// 0xrrggbbaa. Channels brighter than white show as white, as in Godot's 2D.
export const normalizeColorObject = color => {
  if (color.$godot === 'Color') {
    return ((toByte(color.r) << 24) | (toByte(color.g) << 16) | (toByte(color.b) << 8) | toByte(color.a)) >>> 0;
  }
  return 'theme_colors' in color ? color : null;
};
export const processColorObject = color => color;

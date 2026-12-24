'use strict';

// Each name is a color of the root's Godot theme, as 'Type/name'. The first the
// theme has is used, and it follows the theme.
export const PlatformColor = (...names) => ({theme_colors: names});
export const normalizeColorObject = color =>
  'theme_colors' in color ? color : null;
export const processColorObject = color => color;

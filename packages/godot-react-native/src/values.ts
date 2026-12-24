import type {GodotColor, GodotInt64, GodotRect2, GodotTransform2D, GodotVector2, GodotVector3} from './godot';

export const int64 = (value: bigint | number | string): GodotInt64 => ({$godot: 'int64', value: String(value)});
export const color = (r: number, g: number, b: number, a = 1): GodotColor => ({$godot: 'Color', r, g, b, a}) as GodotColor;
export const vector2 = (x: number, y: number): GodotVector2 => ({$godot: 'Vector2', x, y});
export const vector3 = (x: number, y: number, z: number): GodotVector3 => ({$godot: 'Vector3', x, y, z});
export const rect2 = (x: number, y: number, width: number, height: number): GodotRect2 => ({
  $godot: 'Rect2',
  x,
  y,
  width,
  height,
});
/** The columns of a Godot Transform2D: the x axis, the y axis and the origin. */
export const transform2d = (xx: number, xy: number, yx: number, yy: number, ox: number, oy: number): GodotTransform2D => ({$godot: 'Transform2D', xx, xy, yx, yy, ox, oy});

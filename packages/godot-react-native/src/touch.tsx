import React, {type ComponentType, type ReactNode, type RefAttributes, forwardRef, useEffect, useRef, useState} from 'react';
import {type GestureResponderEvent, type HostInstance, type StyleProp, View, type ViewProps, type ViewStyle} from 'react-native';

/** Where a finger is in its root, and how far it moved since it touched the view. */
export type Finger = {x: number; y: number; dx: number; dy: number};
export type FingerHandlers = {
  onStart?: (finger: Finger) => void;
  onMove?: (finger: Finger) => void;
  /** canceled tells that the finger didn't lift: Godot took the touch, or the view was unmounted or disabled. */
  onEnd?: (finger: Finger, canceled: boolean) => void;
};
type FingerProps = Required<Pick<ViewProps, 'onTouchStart' | 'onTouchMove' | 'onTouchEnd' | 'onTouchCancel'>>;

/**
 * Follows the first finger that touches a view until it lifts, whatever other
 * fingers do, as a Godot TouchScreenButton does. React Native's responder system,
 * under Pressable and PanResponder, serves one view of the application at a time.
 * Spread the result on the View.
 */
export function useFinger(handlers: FingerHandlers, disabled = false): FingerProps {
  const latest = useRef(handlers);
  latest.current = handlers;
  const held = useRef<{identifier: number; finger: Finger} | null>(null);
  const end = (canceled: boolean) => {
    if (held.current) {
      const {finger} = held.current;
      held.current = null;
      latest.current.onEnd?.(finger, canceled);
    }
  };
  useEffect(() => () => end(true), [disabled]);

  const start = ({nativeEvent}: GestureResponderEvent) => {
    if (disabled || held.current) {
      return;
    }
    const [touch] = nativeEvent.changedTouches;
    const finger = {x: touch.pageX, y: touch.pageY, dx: 0, dy: 0};
    held.current = {identifier: touch.identifier, finger};
    latest.current.onStart?.(finger);
  };
  // Moves to the event's position; false when the event is another finger's.
  const follow = ({nativeEvent}: GestureResponderEvent) => {
    const touch = nativeEvent.changedTouches.find(({identifier}) => identifier === held.current?.identifier);
    if (!touch || !held.current) {
      return false;
    }
    const {x, y, dx, dy} = held.current.finger;
    held.current.finger = {x: touch.pageX, y: touch.pageY, dx: dx + touch.pageX - x, dy: dy + touch.pageY - y};
    return true;
  };
  return {
    onTouchStart: start,
    onTouchMove: event => {
      if (follow(event)) {
        latest.current.onMove?.(held.current!.finger);
      }
    },
    onTouchEnd: event => {
      if (follow(event)) {
        end(false);
      }
    },
    onTouchCancel: event => {
      if (follow(event)) {
        end(true);
      }
    },
  };
}

export type TouchButtonState = {pressed: boolean};
export type TouchButtonProps = Omit<ViewProps, 'children' | 'style' | 'pointerEvents' | keyof FingerProps> & {
  /** Called as a finger touches the button. */
  onPressIn?: () => void;
  /** Called as that finger lifts, wherever it is by then. */
  onPressOut?: () => void;
  /** Called before onPressOut when the finger lifts over the button. */
  onPress?: () => void;
  disabled?: boolean;
  children?: ReactNode | ((state: TouchButtonState) => ReactNode);
  style?: StyleProp<ViewStyle> | ((state: TouchButtonState) => StyleProp<ViewStyle>);
};

function isOver(event: GestureResponderEvent, hitSlop: ViewProps['hitSlop']): boolean {
  const {left, top, right, bottom} = (event.currentTarget as HostInstance).getBoundingClientRect();
  const slop = typeof hitSlop === 'number' ? {left: hitSlop, top: hitSlop, right: hitSlop, bottom: hitSlop} : hitSlop;
  const [{pageX, pageY}] = event.nativeEvent.changedTouches;
  return pageX >= left - (slop?.left ?? 0) && pageX <= right + (slop?.right ?? 0) && pageY >= top - (slop?.top ?? 0) && pageY <= bottom + (slop?.bottom ?? 0);
}

/**
 * A button for on-screen game controls: each one follows its own finger, so
 * several work at once, and stays pressed until that finger lifts, as a Godot
 * TouchScreenButton does.
 */
export const TouchButton: ComponentType<TouchButtonProps & RefAttributes<HostInstance>> = forwardRef<HostInstance, TouchButtonProps>(function TouchButton(
  {onPressIn, onPressOut, onPress, disabled = false, children, style, ...props},
  ref,
) {
  const [pressed, setPressed] = useState(false);
  const liftedOver = useRef(false);
  const finger = useFinger(
    {
      onStart: () => {
        setPressed(true);
        onPressIn?.();
      },
      onEnd: (_finger, canceled) => {
        setPressed(false);
        if (liftedOver.current && !canceled) {
          onPress?.();
        }
        onPressOut?.();
      },
    },
    disabled,
  );
  const state = {pressed};
  return (
    <View
      accessible
      accessibilityRole="button"
      {...props}
      {...finger}
      // A keyboard, a gamepad and a screen reader click the button.
      onClick={event => {
        if (!disabled && !('pointerType' in event.nativeEvent)) {
          onPressIn?.();
          onPress?.();
          onPressOut?.();
        }
      }}
      onTouchEnd={event => {
        liftedOver.current = isOver(event, props.hitSlop);
        finger.onTouchEnd(event);
      }}
      ref={ref}
      accessibilityState={{...props.accessibilityState, disabled}}
      pointerEvents="box-only"
      style={typeof style === 'function' ? style(state) : style}>
      {typeof children === 'function' ? children(state) : children}
    </View>
  );
});

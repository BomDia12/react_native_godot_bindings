import {useEffect, useState} from 'react';
import NativeGodotHost from '../specs/NativeGodotHost';
import {toRootTag, useRootTag} from './root-tag';

export type SafeAreaInsets = {
  top: number;
  left: number;
  bottom: number;
  right: number;
};

export type GodotRootState = {
  visible: boolean;
  processing: boolean;
  focused: boolean;
  safeAreaInsets: SafeAreaInsets;
};

export const getRootState = (rootTag: number): GodotRootState => NativeGodotHost.getRootState(toRootTag(rootTag));

export const onRootStateChanged = (rootTag: number, callback: (state: GodotRootState) => void): {remove(): void} =>
  NativeGodotHost.onRootStateChanged(({rootTag: changedRoot, ...state}) => {
    if (changedRoot === rootTag) {
      callback(state);
    }
  });

/** The visibility, processing, window focus and safe area insets of the root the calling component renders in. */
export function useGodotRootState(): GodotRootState {
  const rootTag = useRootTag();
  const [state, setState] = useState(() => getRootState(rootTag));
  useEffect(() => {
    const subscription = onRootStateChanged(rootTag, setState);
    // The state can change between the first render and the subscription.
    setState(getRootState(rootTag));
    return () => subscription.remove();
  }, [rootTag]);
  return state;
}

type DragData = {type: string; [key: string]: unknown};

/** The data of the drag going on in the root the calling component renders in, or null, so views can show where it can drop. */
export function useGodotDrag(): DragData | null {
  const rootTag = useRootTag();
  const [data, setData] = useState<DragData | null>(null);
  useEffect(() => {
    const subscription = NativeGodotHost.onDragChanged(change => {
      const {rootTag: changedRoot, data: changedData} = change as {rootTag: number; data?: DragData};
      if (changedRoot === rootTag) {
        setData(changedData ?? null);
      }
    });
    return () => subscription.remove();
  }, [rootTag]);
  return data;
}

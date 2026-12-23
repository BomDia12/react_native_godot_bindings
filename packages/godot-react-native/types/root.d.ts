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

export function getRootState(rootTag: number): GodotRootState;
export function onRootStateChanged(rootTag: number, callback: (state: GodotRootState) => void): {remove(): void};
export function useGodotRootState(): GodotRootState;

export function useGodotDrag(): {type: string; [key: string]: unknown} | null;

import {useCallback, useEffect, useRef} from 'react';
import NativeGodotHost from '../specs/NativeGodotHost';
import {useRootTag} from './root-tag';

// Skips what it has seen, so a cyclic value ends here and fails in its conversion.
function carriesObject(value: unknown, seen = new Set<unknown>()): boolean {
  if (value == null || typeof value !== 'object' || ArrayBuffer.isView(value) || seen.has(value)) {
    return false;
  }
  seen.add(value);
  return (value as {$godot?: unknown}).$godot === 'Object' || Object.values(value).some(field => carriesObject(field, seen));
}

// Without a root tag, messages go to and come from ReactNativeHost instead of
// one root. Object handles belong to scene bindings and modules, which resolve
// them; a message would hand Godot the bare handle.
export function postGodotMessage(name: string, payload: unknown = null, rootTag: number | null = null): void {
  if (carriesObject(payload)) {
    throw Object.assign(new Error('Godot messages cannot carry Godot objects; pass them through a scene binding or module.'), {code: 'E_VALIDATION'});
  }
  NativeGodotHost.postMessage(rootTag, name, payload);
}

export function onGodotMessage<T = unknown>(name: string, handler: (payload: T) => void, rootTag: number | null = null): {remove(): void} {
  return NativeGodotHost.onMessage(message => {
    if (message?.name === name && message.rootTag === rootTag) {
      handler(message.payload as T);
    }
  });
}

/** Receives the messages Godot posts to the root the calling component renders in. */
export function useGodotMessage<T = unknown>(name: string, handler: (payload: T) => void): void {
  const rootTag = useRootTag();
  const latestHandler = useRef(handler);
  latestHandler.current = handler;
  useEffect(() => {
    const subscription = onGodotMessage<T>(name, payload => latestHandler.current(payload), rootTag);
    return () => subscription.remove();
  }, [name, rootTag]);
}

export function usePostGodotMessage(): (name: string, payload?: unknown) => void {
  const rootTag = useRootTag();
  return useCallback((name: string, payload?: unknown) => postGodotMessage(name, payload, rootTag), [rootTag]);
}

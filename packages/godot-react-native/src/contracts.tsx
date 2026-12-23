import React, {type ComponentType, useEffect, useMemo, useState} from 'react';
import {callAsync, type GodotSceneChange, onChanged, watchSnapshots} from './scene';

type Values = Record<string, unknown>;

// Contracts name things in snake_case, as Godot does; components receive
// camelCase props, as React does. An underscore before a digit stays, so names
// convert back unchanged.
const camelCase = (name: string) => name.replace(/_([a-z])/g, (_match, letter: string) => letter.toUpperCase());
const snakeCase = (name: string) => name.replace(/[A-Z]/g, letter => '_' + letter.toLowerCase());

function renameKeys(value: unknown, rename: (name: string) => string): unknown {
  if (Array.isArray(value)) {
    return value.map(element => renameKeys(element, rename));
  }
  if (value === null || typeof value !== 'object' || '$godot' in value) {
    return value;
  }
  return Object.fromEntries(Object.entries(value).map(([key, field]) => [rename(key), renameKeys(field, rename)]));
}

// The root's contract values, starting from the props the surface started
// with. A snapshot when the binding connects catches writes made before; after
// that every change carries the values.
function useContract(rootTag: number, initial: Values): {values: Values; handle: string | null} {
  const [contract, setContract] = useState<{values: Values; handle: string | null}>({values: initial, handle: null});
  useEffect(() => {
    let sequence = -1;
    const accept = (change: GodotSceneChange) => {
      if (change.sequence <= sequence) {
        return false;
      }
      sequence = change.sequence;
      return true;
    };
    const changes = onChanged(rootTag, change => {
      if (change.event === 'changed' && accept(change)) {
        setContract(current => ({...current, values: (change.payload as {values: Values}).values}));
      }
    });
    const snapshots = watchSnapshots(rootTag, change => {
      if (accept(change)) {
        setContract(current => (change.ready && change.snapshot ? {values: change.snapshot.payload as Values, handle: change.binding} : {...current, handle: null}));
      }
    });
    return () => {
      changes.remove();
      snapshots.remove();
    };
  }, [rootTag]);
  return contract;
}

/**
 * Wraps a component whose props a Godot contract declares. events maps each
 * contract event to the prop the component calls, such as {mark: 'onMark'}.
 */
export function withGodotContract<P extends object>(Component: ComponentType<P>, events: Record<string, string> = {}): ComponentType<{rootTag: number}> {
  return function GodotContractRoot({rootTag, ...initial}: {rootTag: number}) {
    const {values, handle} = useContract(rootTag, initial);
    const handlers = useMemo(
      () =>
        Object.fromEntries(
          Object.entries(events).map(([event, prop]) => [
            prop,
            (...args: unknown[]) => {
              if (handle == null) {
                console.warn(`The ${event} event was dropped because the root's contract is not connected.`);
                return;
              }
              callAsync(rootTag, handle, event, renameKeys(args, snakeCase) as unknown[]).catch(error => console.error(error));
            },
          ]),
        ),
      [rootTag, handle],
    );
    return <Component {...(renameKeys(values, camelCase) as P)} {...handlers} />;
  };
}

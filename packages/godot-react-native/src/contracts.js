'use strict';

import React, {useEffect, useMemo, useState} from 'react';
import {callAsync, onChanged, watchSnapshots} from './scene';

// Contracts name things in snake_case, as Godot does; components receive
// camelCase props, as React does. An underscore before a digit stays, so names
// convert back unchanged.
const camelCase = name => name.replace(/_([a-z])/g, (_match, letter) => letter.toUpperCase());
const snakeCase = name => name.replace(/[A-Z]/g, letter => '_' + letter.toLowerCase());

function renameKeys(value, rename) {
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
function useContract(rootTag, initial) {
  const [contract, setContract] = useState({values: initial, handle: null});
  useEffect(() => {
    let sequence = -1;
    const accept = change => {
      if (change.sequence <= sequence) {
        return false;
      }
      sequence = change.sequence;
      return true;
    };
    const changes = onChanged(rootTag, change => {
      if (change.event === 'changed' && accept(change)) {
        setContract(current => ({...current, values: change.payload.values}));
      }
    });
    const snapshots = watchSnapshots(rootTag, change => {
      if (accept(change)) {
        setContract(current => (change.ready && change.snapshot ? {values: change.snapshot.payload, handle: change.binding} : {...current, handle: null}));
      }
    });
    return () => {
      changes.remove();
      snapshots.remove();
    };
  }, [rootTag]);
  return contract;
}

// Wraps a component whose props a Godot contract declares. events maps each
// contract event to the prop the component calls, such as {mark: 'onMark'}.
export function withGodotContract(Component, events = {}) {
  return function GodotContractRoot({rootTag, ...initial}) {
    const {values, handle} = useContract(rootTag, initial);
    const handlers = useMemo(
      () =>
        Object.fromEntries(
          Object.entries(events).map(([event, prop]) => [
            prop,
            (...args) => {
              if (handle == null) {
                console.warn(`The ${event} event was dropped because the root's contract is not connected.`);
                return;
              }
              callAsync(rootTag, handle, event, renameKeys(args, snakeCase)).catch(error => console.error(error));
            },
          ]),
        ),
      [rootTag, handle],
    );
    return <Component {...renameKeys(values, camelCase)} {...handlers} />;
  };
}

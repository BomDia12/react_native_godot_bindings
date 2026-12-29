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

// Every change carries all the values, so the parts that stay equal keep their
// identity, which React.memo compares.
function keepUnchanged(previous: any, next: any): any {
  if (previous === null || next === null || typeof previous !== 'object' || typeof next !== 'object') {
    return next;
  }
  const merged: any = Array.isArray(next) ? [] : {};
  for (const key of Object.keys(next)) {
    merged[key] = keepUnchanged(previous[key], next[key]);
  }
  const keys = Object.keys(merged);
  const unchanged = keys.length === Object.keys(previous).length && keys.every(key => Object.is(merged[key], previous[key]));
  return unchanged && Array.isArray(previous) === Array.isArray(next) ? previous : merged;
}

const toProps = (values: Values) => renameKeys(values, camelCase) as Values;

// The root's contract values as props, starting from those the surface started
// with. A snapshot when the binding connects catches writes made before; after
// that every change carries the values.
function useContract(rootTag: number, initial: Values): {props: Values; handle: string | null} {
  const [contract, setContract] = useState<{props: Values; handle: string | null}>(() => ({props: toProps(initial), handle: null}));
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
        const props = toProps((change.payload as {values: Values}).values);
        setContract(current => ({...current, props: keepUnchanged(current.props, props)}));
      }
    });
    const snapshots = watchSnapshots(rootTag, change => {
      if (accept(change)) {
        const props = change.ready && change.snapshot ? toProps(change.snapshot.payload as Values) : null;
        setContract(current => (props ? {props: keepUnchanged(current.props, props), handle: change.binding} : {...current, handle: null}));
      }
    });
    return () => {
      changes.remove();
      snapshots.remove();
    };
  }, [rootTag]);
  return contract;
}

/** A contract event's prop, and how many arguments the contract gives it. */
export type GodotContractEvent = {prop: string; arguments: number};

/**
 * Wraps a component whose props a Godot contract declares. events maps each
 * contract event to the prop the component calls: {mark: {prop: 'onMark',
 * arguments: 1}} leaves out what a caller such as onPress passes beyond the
 * contract's arguments, and {mark: 'onMark'} sends everything.
 */
export function withGodotContract<P extends object>(Component: ComponentType<P>, events: Record<string, string | GodotContractEvent> = {}): ComponentType<{rootTag: number}> {
  const component = Component.displayName || Component.name;
  return function GodotContractRoot({rootTag, ...initial}: {rootTag: number}) {
    const {props, handle} = useContract(rootTag, initial);
    const handlers = useMemo(
      () =>
        Object.fromEntries(
          Object.entries(events).map(([event, target]) => {
            const {prop, arguments: count} = typeof target === 'string' ? {prop: target, arguments: undefined} : target;
            const emit = async (...args: unknown[]) => {
              if (handle == null) {
                console.warn(`${component}'s ${event} event was dropped because the root's contract is not connected.`);
                return;
              }
              try {
                await callAsync(rootTag, handle, event, renameKeys(args.slice(0, count), snakeCase) as unknown[]);
              } catch (error) {
                console.error(new Error(`${component}'s ${event} event, sent by ${prop}, failed: ${(error as Error).message}`, {cause: error}));
              }
            };
            return [prop, (...args: unknown[]) => void emit(...args)];
          }),
        ),
      [rootTag, handle],
    );
    return <Component {...(props as P)} {...handlers} />;
  };
}

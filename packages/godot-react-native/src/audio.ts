import {useEffect, useState} from 'react';
import type {ImageSourcePropType} from 'react-native';
import NativeGodotAudio from '../specs/NativeGodotAudio';
import {godotResourcePath} from './asset-source';

/** A res:// path to an AudioStream, or a required asset. */
export type GodotAudioSource = string | ImageSourcePropType;
export type GodotAudioBus = {name: string; volume: number; muted: boolean};

const getBuses = () => NativeGodotAudio.getBuses() as GodotAudioBus[];
const onBusesChanged = (handler: (buses: GodotAudioBus[]) => void): {remove(): void} => NativeGodotAudio.onBusesChanged(handler as (buses: unknown) => void);

export const GodotAudio = {
  play(source: GodotAudioSource, {bus = 'Master', volumeDb = 0, pitchScale = 1}: {bus?: string; volumeDb?: number; pitchScale?: number} = {}): void {
    NativeGodotAudio.play(godotResourcePath(source), bus, volumeDb, pitchScale);
  },
  preload: (sources: readonly GodotAudioSource[]): Promise<void> => NativeGodotAudio.preload(sources.map(godotResourcePath)),
  stopAll: (bus?: string): void => NativeGodotAudio.stopAll(bus ?? null),
  getBuses,
  setBusVolume: (bus: string, linear: number): void => NativeGodotAudio.setBusVolume(bus, linear),
  setBusMute: (bus: string, muted: boolean): void => NativeGodotAudio.setBusMute(bus, muted),
  onBusesChanged,
};

export function useAudioBus(name: string): {volume: number; muted: boolean; setVolume(linear: number): void; setMuted(muted: boolean): void} {
  const find = (buses: GodotAudioBus[]) => buses.find(bus => bus.name === name);
  const [bus, setBus] = useState(() => find(getBuses()));
  useEffect(() => {
    setBus(find(getBuses()));
    const subscription = onBusesChanged(buses => setBus(find(buses)));
    return () => subscription.remove();
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, [name]);
  return {
    volume: bus?.volume ?? 0,
    muted: bus?.muted ?? false,
    setVolume: linear => NativeGodotAudio.setBusVolume(name, linear),
    setMuted: muted => NativeGodotAudio.setBusMute(name, muted),
  };
}

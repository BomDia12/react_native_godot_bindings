import {useContext} from 'react';
import {RootTagContext, type RootTag} from 'react-native';

// Godot and this package's API name roots by number, which React Native's types hide.
export const toRootTag = (rootTag: number) => rootTag as unknown as RootTag;
export const useRootTag = () => useContext(RootTagContext) as unknown as number;

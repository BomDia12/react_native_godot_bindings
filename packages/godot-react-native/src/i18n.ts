import {useEffect, useMemo, useState} from 'react';
import NativeGodotTranslation from '../specs/NativeGodotTranslation';

// Each string crosses to the main thread once per locale, up to a limit that keeps
// counters and interpolated text from growing the cache for as long as a locale lasts.
const MAX_CACHED_TRANSLATIONS = 2048;
let translations = new Map<string, string>();

// Subscribed once for the whole bundle, so nothing reads old strings when GDScript
// changes the locale while no component is listening.
NativeGodotTranslation.onLocaleChanged(() => {
  translations = new Map();
});

function cached(key: string, translate: () => string) {
  let value = translations.get(key);
  if (value === undefined) {
    value = translate();
    if (translations.size >= MAX_CACHED_TRANSLATIONS) {
      translations = new Map();
    }
    translations.set(key, value);
  }
  return value;
}

export function tr(message: string, context = ''): string {
  return cached(`t\u0000${context}\u0000${message}`, () => NativeGodotTranslation.translate(message, context));
}

export function trN(message: string, plural: string, n: number, context = ''): string {
  return cached(`p\u0000${context}\u0000${message}\u0000${plural}\u0000${n}`, () => NativeGodotTranslation.translatePlural(message, plural, n, context));
}

export const getLocale = (): string => NativeGodotTranslation.getLocale();
export const getLoadedLocales = () => NativeGodotTranslation.getLoadedLocales() as string[];

export function setLocale(locale: string): void {
  NativeGodotTranslation.setLocale(locale);
  translations = new Map();
}

export function onLocaleChanged(handler: (locale: string) => void): {remove(): void} {
  return NativeGodotTranslation.onLocaleChanged(handler);
}

export function useTranslation(): {tr: typeof tr; trN: typeof trN; locale: string} {
  const [locale, setCurrentLocale] = useState(getLocale);
  // Godot also reports new catalogs under an unchanged locale, which should rerender.
  const [revision, setRevision] = useState(0);
  useEffect(() => {
    setCurrentLocale(getLocale());
    const subscription = onLocaleChanged(next => {
      setCurrentLocale(next);
      setRevision(current => current + 1);
    });
    return () => subscription.remove();
  }, []);
  // eslint-disable-next-line react-hooks/exhaustive-deps
  return useMemo(() => ({tr: (...args: Parameters<typeof tr>) => tr(...args), trN: (...args: Parameters<typeof trN>) => trN(...args), locale}), [locale, revision]);
}

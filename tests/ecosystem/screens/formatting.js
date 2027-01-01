// Hermes has no Intl here. The polyfills also make toLocaleString() follow its locale.
import '@formatjs/intl-getcanonicallocales/polyfill.js';
import '@formatjs/intl-locale/polyfill.js';
import '@formatjs/intl-pluralrules/polyfill.js';
import '@formatjs/intl-pluralrules/locale-data/en.js';
import '@formatjs/intl-pluralrules/locale-data/pt.js';
import '@formatjs/intl-numberformat/polyfill.js';
import '@formatjs/intl-numberformat/locale-data/en.js';
import '@formatjs/intl-numberformat/locale-data/pt.js';
import dayjs from 'dayjs';
import 'dayjs/locale/pt-br';
import localizedFormat from 'dayjs/plugin/localizedFormat';
import {useState} from 'react';
import {Text, View} from 'react-native';
import {Button} from './controls';

dayjs.extend(localizedFormat);

const gold = 1250000.5;
const price = {style: 'currency', currency: 'BRL'};
const saved = new Date(2026, 11, 31, 20, 30);

export default function Formatting() {
  const [locale, setLocale] = useState('en-US');
  return (
    <View>
      <Text testID="gold">{gold.toLocaleString(locale)}</Text>
      <Text testID="price">{new Intl.NumberFormat(locale, price).format(gold)}</Text>
      <Text testID="saved">{dayjs(saved).locale(locale === 'pt-BR' ? 'pt-br' : 'en').format('LLL')}</Text>
      <Button testID="portuguese" title="Português" onPress={() => setLocale('pt-BR')} />
    </View>
  );
}

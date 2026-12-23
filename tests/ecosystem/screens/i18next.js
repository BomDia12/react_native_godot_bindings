// i18next needs Intl.PluralRules, which Hermes doesn't have on any platform.
import 'intl-pluralrules';
import i18next from 'i18next';
import {Trans, initReactI18next, useTranslation} from 'react-i18next';
import {StyleSheet, Text, View} from 'react-native';
import {Button} from './controls';

i18next.use(initReactI18next).init({
  lng: 'en',
  fallbackLng: 'en',
  resources: {
    en: {
      translation: {
        welcome: 'Welcome, {{name}}',
        coins_one: '{{count}} coin',
        coins_other: '{{count}} coins',
        hint: 'Press <key>P</key> to pause',
      },
    },
    pl: {
      translation: {
        welcome: 'Witaj, {{name}}',
        coins_one: '{{count}} moneta',
        coins_few: '{{count}} monety',
        coins_many: '{{count}} monet',
        hint: 'Naciśnij <key>P</key>, aby wstrzymać',
      },
    },
  },
});

export default function I18next() {
  const {t, i18n} = useTranslation();
  return (
    <View>
      <Text testID="welcome">{t('welcome', {name: 'Ana'})}</Text>
      <Text testID="one">{t('coins', {count: 1})}</Text>
      <Text testID="three">{t('coins', {count: 3})}</Text>
      <Text testID="five">{t('coins', {count: 5})}</Text>
      <Text testID="hint">
        <Trans i18nKey="hint" components={{key: <Text style={styles.key} />}} />
      </Text>
      <Button testID="polish" title="Polski" onPress={() => i18n.changeLanguage('pl')} />
    </View>
  );
}

const styles = StyleSheet.create({
  key: {fontWeight: 'bold'},
});

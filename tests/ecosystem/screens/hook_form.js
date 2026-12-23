import {useState} from 'react';
import {Controller, useForm} from 'react-hook-form';
import {StyleSheet, Text, TextInput, View} from 'react-native';
import {Button} from './controls';

export default function HookForm() {
  const {control, handleSubmit, formState} = useForm({defaultValues: {name: ''}});
  const [submitted, setSubmitted] = useState('nothing');
  return (
    <View>
      <Controller
        name="name"
        control={control}
        rules={{required: 'A name is required', minLength: {value: 3, message: 'The name is too short'}}}
        render={({field: {onBlur, onChange, ref, value}}) => (
          <TextInput ref={ref} testID="name" style={styles.input} onBlur={onBlur} onChangeText={onChange} value={value} />
        )}
      />
      <Text testID="error">{formState.errors.name?.message ?? 'valid'}</Text>
      <Text testID="dirty">{formState.isDirty ? 'edited' : 'untouched'}</Text>
      <Text testID="submitted">{submitted}</Text>
      <Button testID="submit" title="Submit" onPress={handleSubmit(values => setSubmitted(values.name))} />
    </View>
  );
}

const styles = StyleSheet.create({
  input: {width: 200, height: 40},
});

import {useState} from 'react';
import {Pressable} from 'react-native';
import styled, {ThemeProvider} from 'styled-components/native';

const themes = {
  day: {surface: '#ffeecc', text: '#112233'},
  night: {surface: '#112233', text: '#ffeecc'},
};

const Card = styled.View`
  width: ${props => (props.$wide ? 300 : 150)}px;
  padding: 10px 20px;
  border-radius: 8px;
  background-color: ${props => props.theme.surface};
`;

const Title = styled.Text.attrs({numberOfLines: 1})`
  color: ${props => props.theme.text};
  font-size: 24px;
`;

const Toggle = styled(Pressable)`
  width: 200px;
  height: 40px;
`;

export default function StyledComponents() {
  const [name, setName] = useState('day');
  return (
    <ThemeProvider theme={themes[name]}>
      <Card testID="narrow" />
      <Card testID="wide" $wide>
        <Title testID="title">Theme</Title>
      </Card>
      <Toggle testID="toggle" onPress={() => setName('night')} />
    </ThemeProvider>
  );
}

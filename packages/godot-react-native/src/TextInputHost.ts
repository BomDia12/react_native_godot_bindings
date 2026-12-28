import * as NativeComponentRegistry from 'react-native/Libraries/NativeComponent/NativeComponentRegistry';
import {dispatchCommand} from 'react-native/Libraries/ReactNative/RendererProxy';
import {colorAttribute} from 'react-native/Libraries/Components/View/ReactNativeStyleAttributes';

export const NativeCommands = {
  focus: (ref: unknown) => dispatchCommand(ref, 'focus', []),
  blur: (ref: unknown) => dispatchCommand(ref, 'blur', []),
  setTextAndSelection: (ref: unknown, count: number, text: string | null, start: number, end: number) =>
    dispatchCommand(ref, 'setTextAndSelection', [count, text, start, end]),
};
// Focus and blur bubble, as the base view declares them.
const directEventTypes: Record<string, {registrationName: string}> = {};
for (const name of ['Change', 'SelectionChange', 'SubmitEditing', 'EndEditing', 'KeyPress', 'ContentSizeChange']) {
  directEventTypes['top' + name] = {registrationName: 'on' + name};
}
export default NativeComponentRegistry.get('GodotTextInput', () => ({
  uiViewClassName: 'GodotTextInput',
  directEventTypes,
  validAttributes: {
    allowFontScaling: true, maxFontSizeMultiplier: true,
    text: true, multiline: true, mostRecentEventCount: true, selection: true,
    editable: true, readOnly: true, placeholder: true, secureTextEntry: true,
    keyboardType: true, showSoftInputOnFocus: true, selectTextOnFocus: true,
    caretHidden: true, contextMenuHidden: true,
    submitBehavior: true, maxLength: true, autoFocus: true,
    selectionColor: colorAttribute, cursorColor: colorAttribute,
    placeholderTextColor: colorAttribute,
    ...Object.fromEntries(Object.keys(directEventTypes).map(key => [directEventTypes[key].registrationName, true])),
  },
}));

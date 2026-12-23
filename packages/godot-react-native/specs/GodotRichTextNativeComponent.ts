import type * as React from 'react';
import type {CodegenTypes, HostComponent, ViewProps} from 'react-native';
import {codegenNativeCommands, codegenNativeComponent} from 'react-native';

type MetaEvent = {
  meta: string;
};

interface NativeProps extends ViewProps {
  bbcode?: string;
  customEffects?: ReadonlyArray<string>;
  visibleRatio?: CodegenTypes.WithDefault<CodegenTypes.Double, 1>;
  visibleCharactersBehavior?: CodegenTypes.WithDefault<'charsBeforeShaping' | 'charsAfterShaping' | 'glyphsLayoutDirection' | 'glyphsLeftToRight' | 'glyphsRightToLeft', 'charsBeforeShaping'>;
  selectionEnabled?: CodegenTypes.WithDefault<boolean, false>;
  scrollActive?: CodegenTypes.WithDefault<boolean, false>;
  onMetaClick?: CodegenTypes.DirectEventHandler<MetaEvent>;
  onMetaHoverStarted?: CodegenTypes.DirectEventHandler<MetaEvent>;
  onMetaHoverEnded?: CodegenTypes.DirectEventHandler<MetaEvent>;
  onRevealFinished?: CodegenTypes.DirectEventHandler<null>;
}

type NativeType = HostComponent<NativeProps>;

interface NativeCommands {
  readonly reveal: (viewRef: React.ElementRef<NativeType>, toRatio: CodegenTypes.Double, seconds: CodegenTypes.Double) => void;
}

export const Commands: NativeCommands = codegenNativeCommands<NativeCommands>({
  supportedCommands: ['reveal'],
});

export default codegenNativeComponent<NativeProps>('GodotRichText', {
  interfaceOnly: true,
}) as NativeType;

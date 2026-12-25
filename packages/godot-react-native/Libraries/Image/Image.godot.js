'use strict';
import React from 'react';
import ImageViewNativeComponent from 'react-native/Libraries/Image/ImageViewNativeComponent';
import NativeImageLoaderAndroid from 'react-native/Libraries/Image/NativeImageLoaderAndroid';
import {getImageSourcesFromImageProps} from 'react-native/Libraries/Image/ImageSourceUtils';
import {convertObjectFitToResizeMode} from 'react-native/Libraries/Image/ImageUtils';
import resolveAssetSource from 'react-native/Libraries/Image/resolveAssetSource';
import StyleSheet from 'react-native/Libraries/StyleSheet/StyleSheet';

let nextRequestId = 1;

// As on iOS, every source reaches the native component, which loads the one
// that fits the laid-out size.
const Image = React.forwardRef(function Image(props, ref) {
  const {
    source: _source,
    src: _src,
    srcSet: _srcSet,
    alt,
    'aria-busy': ariaBusy,
    'aria-checked': ariaChecked,
    'aria-disabled': ariaDisabled,
    'aria-expanded': ariaExpanded,
    'aria-hidden': ariaHidden,
    'aria-label': ariaLabel,
    'aria-selected': ariaSelected,
    accessibilityState,
    children,
    style,
    resizeMode,
    tintColor,
    ...rest
  } = props;
  if (children != null) {
    throw new Error(
      'The <Image> component cannot contain children. If you want to render content on top of the image, consider using the <ImageBackground> component or absolute positioning.',
    );
  }
  const source = getImageSourcesFromImageProps(props) ?? {uri: undefined};
  const sources = Array.isArray(source) ? source : [source];
  if (source.uri === '') {
    console.warn('source.uri should not be an empty string');
  }
  const size = Array.isArray(source) ? null : {width: source.width ?? props.width, height: source.height ?? props.height};
  const flattened = StyleSheet.flatten(style) ?? {};
  return (
    <ImageViewNativeComponent
      {...rest}
      ref={ref}
      accessible={ariaHidden !== true && (alt !== undefined || props.accessible)}
      accessibilityElementsHidden={ariaHidden ?? props.accessibilityElementsHidden}
      accessibilityLabel={ariaLabel ?? props.accessibilityLabel ?? alt}
      accessibilityState={{
        busy: ariaBusy ?? accessibilityState?.busy,
        checked: ariaChecked ?? accessibilityState?.checked,
        disabled: ariaDisabled ?? accessibilityState?.disabled,
        expanded: ariaExpanded ?? accessibilityState?.expanded,
        selected: ariaSelected ?? accessibilityState?.selected,
      }}
      source={sources}
      resizeMode={convertObjectFitToResizeMode(flattened.objectFit) ?? resizeMode ?? flattened.resizeMode ?? 'cover'}
      tintColor={tintColor ?? flattened.tintColor}
      style={[size, styles.base, style]}
    />
  );
});

const styles = StyleSheet.create({base: {overflow: 'hidden'}});

const reportSize = (promise, uri, success, failure) => {
  if (typeof success === 'function') {
    promise.then(size => success(size.width, size.height)).catch(failure ?? (() => console.warn('Failed to get size for image: ' + uri)));
  }
  return promise;
};

Image.resolveAssetSource = resolveAssetSource;

Image.getSize = (uri, success, failure) => reportSize(NativeImageLoaderAndroid.getSize(uri), uri, success, failure);

Image.getSizeWithHeaders = (uri, headers, success, failure) => reportSize(NativeImageLoaderAndroid.getSizeWithHeaders(uri, headers), uri, success, failure);

Image.prefetch = (url, callback) => {
  const requestId = nextRequestId++;
  callback?.(requestId);
  return NativeImageLoaderAndroid.prefetchImage(url, requestId);
};

Image.prefetchWithMetadata = url => Image.prefetch(url);

Image.abortPrefetch = requestId => NativeImageLoaderAndroid.abortRequest(requestId);

Image.queryCache = urls => NativeImageLoaderAndroid.queryCache(urls);

export default Image;

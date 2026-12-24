/**
 * Copyright (c) Meta Platforms, Inc. and affiliates.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 *
 * @flow strict-local
 * @format
 */

import 'react-native/Libraries/Core/InitializeCore';
// Metro runs the package's setup before the main module only when the bundle
// includes it, and every bundle includes this module through the renderer.
import '../../lib/setup';

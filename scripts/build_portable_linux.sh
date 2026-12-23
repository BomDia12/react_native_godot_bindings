#!/usr/bin/env bash
# Builds the Linux extension libraries of a release into extension/bin/, with ICU, Hermes and
# godot-cpp, in the manylinux_2_28 container that baseline.env pins. They run with glibc 2.28,
# GCC 8's libstdc++ and newer. Run it in a checkout that scripts/bootstrap.sh prepared and that
# holds no host builds, whose objects and CMake caches name the host's compiler.
# JOBS limits the cores it uses, SCONS_CACHE names SCons's cache, inside the checkout, and
# BUILD_HERMES=false keeps the Hermes this script built before. Extra arguments go to SCons.
# Usage: scripts/build_portable_linux.sh [scons args]
set -euo pipefail

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
REPO_ROOT=$(dirname "$SCRIPT_DIR")
IMAGE=godot-react-native-portable-linux
JOBS=${JOBS:-$(nproc)}

# shellcheck source=../baseline.env
source "$REPO_ROOT/baseline.env"

docker build --tag "$IMAGE" - <<DOCKERFILE
FROM $MANYLINUX_IMAGE
RUN dnf install --assumeyes gcc-toolset-$COMPILER_VERSION-gcc-c++ gcc-toolset-$COMPILER_VERSION-libatomic-devel && dnf clean all
RUN /opt/python/cp${PYTHON_VERSION/./}-cp${PYTHON_VERSION/./}/bin/pip install --no-cache-dir scons==$SCONS_VERSION cmake==$CMAKE_VERSION.* ninja==$NINJA_VERSION.*
ENV PATH=/opt/rh/gcc-toolset-$COMPILER_VERSION/root/usr/bin:/opt/python/cp${PYTHON_VERSION/./}-cp${PYTHON_VERSION/./}/bin:/usr/local/bin:/usr/bin:/bin
ENV LD_LIBRARY_PATH=/opt/rh/gcc-toolset-$COMPILER_VERSION/root/usr/lib64
DOCKERFILE

# A worktree and its submodules keep their Git directories in the main checkout.
GIT_DIR=$(git -C "$REPO_ROOT" rev-parse --path-format=absolute --git-common-dir)
docker run --rm --user "$(id -u):$(id -g)" --cpuset-cpus "0-$((JOBS - 1))" --env HOME=/tmp --env JOBS="$JOBS" --env SCONS_CACHE --env BUILD_HERMES="${BUILD_HERMES:-true}" \
	--volume "$REPO_ROOT:$REPO_ROOT" --volume "$GIT_DIR:$GIT_DIR:ro" --workdir "$REPO_ROOT" "$IMAGE" \
	bash -euo pipefail -c '
		if [[ $BUILD_HERMES == true ]]; then
			scripts/build_hermes.sh linux-x86_64-debugger
			scripts/build_hermes.sh linux-x86_64
		fi
		for target in editor template_debug template_release; do scripts/build_extension.sh "$target" "$@"; done
	' bash "$@"

python3 "$SCRIPT_DIR/check_portability.py" "$REPO_ROOT"/extension/bin/libreact_native.linux.*.x86_64.so

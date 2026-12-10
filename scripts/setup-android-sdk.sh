#!/usr/bin/env bash
# Install SDK packages using already installed command-line tools. User accepts SDK licenses interactively.
set -euo pipefail
SDK="${ANDROID_SDK_ROOT:-${ANDROID_HOME:-}}"
[[ -n "$SDK" ]] || { echo 'Set ANDROID_SDK_ROOT first' >&2; exit 1; }
MANAGER="$SDK/cmdline-tools/latest/bin/sdkmanager"
[[ -x "$MANAGER" ]] || { echo 'Install Android SDK Command-line Tools (latest) first' >&2; exit 1; }
"$MANAGER" --sdk_root="$SDK" --licenses
"$MANAGER" --sdk_root="$SDK" --install 'platform-tools' 'platforms;android-35' 'build-tools;35.0.0' 'ndk;28.1.13356709' 'cmake;3.22.1'
rustup target add aarch64-linux-android
bash "$(dirname "$0")/check-toolchain.sh"

#!/usr/bin/env bash
set -u
missing=0
check_cmd(){ if command -v "$1" >/dev/null; then printf 'OK      %s: %s\n' "$1" "$(command -v "$1")"; else printf 'MISSING %s\n' "$1"; missing=1; fi; }
check_path(){ if [[ -e "$1" ]]; then printf 'OK      %s\n' "$1"; else printf 'MISSING %s\n' "$1"; missing=1; fi; }
for tool in java javac git cmake python3 cargo rustup gradle; do check_cmd "$tool"; done
SDK="${ANDROID_SDK_ROOT:-${ANDROID_HOME:-}}"
if [[ -z "$SDK" ]]; then echo 'MISSING ANDROID_SDK_ROOT or ANDROID_HOME'; missing=1
else
  for item in platforms/android-35/android.jar cmake/3.22.1/bin/cmake ndk/28.1.13356709/build/cmake/android.toolchain.cmake build-tools/35.0.0/apksigner build-tools/35.0.0/zipalign; do check_path "$SDK/$item"; done
fi
exit "$missing"

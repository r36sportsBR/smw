#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p vendor
if [[ ! -d vendor/SDL/.git ]]; then
  git clone --depth 1 --branch release-2.28.5 https://github.com/libsdl-org/SDL.git vendor/SDL
fi
git -C vendor/SDL rev-parse HEAD
git -C vendor/SDL describe --tags --exact-match HEAD | grep -Fx release-2.28.5
if [[ -z "${ANDROID_HOME:-${ANDROID_SDK_ROOT:-}}" ]]; then echo "Set ANDROID_HOME to your Android SDK"; exit 2; fi
export ANDROID_HOME="${ANDROID_HOME:-$ANDROID_SDK_ROOT}"
SDKMANAGER="$ANDROID_HOME/cmdline-tools/latest/bin/sdkmanager"
[[ -x "$SDKMANAGER" ]] || { echo "Install Android command-line tools at $SDKMANAGER"; exit 2; }
"$SDKMANAGER" 'platforms;android-35' 'build-tools;35.0.0' 'ndk;26.3.11579264' 'cmake;3.22.1'
if [[ ! -x vendor/gradle-8.9/bin/gradle ]]; then
  curl --fail --location --retry 3 https://services.gradle.org/distributions/gradle-8.9-bin.zip -o vendor/gradle-8.9-bin.zip
  curl --fail --location --retry 3 https://services.gradle.org/distributions/gradle-8.9-bin.zip.sha256 -o vendor/gradle-8.9-bin.zip.sha256
  echo "$(cat vendor/gradle-8.9-bin.zip.sha256)  vendor/gradle-8.9-bin.zip" | sha256sum -c -
  unzip -q vendor/gradle-8.9-bin.zip -d vendor
fi
vendor/gradle-8.9/bin/gradle --no-daemon :app:assembleDebug 2>&1 | tee build-android.log
unzip -l app/build/outputs/apk/debug/app-debug.apk | grep 'lib/armeabi-v7a/'

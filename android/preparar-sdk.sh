#!/usr/bin/env bash
set -euo pipefail
export ANDROID_HOME="${ANDROID_HOME:-${ANDROID_SDK_ROOT:-$HOME/android-sdk}}"
dest="$ANDROID_HOME/cmdline-tools/latest"
if [[ ! -x "$dest/bin/sdkmanager" ]]; then
  tmp="$(mktemp -d)"
  trap 'rm -rf "$tmp"' EXIT
  curl --fail --location --retry 3 https://dl.google.com/android/repository/commandlinetools-linux-15859902_latest.zip -o "$tmp/tools.zip"
  echo "4e4c464f145a7512b57d088ac6c278c03c9eea610886b35a5e0804e74eedf583  $tmp/tools.zip" | sha256sum -c -
  unzip -q "$tmp/tools.zip" -d "$tmp"
  mkdir -p "$(dirname "$dest")"
  [[ ! -e "$dest" ]] || { echo "Incomplete SDK at $dest; move it aside manually"; exit 2; }
  mv "$tmp/cmdline-tools" "$dest"
fi
"$dest/bin/sdkmanager" --licenses
echo "SDK: $ANDROID_HOME"
echo "Export ANDROID_HOME in your shell before running android/build.sh."

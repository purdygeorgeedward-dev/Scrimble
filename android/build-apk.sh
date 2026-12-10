#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
sdk="${ANDROID_SDK_ROOT:-${ANDROID_HOME:-}}"
if [[ -z "$sdk" ]]; then
  echo "Set ANDROID_SDK_ROOT to an Android SDK with platform 35 and build tools 35." >&2
  exit 1
fi
tools="${ANDROID_BUILD_TOOLS:-$sdk/build-tools/35.0.0}"
platform="$sdk/platforms/android-35/android.jar"
build="$PWD/build"
mkdir -p "$build/classes" "$build/dex"
"$tools/aapt2" compile --dir res -o "$build/resources.zip"
"$tools/aapt2" link -I "$platform" --manifest AndroidManifest.xml \
  -A editor -o "$build/resources.apk" "$build/resources.zip"
javac --release 8 -classpath "$platform" -d "$build/classes" src/org/scrimble/app/MainActivity.java
jar --create --file "$build/classes.jar" -C "$build/classes" .
"$tools/d8" --min-api 26 --lib "$platform" --output "$build/dex" "$build/classes.jar"
cp "$build/resources.apk" "$build/unaligned.apk"
(cd "$build/dex" && zip -q -j "$build/unaligned.apk" classes.dex)
"$tools/zipalign" -f 4 "$build/unaligned.apk" "$build/aligned.apk"
if [[ ! -f "$build/debug.keystore" ]]; then
  keytool -genkeypair -keystore "$build/debug.keystore" -storepass android -keypass android \
    -alias androiddebugkey -dname "CN=Scrimble Debug" -keyalg RSA -keysize 2048 -validity 10000
fi
"$tools/apksigner" sign --ks "$build/debug.keystore" --ks-pass pass:android \
  --out "$build/scrimble-debug.apk" "$build/aligned.apk"
"$tools/apksigner" verify "$build/scrimble-debug.apk"
echo "$build/scrimble-debug.apk"

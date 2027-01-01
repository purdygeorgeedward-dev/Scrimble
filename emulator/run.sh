#!/bin/bash
# SCRIMBLE 2026-12-31: the emulator part of .github/workflows/emulator-test.yml.
# Installs apk/*.apk, starts Scrimble, follows emulator/steps.txt, and collects what happened in emu-out/.
# steps.txt lines:  wait SECONDS | shot NAME | tap X Y NAME | double X Y NAME | swipe X1 Y1 X2 Y2 NAME
#                   | back NAME | monkey COUNT SEED NAME          (screen pixels, # = comment)
# When Scrimble's process is gone after a step, its own log (with the crash report) is saved at once and it is
# started again, so one run can catch more than one crash.
set -u
OUT=emu-out
mkdir -p "$OUT"
PKG=org.qtproject.example.scribus_app
DATA=/data/data/$PKG
A11Y=${A11Y:-0}
DEATHS=0
log() { echo "$(date -u +%H:%M:%S) $*" | tee -a "$OUT/steps.log"; }
shot() { adb exec-out screencap -p > "$OUT/$1.png" 2>/dev/null; log "screenshot $1"; }
alive() { adb shell pidof "$PKG" < /dev/null | tr -d '\r'; }
a11y() {
  # Reading the screen's accessibility tree makes Qt switch its accessibility support on.
  [ "$A11Y" = 1 ] || return 0
  adb shell uiautomator dump /sdcard/ui.xml < /dev/null >> "$OUT/steps.log" 2>&1
  adb shell cat /sdcard/ui.xml < /dev/null > "$OUT/ui-$1.xml" 2>/dev/null
}
start_app() {
  log "starting Scrimble"
  adb shell monkey -p "$PKG" -c android.intent.category.LAUNCHER 1 >> "$OUT/steps.log" 2>&1 < /dev/null
}
check() {
  [ -n "$(alive)" ] && return 0
  DEATHS=$((DEATHS+1))
  log "DIED after step '$1' (death $DEATHS)"
  adb shell "cat $DATA/files/scrimble_log.txt" < /dev/null > "$OUT/died-$DEATHS-after-$1.log" 2>&1
  shot "died-$DEATHS"
  if [ "$DEATHS" -lt 4 ]; then start_app; sleep 90; shot "restarted-$DEATHS"; fi
}

adb root >/dev/null 2>&1; sleep 3; adb wait-for-device
adb shell settings put global hide_error_dialogs 1
# The owner's phone: Samsung Galaxy A26, 1080x2340, Android 16.
adb shell wm size 1080x2340; adb shell wm density 450
{ adb shell getprop ro.product.cpu.abilist; adb shell getprop ro.dalvik.vm.native.bridge; adb shell wm size; adb shell wm density; } > "$OUT/device.txt" 2>&1
adb install -r -g apk/*.apk >> "$OUT/steps.log" 2>&1
adb logcat -G 16M; adb logcat -c
adb logcat -v threadtime > "$OUT/logcat.txt" 2>&1 &
LOGCAT=$!
start_app

while read -r cmd a b c d e <&3; do
  case "$cmd" in
    ''|\#*) continue ;;
    wait) sleep "$a"; log "waited $a s, pid: $(alive)" ;;
    shot) shot "$a"; a11y "$a" ;;
    tap) a11y "before-$c"; adb shell input tap "$a" "$b" < /dev/null; log "tap $a $b ($c)"; sleep 6; shot "after-$c"; check "$c" ;;
    double) adb shell "input tap $a $b; input tap $a $b" < /dev/null; log "double tap $a $b ($c)"; sleep 6; shot "after-$c"; check "$c" ;;
    swipe) a11y "before-$e"; adb shell input swipe "$a" "$b" "$c" "$d" 500 < /dev/null; log "swipe $a $b $c $d ($e)"; sleep 6; shot "after-$e"; check "$e" ;;
    back) adb shell input keyevent KEYCODE_BACK < /dev/null; log "back ($a)"; sleep 4; check "$a" ;;
    monkey) log "monkey $a events, seed $b ($c)"
            adb shell monkey -p "$PKG" -s "$b" --throttle 700 --pct-touch 75 --pct-motion 25 --pct-trackball 0 --pct-nav 0 \
              --pct-majornav 0 --pct-syskeys 0 --pct-appswitch 0 --pct-anyevent 0 --pct-flip 0 --pct-pinchzoom 0 --pct-rotation 0 \
              -v -v "$a" < /dev/null > "$OUT/monkey-$c.txt" 2>&1
            sleep 5; shot "after-$c"; check "$c" ;;
  esac
done 3< emulator/steps.txt

sleep 3
kill $LOGCAT 2>/dev/null
adb shell "cat $DATA/files/scrimble_log.txt" < /dev/null > "$OUT/scrimble_log.txt" 2>&1
adb shell "cat $DATA/files/scrimble_log.previous.txt" < /dev/null > "$OUT/scrimble_log.previous.txt" 2>&1
mkdir -p "$OUT/tombstones"
adb pull /data/tombstones "$OUT/tombstones" >/dev/null 2>&1 || true
adb shell dumpsys dropbox --print data_app_native_crash > "$OUT/dropbox-native.txt" 2>&1
adb shell dumpsys dropbox --print data_app_crash > "$OUT/dropbox-java.txt" 2>&1
adb shell dumpsys dropbox --print data_app_anr > "$OUT/dropbox-anr.txt" 2>&1
log "done, deaths: $DEATHS"
exit 0

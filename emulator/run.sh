#!/bin/bash
# SCRIMBLE 2026-12-25: the emulator part of .github/workflows/emulator-test.yml.
# Installs the APK, starts Scrimble, follows emulator/steps.txt, and collects what happened in emu-out/.
# steps.txt lines:  wait SECONDS | shot NAME | tap X Y NAME | stacks NAME   (screen pixels, # = comment)
set -u
OUT=emu-out
mkdir -p "$OUT"
PKG=org.qtproject.example.scribus_app
log() { echo "$(date -u +%H:%M:%S) $*" | tee -a "$OUT/steps.log"; }
shot() { adb exec-out screencap -p > "$OUT/$1.png" 2>/dev/null; log "screenshot $1"; }
alive() { adb shell pidof "$PKG" | tr -d '\r'; }
stacks() {
  local pid; pid=$(alive)
  if [ -n "$pid" ]; then
    adb shell debuggerd -b "$pid" > "$OUT/stacks-$1.txt" 2>&1
    log "stacks of pid $pid saved as stacks-$1.txt"
  else
    log "no process for stacks $1"
  fi
}

adb root >/dev/null 2>&1; sleep 3; adb wait-for-device
# No "isn't responding" boxes from the slow emulator over the screenshots.
adb shell settings put global hide_error_dialogs 1
{ adb shell getprop ro.product.cpu.abilist; adb shell getprop ro.dalvik.vm.native.bridge; adb shell wm size; adb shell wm density; } > "$OUT/device.txt" 2>&1
install_run() {
  local apk; apk=$(ls apk/$1/*.apk 2>/dev/null | head -1)
  [ -z "$apk" ] && apk=$(ls apk/*.apk | head -1)
  log "installing $apk"
  adb install -r -g "$apk" >> "$OUT/steps.log" 2>&1
}
# "noinstall" as the first line of steps.txt leaves installing to the steps ("install RUNID").
if ! grep -q '^noinstall' emulator/steps.txt; then
  install_run first
fi
# No start-up scale box (it is not what crashes); the file sits in Scrimble's home folder.
adb shell "mkdir -p /data/data/$PKG/files && echo 0 > /data/data/$PKG/files/scrimble_ui_scale_ask && chmod 666 /data/data/$PKG/files/scrimble_ui_scale_ask" >> "$OUT/steps.log" 2>&1
adb shell "chown \$(stat -c %u /data/data/$PKG) /data/data/$PKG/files /data/data/$PKG/files/scrimble_ui_scale_ask" >> "$OUT/steps.log" 2>&1
adb logcat -c
adb logcat -v threadtime > "$OUT/logcat.txt" 2>&1 &
LOGCAT=$!
start_app() {
  log "starting Scrimble"
  adb shell monkey -p "$PKG" -c android.intent.category.LAUNCHER 1 >> "$OUT/steps.log" 2>&1 < /dev/null
}
grep -q '^noinstall' emulator/steps.txt || start_app

while read -r cmd a b c <&3; do
  case "$cmd" in
    ''|\#*) continue ;;
    wait) sleep "$a"; log "waited $a s, pid: $(alive)" ;;
    shot) shot "$a" ;;
    tap) adb shell input tap "$a" "$b" < /dev/null; log "tap $a $b ($c)"; sleep 4; shot "after-$c"; log "pid after tap: $(alive)" ;;
    stacks) stacks "$a" ;;
    install) install_run "$a" < /dev/null ;;
    start) start_app ;;
    stop) adb shell am force-stop "$PKG" < /dev/null; log "stopped Scrimble" ;;
    files) adb shell "ls -laR /data/data/$PKG/files | head -80" > "$OUT/files-$a.txt" 2>&1 < /dev/null; log "files list $a" ;;
    noinstall) ;;
    env) p=$(alive); adb shell "cat /proc/$p/environ | tr '\\0' '\\n'" > "$OUT/env-$a.txt" 2>&1 < /dev/null
         adb shell "find / -xdev -name 'scrimble_ui_scale*' 2>/dev/null; find /data -name 'scrimble*' 2>/dev/null" > "$OUT/find-$a.txt" 2>&1 < /dev/null
         log "environment and scrimble files $a" ;;
  esac
done 3< emulator/steps.txt

sleep 3
kill $LOGCAT 2>/dev/null
adb shell "ls -l /data/tombstones" > "$OUT/tombstones-list.txt" 2>&1
mkdir -p "$OUT/tombstones"
adb pull /data/tombstones "$OUT/tombstones" >/dev/null 2>&1 || true
adb shell "ls -la /data/data/$PKG/files" > "$OUT/files-list.txt" 2>&1
adb shell "find /data/data/$PKG -maxdepth 4 -name 'scrimble*'" > "$OUT/scrimble-files.txt" 2>&1
for f in $(adb shell "find /data/data/$PKG -maxdepth 4 -name 'scrimble_crash*'" | tr -d '\r'); do
  adb shell "cat $f" > "$OUT/$(basename "$f").txt" 2>&1
done
adb shell dumpsys dropbox --print data_app_native_crash > "$OUT/dropbox-native.txt" 2>&1
adb shell dumpsys dropbox --print data_app_crash > "$OUT/dropbox-java.txt" 2>&1
log "done"
exit 0

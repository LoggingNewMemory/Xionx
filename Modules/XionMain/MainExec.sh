#!/system/bin/sh
settings put global audio_safe_volume_state 0
settings put global bluetooth_a2dp_supports_optional_codecs_enabled 1
settings put global bluetooth_a2dp_src_codec_priority 1000000

boost_process() {
    renice -n -20 -p "$1" >/dev/null 2>&1
    chrt -f -p 99 "$1" >/dev/null 2>&1
    ionice -c 1 -n 0 -p "$1" >/dev/null 2>&1
}

# Dynamically discover audio, media, and Bluetooth processes
for proc in /proc/[0-9]*; do
    pid=${proc#/proc/}
    [ "$pid" = "$$" ] && continue
    [ -r "$proc/cmdline" ] || continue

    cmd=$(tr '\0' ' ' < "$proc/cmdline" 2>/dev/null)

    case "$cmd" in
        *audioserver*|*hardware.audio*|*hardware.bluetooth.audio*|*audio.primary*|*vendor.qti.hardware.pal*|*mediaserver*|*media.codec*|*media.extractor*|*com.android.bluetooth*)
            boost_process "$pid"
            ;;
    esac
done

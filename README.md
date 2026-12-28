<img width="1280" height="720" alt="Banner" src="https://github.com/user-attachments/assets/0cb458e1-74ff-4327-b5f7-20fafc10def2" />

# Xionx

Android audio enhancement module (version `5.0`) by **Kana Wesley Yamada** for **Magisk**, **KernelSU**, and **APatch**.

Xionx applies Android AudioFlinger, AAudio, Spatial Audio, USB DAC, Qualcomm Audio HAL, and Bluetooth audio system properties alongside a native C service (`MainExec`) that boosts priority for active audio processes after boot.

---

## Builds

Running `Build.sh` produces three packages in `Build/`:

| Package | Module Name | Included Tweaks |
| --- | --- | --- |
| `Xionx-5.0.zip` | `Xionx` | Base `Modules/system.prop` + `MainExec` |
| `Xionx-5.0-Hi-Res.zip` | `Xionx [Hi-Res]` | Base + `Hi-Res.prop` (24-bit DSP width enforce, 24/32-bit PCM capture, LDAC quality mode `3`) + `Hi-Res_Files/` XML/conf patching |
| `Xionx-5.0-Max-Hi-Res.zip` | `Xionx [Max-Hi-Res]` | Base + `Max-Hi-Res.prop` (32-bit DSP width enforce, 24/32-bit PCM capture, LDAC quality mode `3`) + `Hi-Res_Files/` XML/conf patching |

---

## Features

### System Properties (`Modules/system.prop`)
- **AudioFlinger & Offload:** Fast-track multiplier (`2`), deep buffer media, gapless offload, multiple concurrent offload tracks, 16/24/32-bit PCM offload, 256 KB offload buffer, 10240 KB client heap, and `ro.audio.flinger_standbytime_ms=3000`.
- **AAudio Low Latency:** `aaudio.mmap_policy=2`, `aaudio.mmap_exclusive_policy=2`, and `aaudio.hw_burst_min_usec=2000`.
- **Hi-Fi & USB DAC:** `ro.audio.hifi=true`, `persist.audio.hifi=true`, and `ro.audio.usb.period_us=5333`.
- **Spatial Audio (Android 12/13+):** Spatializer, headtracking, and headphone spatialization enabled.
- **Audio Routing:** `audio.sys.routing.latency=0`, `audio.sys.offload.pstimeout.secs=3`, `audio.sys.noisy.broadcast.delay=200`, and `ro.audio.monitorRotation=true`.
- **Qualcomm HAL & Fluence:** 24-bit FLAC, ALAC, and APE software decoders, multi-AAC offload, headset gain depcal, speaker protection, HDR recording, A2DP offload, Fluence voice mode, RAS, and delta refresh.
- **Bluetooth Codecs:** SBC HD higher bitrate, Opus, aptX HD, AAC VBR, A2DP offload capability mask (`mask-aac-aptx-aptxhd-ldac`), and LDAC default quality mode (`0` in base, `3` in Hi-Res builds).
- **Safe Volume Bypass:** `audio.safemedia.bypass=true`.

### Native Runtime Service (`Sources/MainExec.c`)
Executed by `Modules/service.sh` once `sys.boot_completed` is set. Compiled for `arm64-v8a` (`aarch64-linux-android28`) with the Android NDK.

- Sets global Android settings:
  - `audio_safe_volume_state=0`
  - `bluetooth_a2dp_supports_optional_codecs_enabled=1`
  - `bluetooth_a2dp_src_codec_priority=1000000`
- Scans `/proc/*/cmdline` dynamically (no hardcoded PIDs or full service names) and applies `renice -n -20`, `chrt -f -p 99`, and `ionice -c 1 -n 0` to processes matching:
  - `audioserver`, `hardware.audio`, `hardware.bluetooth.audio`, `audio.primary`, `audio@`, `vendor.qti.hardware.pal`, `mediaserver`, `media.codec`, `media.extractor`, `com.android.bluetooth`.

### Hi-Res Config Patching (`Hi-Res_Files/`)
Included only in `Hi-Res` and `Max-Hi-Res` packages and executed during `post-fs-data.sh`:

- Copies audio config files matching `*policy*.conf`, `*policy*.xml`, `*audio*platform*info*.xml`, and `*mixer*paths*.xml` from `/system`, `/odm`, `/my_product`, and `/vendor` (excluding `*policy*volume*.xml`).
- Patches `audio_policy` configs to add 24-bit packed, 8/24-bit, 32-bit, and float PCM profiles (44.1 kHz to 384 kHz) on primary and deep-buffer outputs.
- Patches `audio_platform_info` bit width configs for headphones and speaker, and ensures `hph-highquality-mode` exists in `mixer_paths`.
- Applies SELinux contexts (`vendor_file`, `vendor_configs_file`) and supports bind mounting or NoMount for `/odm` and `/my_product`.

---

## Installation

1. Download or build one of the module zips (`Xionx-5.0.zip`, `Xionx-5.0-Hi-Res.zip`, or `Xionx-5.0-Max-Hi-Res.zip`).
2. Flash it via **Magisk**, **KernelSU**, or **APatch**.
3. Reboot your device.

---

## Building from Source

### Requirements
- Linux environment with `bash`, `zip`, and Android NDK installed at `/opt/android-ndk` (API 28 toolchain).
- Optional: `adb` for direct device flashing (`Modular/FlashToDevice.sh`) and `curl` for Telegram uploads (`Modular/SendToTelegram.sh`).

### Build Command
```bash
bash Build.sh
```

`Build.sh` reads configuration from an optional `megumi.sh` file (overrides `MODULEVERSION`, `FLASHTODEVICE`, `SENDTOTELEGRAM`, and Telegram credentials). The built archives are placed in `Build/`.

---

## References

Property origins, AOSP links, and compatibility notes are indexed in [SOURCES.md](SOURCES.md).

## Support Me

- [SociaBuzz](https://sociabuzz.com/kanagawa_yamada/tribe)
- [QRIS](https://github.com/user-attachments/assets/52d65172-16c5-4408-a8be-b2afd955676f)
- [PayPal](https://www.paypal.me/KanagawaYamada)

## License

Licensed under the [GNU General Public License v3.0](LICENSE).

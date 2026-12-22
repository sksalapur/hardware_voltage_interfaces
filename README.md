# `hardware/voltage/interfaces` — VoltageOS 17 Fork (`camellia`)

Forked from [VoltageOS/hardware_voltage_interfaces](https://github.com/VoltageOS/hardware_voltage_interfaces) (`17`) for Xiaomi `camellia` (MT6833).

## Changes on `voltage-17`

- `46220c2` — `camellia: apply livedisplay_sysfs_se_value`: Applies [cristidclxvi/android_device_xiaomi_camellia](https://github.com/cristidclxvi/android_device_xiaomi_camellia) `patches/livedisplay_sysfs_se_value.patch`, allowing the sysfs `SunlightEnhancement` HAL to write configurable HBM values (`2` / `3`) to `/sys/devices/platform/14000000.dispsys_config/mtk_fb_hbm` (since `1` is normal brightness current on `camellia`).
- `1b20631` — `power-libperfmgr: add open-source AdpfMtkBridge for MTK ioctl_powerhal_adpf`: Adds `aidl/AdpfMtkBridge.h` (64-slot `mSessionId` ↔ `sid` mapping, `ADPF_MAX_THREAD=32` caps, `SessionHint` bounds check, silent `ENOENT` no-op when absent) and guards all 8 lifecycle hooks in `aidl/PowerHintSession.cpp` to real `HintManager` / `PowerSessionManager<>` builds on `aarch64`. Verified live on `6.6.30-Flux` (`AdpfMtkBridge: connected to /proc/perfmgr_powerhal/ioctl_powerhal_adpf`, `0` `sched_setattr` errors with `ADPF_DEFAULT` `AdpfConfig` + `mlstrustedsubject`/`setsched`).

## Credits

- **[LineageOS](https://github.com/LineageOS)** & **[VoltageOS](https://github.com/VoltageOS)** — LiveDisplay sysfs HAL & PowerHAL interfaces.
- **[MediaTek](https://www.mediatek.com)** — GPLv2 `ioctl_powerhal` kernel interface header (`ioctl_powerhal.h`).
- **[cristidclxvi](https://github.com/cristidclxvi)** — `livedisplay_sysfs_se_value.patch` and hardware HBM measurements.

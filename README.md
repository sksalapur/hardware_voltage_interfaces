# `hardware/voltage/interfaces` — VoltageOS 17 Fork (`camellia`)

Forked from [VoltageOS/hardware_voltage_interfaces](https://github.com/VoltageOS/hardware_voltage_interfaces) (`17`) for Xiaomi `camellia` (MT6833).

## Changes on `voltage-17`

- `46220c2` — `camellia: apply livedisplay_sysfs_se_value`: Applies [cristidclxvi/android_device_xiaomi_camellia](https://github.com/cristidclxvi/android_device_xiaomi_camellia) `patches/livedisplay_sysfs_se_value.patch`, allowing the sysfs `SunlightEnhancement` HAL to write configurable HBM values (`2` / `3`) to `/sys/devices/platform/14000000.dispsys_config/mtk_fb_hbm` (since `1` is normal brightness current on `camellia`).

## Credits

- **[LineageOS](https://github.com/LineageOS)** & **[VoltageOS](https://github.com/VoltageOS)** — LiveDisplay sysfs HAL & PowerHAL interfaces.
- **[cristidclxvi](https://github.com/cristidclxvi)** — `livedisplay_sysfs_se_value.patch` and hardware HBM measurements.
- **[sksalapur](https://github.com/sksalapur)** — VoltageOS 17 (`voltage-17`) integration.

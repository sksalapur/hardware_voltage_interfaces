/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "SunlightEnhancementService"

#include <livedisplay/sysfs/SunlightEnhancement.h>

#include <android-base/file.h>
#include <android-base/logging.h>
#include <android-base/parseint.h>
#include <android-base/strings.h>

using ::android::base::ParseInt;
using ::android::base::ReadFileToString;
using ::android::base::Trim;
using ::android::base::WriteStringToFile;

namespace aidl {
namespace vendor {
namespace lineage {
namespace livedisplay {
namespace sysfs {

SunlightEnhancement::SunlightEnhancement()
    : SunlightEnhancement([]() {
          constexpr const char* kHBMPaths[] = {
#ifdef SE_PATH
                  SE_PATH,
#else
                  "/sys/class/graphics/fb0/hbm",
                  "/sys/devices/platform/soc/soc:qcom,dsi-display-primary/hbm",
#endif
          };
          constexpr const char* kSREPaths[] = {
#ifdef SRE_PATH
                  SRE_PATH,
#else
                  "/sys/class/graphics/fb0/sre",
#endif
          };

          for (const auto& path : kHBMPaths) {
              if (!access(path, R_OK | W_OK)) {
                  return std::make_pair(path, SeMode::HBM);
              }
          }

          for (const auto& path : kSREPaths) {
              if (!access(path, R_OK | W_OK)) {
                  return std::make_pair(path, SeMode::SRE);
              }
          }

          LOG(FATAL) << "None of SunlightEnhancement paths could be opened";

          return std::make_pair("", SeMode::NONE);
      }()) {}

ndk::ScopedAStatus SunlightEnhancement::getEnabled(bool* _aidl_return) {
    std::string tmp;
    if (!ReadFileToString(this->file_, &tmp, true)) {
        *_aidl_return = false;
        return ndk::ScopedAStatus::fromExceptionCode(EX_SERVICE_SPECIFIC);
    }

    // Not every panel reports a bare integer. camellia's MT6833 dispsys node
    // answers "hbm_mode:1", and std::stoi() throws std::invalid_argument on
    // that. An uncaught exception in a HAL aborts the process, so a dumpsys of
    // this service - and therefore every bugreport - took the LiveDisplay HAL
    // down with it. Accept a "key:value" form by reading the digits after the
    // last ':', and never let a parse failure escape as an exception.
    std::string value = Trim(tmp);
    const auto separator = value.find_last_of(':');
    if (separator != std::string::npos) {
        value = Trim(value.substr(separator + 1));
    }

    int level = 0;
    if (!ParseInt(value, &level)) {
        LOG(ERROR) << "Unparseable SunlightEnhancement value: " << Trim(tmp);
        *_aidl_return = false;
        return ndk::ScopedAStatus::fromExceptionCode(EX_SERVICE_SPECIFIC);
    }

    // "> 0" is wrong on panels whose off state is not 0. camellia's
    // mtkfb_set_hbm() clamps anything below HBM_MODE_DEFAULT up to 1, so the
    // node never reads back 0 and level 1 is the *normal* backlight current,
    // i.e. off. Compare against the level this device actually writes to
    // enable, so getEnabled() agrees with setEnabled() instead of always
    // reporting true.
#ifdef SE_ENABLED_VALUE
    *_aidl_return = level >= SE_ENABLED_VALUE;
#else
    *_aidl_return = level > 0;
#endif
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus SunlightEnhancement::setEnabled(bool enabled) {
    // Some panels expose graded HBM levels where the enum value 1 is the NORMAL
    // backlight current (a no-op) and the real boosts are higher. SE_ENABLED_VALUE
    // lets a device pick the level to write. MT6833/camellia: 1 = 21.8mA (default),
    // 2 = 25mA, 3 = 27.4mA -- writing 1 looks like HBM does nothing.
#ifdef SE_ENABLED_VALUE
    const int32_t on_value = SE_ENABLED_VALUE;
#else
    const int32_t on_value = static_cast<int32_t>(enabled_mode_);
#endif
    if (!WriteStringToFile(enabled ? std::to_string(on_value) : "0",
                           file_, true)) {
        LOG(ERROR) << "Failed to set SunlightEnhancement state";
        return ndk::ScopedAStatus::fromExceptionCode(EX_SERVICE_SPECIFIC);
    }

    return ndk::ScopedAStatus::ok();
}

}  // namespace sysfs
}  // namespace livedisplay
}  // namespace lineage
}  // namespace vendor
}  // namespace aidl

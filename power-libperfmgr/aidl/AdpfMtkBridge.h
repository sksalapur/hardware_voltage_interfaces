/*
 * Copyright (C) 2026 VoltageOS / Camellia FLUX Project
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Open-source ADPF bridge from Android power-libperfmgr to MediaTek's
 * GPLv2 kernel interface (/proc/perfmgr_powerhal/ioctl_powerhal_adpf).
 * Matches kernel_device_modules-6.6/drivers/misc/mediatek/performance/
 * perf_ioctl/ioctl_powerhal.h on arm64 (LP64).
 */

#pragma once

#if defined(__aarch64__)

#include <aidl/android/hardware/power/SessionHint.h>
#include <aidl/android/hardware/power/WorkDuration.h>
#include <errno.h>
#include <fcntl.h>
#include <log/log.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <optional>
#include <vector>

namespace aidl::google::hardware::power::impl::pixel {

using aidl::android::hardware::power::SessionHint;
using aidl::android::hardware::power::WorkDuration;

class AdpfMtkBridge {
  public:
    static AdpfMtkBridge &getInstance() {
        static AdpfMtkBridge instance;
        return instance;
    }

    void createSession(int64_t sessionId, int32_t tgid, int32_t uid,
                       const std::vector<int32_t> &threadIds, int64_t durationNanos) {
        if (threadIds.empty()) {
            return;
        }
        std::lock_guard<std::mutex> lock(mMutex);
        if (!ensureOpenLocked()) {
            return;
        }
        auto slotOpt = allocSlotLocked(sessionId);
        if (!slotOpt.has_value()) {
            return;
        }
        std::array<int32_t, kMaxThreads> tids{};
        const size_t count = std::min(threadIds.size(), kMaxThreads);
        for (size_t i = 0; i < count; i++) {
            tids[i] = threadIds[i];
        }

        Package pkg{};
        pkg.cmd = ADPF_CREATE_HINT_SESSION;
        pkg.sid = *slotOpt;
        pkg.tgid = static_cast<uint32_t>(tgid);
        pkg.uid = static_cast<uint32_t>(uid);
        pkg.threadIds = tids.data();
        pkg.threadIds_size = static_cast<int32_t>(count);
        pkg.durationNanos = durationNanos;

        if (ioctl(mFd, kIoctlSetAdpfData, &pkg) != 0) {
            mSlots[*slotOpt] = 0;
        }
    }

    void updateTargetWorkDuration(int64_t sessionId, int64_t targetDurationNanos) {
        std::lock_guard<std::mutex> lock(mMutex);
        if (mFd < 0) {
            return;
        }
        auto slotOpt = findSlotLocked(sessionId);
        if (!slotOpt.has_value()) {
            return;
        }
        Package pkg{};
        pkg.cmd = ADPF_UPDATE_TARGET_WORK_DURATION;
        pkg.sid = *slotOpt;
        pkg.targetDurationNanos = targetDurationNanos;
        (void)ioctl(mFd, kIoctlSetAdpfData, &pkg);
    }

    void reportActualWorkDuration(int64_t sessionId,
                                  const std::vector<WorkDuration> &actualDurations) {
        if (actualDurations.empty()) {
            return;
        }
        std::lock_guard<std::mutex> lock(mMutex);
        if (mFd < 0) {
            return;
        }
        auto slotOpt = findSlotLocked(sessionId);
        if (!slotOpt.has_value()) {
            return;
        }
        const size_t total = actualDurations.size();
        const size_t count = std::min(total, kMaxWorkDurations);
        const size_t start = total - count;
        std::array<KernelWorkDuration, kMaxWorkDurations> buf{};
        for (size_t i = 0; i < count; i++) {
            buf[i].timeStampNanos = actualDurations[start + i].timeStampNanos;
            buf[i].durationNanos = actualDurations[start + i].durationNanos;
        }

        Package pkg{};
        pkg.cmd = ADPF_REPORT_ACTUAL_WORK_DURATION;
        pkg.sid = *slotOpt;
        pkg.workDuration = buf.data();
        pkg.work_duration_size = static_cast<int32_t>(count);
        (void)ioctl(mFd, kIoctlSetAdpfData, &pkg);
    }

    void pause(int64_t sessionId) { sendSimpleCmd(sessionId, ADPF_PAUSE); }

    void resume(int64_t sessionId) { sendSimpleCmd(sessionId, ADPF_RESUME); }

    void close(int64_t sessionId) {
        std::lock_guard<std::mutex> lock(mMutex);
        auto slotOpt = findSlotLocked(sessionId);
        if (!slotOpt.has_value()) {
            return;
        }
        if (mFd >= 0) {
            Package pkg{};
            pkg.cmd = ADPF_CLOSE;
            pkg.sid = *slotOpt;
            (void)ioctl(mFd, kIoctlSetAdpfData, &pkg);
        }
        mSlots[*slotOpt] = 0;
    }

    void sendHint(int64_t sessionId, SessionHint hint) {
        if (static_cast<int32_t>(hint) < 0 ||
            static_cast<int32_t>(hint) > static_cast<int32_t>(SessionHint::POWER_EFFICIENCY)) {
            return;
        }
        std::lock_guard<std::mutex> lock(mMutex);
        if (mFd < 0) {
            return;
        }
        auto slotOpt = findSlotLocked(sessionId);
        if (!slotOpt.has_value()) {
            return;
        }
        Package pkg{};
        pkg.cmd = ADPF_SENT_HINT;
        pkg.sid = *slotOpt;
        pkg.hint = static_cast<int32_t>(hint);
        (void)ioctl(mFd, kIoctlSetAdpfData, &pkg);
    }

    void setThreads(int64_t sessionId, const std::vector<int32_t> &threadIds) {
        if (threadIds.empty()) {
            return;
        }
        std::lock_guard<std::mutex> lock(mMutex);
        if (mFd < 0) {
            return;
        }
        auto slotOpt = findSlotLocked(sessionId);
        if (!slotOpt.has_value()) {
            return;
        }
        std::array<int32_t, kMaxThreads> tids{};
        const size_t count = std::min(threadIds.size(), kMaxThreads);
        for (size_t i = 0; i < count; i++) {
            tids[i] = threadIds[i];
        }

        Package pkg{};
        pkg.cmd = ADPF_SET_THREADS;
        pkg.sid = *slotOpt;
        pkg.threadIds = tids.data();
        pkg.threadIds_size = static_cast<int32_t>(count);
        (void)ioctl(mFd, kIoctlSetAdpfData, &pkg);
    }

  private:
    enum Cmd : uint32_t {
        ADPF_CREATE_HINT_SESSION = 1,
        ADPF_GET_HINT_SESSION_PREFERED_RATE,
        ADPF_UPDATE_TARGET_WORK_DURATION,
        ADPF_REPORT_ACTUAL_WORK_DURATION,
        ADPF_PAUSE,
        ADPF_RESUME,
        ADPF_CLOSE,
        ADPF_SENT_HINT,
        ADPF_SET_THREADS,
    };

    struct KernelWorkDuration {
        long timeStampNanos;
        long durationNanos;
    };

    struct Package {
        uint32_t cmd;
        uint32_t sid;
        uint32_t tgid;
        uint32_t uid;
        int32_t *threadIds;
        int32_t threadIds_size;
        KernelWorkDuration *workDuration;
        int32_t work_duration_size;
        union {
            int32_t hint;
            int64_t preferredRate;
            int64_t durationNanos;
            int64_t targetDurationNanos;
        };
    };

    static_assert(sizeof(KernelWorkDuration) == 16, "ADPF work duration ABI mismatch");
    static_assert(sizeof(Package) == 56, "ADPF package ABI mismatch");

    static constexpr const char *kNodePath = "/proc/perfmgr_powerhal/ioctl_powerhal_adpf";
    static constexpr size_t kMaxSessions = 64;
    static constexpr size_t kMaxThreads = 32;
    static constexpr size_t kMaxWorkDurations = 32;
    static constexpr unsigned long kIoctlSetAdpfData = _IOW('g', 1, Package);

    AdpfMtkBridge() = default;
    ~AdpfMtkBridge() {
        if (mFd >= 0) {
            ::close(mFd);
            mFd = -1;
        }
    }

    bool ensureOpenLocked() {
        if (mFd >= 0) {
            return true;
        }
        int fd = TEMP_FAILURE_RETRY(::open(kNodePath, O_RDONLY | O_CLOEXEC));
        if (fd < 0) {
            if (!mLoggedOpenError && errno != ENOENT) {
                ALOGW("AdpfMtkBridge: failed to open %s: %s", kNodePath, std::strerror(errno));
                mLoggedOpenError = true;
            }
            return false;
        }
        mFd = fd;
        ALOGI("AdpfMtkBridge: connected to %s", kNodePath);
        return true;
    }

    std::optional<uint32_t> allocSlotLocked(int64_t sessionId) {
        if (sessionId == 0) {
            return std::nullopt;
        }
        if (auto existing = findSlotLocked(sessionId); existing.has_value()) {
            return existing;
        }
        for (uint32_t i = 0; i < kMaxSessions; i++) {
            if (mSlots[i] == 0) {
                mSlots[i] = sessionId;
                return i;
            }
        }
        return std::nullopt;
    }

    std::optional<uint32_t> findSlotLocked(int64_t sessionId) const {
        if (sessionId == 0) {
            return std::nullopt;
        }
        for (uint32_t i = 0; i < kMaxSessions; i++) {
            if (mSlots[i] == sessionId) {
                return i;
            }
        }
        return std::nullopt;
    }

    void sendSimpleCmd(int64_t sessionId, Cmd cmd) {
        std::lock_guard<std::mutex> lock(mMutex);
        if (mFd < 0) {
            return;
        }
        auto slotOpt = findSlotLocked(sessionId);
        if (!slotOpt.has_value()) {
            return;
        }
        Package pkg{};
        pkg.cmd = cmd;
        pkg.sid = *slotOpt;
        (void)ioctl(mFd, kIoctlSetAdpfData, &pkg);
    }

    std::mutex mMutex;
    int mFd = -1;
    bool mLoggedOpenError = false;
    std::array<int64_t, kMaxSessions> mSlots{};
};

}  // namespace aidl::google::hardware::power::impl::pixel

#endif  // defined(__aarch64__)

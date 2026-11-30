// SPDX-License-Identifier: Apache-2.0

#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include <android-base/file.h>
#include <android-base/logging.h>
#include <android-base/unique_fd.h>

namespace {
constexpr char kFactoryPath[] = "/mnt/vendor/persist/factory/audio/audio.cal";
constexpr char kDataDirectory[] = "/data/vendor/audio";
constexpr char kCalibrationFile[] = "audio.cal";
constexpr char kPendingFile[] = ".ctwo_audio.cal.new";

// Stock and source PAL serialize right then left, each as a little-endian
// int32 Q24 resistance followed by an int16 Q6 temperature, without padding.
bool IsStereoCalibration(const uint8_t (&record)[12]) {
    for (size_t offset = 0; offset < sizeof(record); offset += 6) {
        int32_t resistance;
        int16_t temperature;
        memcpy(&resistance, record + offset, sizeof(resistance));
        memcpy(&temperature, record + offset + sizeof(resistance), sizeof(temperature));
        if (resistance <= 0 || temperature < -30 * 64 || temperature > 80 * 64) {
            return false;
        }
    }
    return true;
}
}  // namespace

int main() {
    using android::base::unique_fd;

    unique_fd directory(open(kDataDirectory, O_RDONLY | O_DIRECTORY | O_CLOEXEC | O_NOFOLLOW));
    if (directory < 0) {
        PLOG(ERROR) << "Cannot open PAL calibration directory";
        return 1;
    }

    struct stat info {};
    if (fstatat(directory, kCalibrationFile, &info, AT_SYMLINK_NOFOLLOW) == 0) {
        return 0;
    }
    if (errno != ENOENT) {
        PLOG(ERROR) << "Cannot check existing PAL calibration";
        return 1;
    }

    unique_fd factory(open(kFactoryPath, O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK));
    uint8_t record[12];
    if (factory < 0 || fstat(factory, &info) < 0) {
        PLOG(ERROR) << "Cannot open factory speaker calibration";
        return 1;
    }
    if (!S_ISREG(info.st_mode) || info.st_size != static_cast<off_t>(sizeof(record)) ||
        !android::base::ReadFully(factory, record, sizeof(record)) ||
        !IsStereoCalibration(record)) {
        LOG(ERROR) << "Factory speaker calibration is not a valid CTWO stereo record";
        return 1;
    }

    // A previous interrupted boot may have left this staging file.
    if (unlinkat(directory, kPendingFile, 0) < 0 && errno != ENOENT) {
        PLOG(ERROR) << "Cannot clear pending speaker calibration";
        return 1;
    }
    unique_fd pending(openat(directory, kPendingFile, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0660));
    if (pending < 0) {
        PLOG(ERROR) << "Cannot stage speaker calibration";
        return 1;
    }
    if (fchmod(pending, 0660) < 0 || !android::base::WriteFully(pending, record, sizeof(record)) ||
        fsync(pending) < 0) {
        PLOG(ERROR) << "Cannot write pending speaker calibration";
        unlinkat(directory, kPendingFile, 0);
        return 1;
    }
    if (renameat2(directory, kPendingFile, directory, kCalibrationFile, RENAME_NOREPLACE) < 0) {
        const bool alreadyExists = errno == EEXIST;
        if (!alreadyExists) {
            PLOG(ERROR) << "Cannot publish speaker calibration";
        }
        unlinkat(directory, kPendingFile, 0);
        return alreadyExists ? 0 : 1;
    }
    if (fsync(directory) < 0) {
        PLOG(ERROR) << "Cannot sync speaker calibration directory";
        return 1;
    }
    return 0;
}

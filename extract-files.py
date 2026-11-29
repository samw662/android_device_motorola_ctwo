#!/usr/bin/env -S PYTHONPATH=../../../tools/extract-utils python3
#
# SPDX-FileCopyrightText: The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#

from extract_utils.extract_star import extract_star_firmware
from extract_utils.main import ExtractUtils, ExtractUtilsModule

module = ExtractUtilsModule(
    'ctwo',
    'motorola',
    extract_fns={r'(bootloader|radio)\.img': extract_star_firmware},
    add_firmware_proprietary_file=True,
)

if __name__ == '__main__':
    ExtractUtils.device_with_common(module, 'sm8635-common', module.vendor).run()

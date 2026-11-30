#!/usr/bin/env -S PYTHONPATH=../../../tools/extract-utils python3
#
# SPDX-FileCopyrightText: The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#

from extract_utils.extract_star import extract_star_firmware
from extract_utils.fixups_blob import blob_fixup
from extract_utils.main import ExtractUtils, ExtractUtilsModule

namespace_imports = [
    'device/motorola/sm8635-common',
    'hardware/motorola',
    'vendor/motorola/sm8635-common',
]

module = ExtractUtilsModule(
    'ctwo',
    'motorola',
    namespace_imports=namespace_imports,
    blob_fixups={
        (
            'vendor/etc/media_codecs_cliffs_v0.xml',
            'vendor/etc/media_codecs_cliffs_v1.xml',
        ): blob_fixup().regex_replace(
            r'(?m)^\s*<Include href="media_codecs_(?:google_audio|google_c2|google_telephony|vendor_audio)\.xml"\s*/>\s*$', ''
        ),
    },
    extract_fns={r'(bootloader|radio)\.img': extract_star_firmware},
    add_firmware_proprietary_file=True,
    add_generated_carriersettings=True,
)

if __name__ == '__main__':
    ExtractUtils.device_with_common(module, 'sm8635-common', module.vendor).run()

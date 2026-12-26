#!/usr/bin/env -S PYTHONPATH=../../../tools/extract-utils python3
#
# SPDX-FileCopyrightText: The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#

from functools import partial
from pathlib import Path
import sys

from extract_utils.extract_star import extract_star_firmware
from extract_utils.fixups_blob import blob_fixup
from extract_utils.main import ExtractUtils, ExtractUtilsModule
from extract_utils.tools import carriersettings_extractor_path
from extract_utils.utils import run_cmd

namespace_imports = [
    'device/motorola/sm8635-common',
    'hardware/motorola',
    'vendor/motorola/sm8635-common',
]


def generate_carrier_settings(input_dir, output_dir, _ctx):
    output_dir.mkdir(parents=True, exist_ok=True)
    run_cmd([
        sys.executable,
        str(Path(__file__).with_name('extract-ims-carriersettings.py')),
        carriersettings_extractor_path,
        '-i', str(input_dir),
        '-v', str(output_dir),
    ])

module = ExtractUtilsModule(
    'ctwo',
    'motorola',
    namespace_imports=namespace_imports,
    blob_fixups={
        (
            'vendor/bin/hw/android.hardware.security.keymint-service.strongbox-thales',
            'vendor/lib64/libjc_keymint-thales.so',
        ): blob_fixup().replace_needed(
            'lib_android_keymaster_keymint_utils.so',
            'lib_android_keymaster_keymint_utils_V3.so',
        ),
        'vendor/etc/init/android.hardware.security.keymint-service.strongbox-thales.rc':
            blob_fixup()
            .regex_replace(
                r'(?m)^on init && property:ro\.vendor\.hw\.felica=false\n'
                r'    start vendor\.keymint-strongbox\n\n',
                '',
            )
            .regex_replace(
                r'(?m)^(on property:vendor\.ese\.client\.restart=1'
                r'|on property:vendor\.tcmd\.ese\.strongbox\.disable=0'
                r' && property:ro\.bootmode=mot-factory)$',
                r'\1 && property:ro.vendor.ctwo.thales.active=true',
            )
            .regex_replace(
                r'(?m)^(    (?:start|stop) )weaver_hal_service$',
                r'\1vendor.weaver_hal_service',
            ),
        'vendor/etc/init/android.hardware.weaver-service.thales.rc': blob_fixup()
            .regex_replace(
                r'(?m)^on init && property:ro\.vendor\.hw\.felica=false\n'
                r'    start weaver_hal_service\n?',
                '',
            )
            .regex_replace(
                r'(?m)^(service )weaver_hal_service ',
                r'\1vendor.weaver_hal_service ',
            ),
        (
            'vendor/etc/media_codecs_cliffs_v0.xml',
            'vendor/etc/media_codecs_cliffs_v1.xml',
        ): blob_fixup().regex_replace(
            r'(?m)^\s*<Include href="media_codecs_(?:google_audio|google_c2|google_telephony|vendor_audio)\.xml"\s*/>\s*$', ''
        ),
    },
    extract_fns={r'(bootloader|radio)\.img': extract_star_firmware},
    add_firmware_proprietary_file=True,
)

carrier_settings = module.add_generated_carriersettings_file()
module.add_rro_package('CarrierConfigOverlay', 'com.android.carrierconfig', carrier_settings.partition)
module.add_postprocess_fn(partial(
    generate_carrier_settings,
    Path(module.proprietary_file_vendor_path(carrier_settings), 'product', 'etc', 'CarrierSettings'),
    Path(module.vendor_rro_path, 'CarrierConfigOverlay', 'res', 'xml'),
))

if __name__ == '__main__':
    ExtractUtils.device_with_common(module, 'sm8635-common', module.vendor).run()

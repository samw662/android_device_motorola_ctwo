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
    'hardware/qcom-caf/sm8650',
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
        # Stock OEM GID 2907 is named vendor_thermal by config.fs.
        'vendor/etc/init/init_thermal-engine-v2.rc': blob_fixup().regex_replace(
            'oem_2907', 'vendor_thermal',
        ),
        # Log errors only; the stock level writes every NFC frame to the log.
        ('vendor/etc/libnfc-hal-st-uicc.conf', 'vendor/etc/libnfc-hal-st.conf'): blob_fixup().regex_replace(
            r'(?m)^STNFC_HAL_LOGLEVEL=0x13$', 'STNFC_HAL_LOGLEVEL=0x11',
        ),
        # Private stock linker names keep source and stock install targets distinct.
        'vendor/bin/hw/android.hardware.biometrics.fingerprint-service.goodix': blob_fixup().replace_needed(
            'android.hardware.biometrics.common.util.so', 'android.hardware.biometrics.common.util_ctwo.so',
        ),
        'vendor/bin/hw/android.hardware.bluetooth@1.1-service-qti': blob_fixup().replace_needed(
            'vendor.qti.hardware.btconfigstore@1.0.so', 'vendor.qti.hardware.btconfigstore@1.0_ctwo.so',
        ).replace_needed(
            'vendor.qti.hardware.btconfigstore@2.0.so', 'vendor.qti.hardware.btconfigstore@2.0_ctwo.so',
        ),
        'vendor/bin/hw/android.hardware.security.keymint-service.strongbox-thales_ctwo': blob_fixup().replace_needed(
            'lib_android_keymaster_keymint_utils.so', 'lib_android_keymaster_keymint_utils_V3.so',
        ).replace_needed(
            'libjc_keymint-thales.so', 'libjc_keymint-thales_ctwo.so',
        ).replace_needed(
            'libjc_keymint_transport-thales.so', 'libjc_keymint_transport-thales_ctwo.so',
        ),
        'vendor/lib64/ese_weaver_thales.so': blob_fixup().replace_needed(
            'libjc_weaver_transport.so', 'libjc_weaver_transport_ctwo.so',
        ),
        'vendor/lib64/libjc_keymint-thales_ctwo.so': blob_fixup().replace_needed(
            'lib_android_keymaster_keymint_utils.so', 'lib_android_keymaster_keymint_utils_V3.so',
        ).replace_needed(
            'libjc_keymint_transport-thales.so', 'libjc_keymint_transport-thales_ctwo.so',
        ),
        'vendor/lib64/vendor.qti.hardware.vibrator.impl.so': blob_fixup().replace_needed(
            'libqtivibratoreffect.so', 'libqtivibratoreffect_ctwo.so',
        ).replace_needed(
            'libqtivibratoreffectoffload.so', 'libqtivibratoreffectoffload_ctwo.so',
        ),
        # Match the camera dependency closure to the Allocator V2 client used by libui.
        (
            'vendor/lib64/camera/com.mot.eeprom.mot_gt24p128g_ov50h_eeprom.so',
            'vendor/lib64/camera/com.mot.eeprom.mot_gt24p128g_s5kjn1_eeprom.so',
            'vendor/lib64/camera/com.mot.eeprom.mot_gt24p128g_s5kjns_eeprom.so',
            'vendor/lib64/camera/com.mot.eeprom.mot_sem1217s_ov64b_eeprom.so',
            'vendor/lib64/camera/com.qti.ois.mot_sem1217s.so',
            'vendor/lib64/camera/com.qti.sensor.mot_ov50h.so',
            'vendor/lib64/camera/com.qti.sensor.mot_ov64b.so',
            'vendor/lib64/camera/com.qti.sensor.mot_s5kjn1.so',
            'vendor/lib64/camera/com.qti.sensor.mot_s5kjns.so',
        ): blob_fixup().replace_needed(
            'android.hardware.graphics.allocator-V1-ndk.so',
            'android.hardware.graphics.allocator-V2-ndk.so',
        ),
        'vendor/lib64/soundfx/libspeakerbundle.so': blob_fixup().replace_needed(
            'libsensorndkbridge.so', 'libsensorndkbridge_stock.so',
        ),
        'vendor/etc/init/nfc-service-st.rc': blob_fixup()
            .regex_replace(
                r'(?m)^(on property:init\.svc\.vendor\.stflashtool=stopped)'
                r'(?= && property:ro\.vendor\.hw\.nfc=)',
                r'\1 && property:vendor.nfc.fw_status=success',
            )
            .regex_replace(
                r'(?m)^on property:vendor\.ese\.nfc\.disable=0$',
                'on property:vendor.ese.nfc.disable=0 && property:vendor.nfc.fw_status=success'
                ' && property:init.svc.vendor.stflashtool=stopped',
            ),
        'vendor/etc/init/android.hardware.security.keymint-service.strongbox-thales_ctwo.rc':
            blob_fixup()
            .regex_replace(
                r'(?m)^(service vendor\.keymint-strongbox /vendor/bin/hw/'
                r'android\.hardware\.security\.keymint-service\.strongbox-thales)$',
                r'\g<1>_ctwo',
            )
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
            .regex_replace(r'\bweaver_hal_service\b', 'vendor.weaver_hal_service'),
        'vendor/etc/init/android.hardware.weaver-service.thales_ctwo.rc': blob_fixup()
            .regex_replace(
                r'(?m)^on init && property:ro\.vendor\.hw\.felica=false\n'
                r'    start weaver_hal_service\n?',
                '',
            )
            .regex_replace(r'\bweaver_hal_service\b', 'vendor.weaver_hal_service'),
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

def write_euicc_overlay(ctx, _packages_ctx):
    # extract-utils does not generate product/overlay APK modules. Preserve the
    # existing prebuilt_overlay when regenerating the vendor tree.
    ctx.bp_out.write('''prebuilt_overlay {
    name: "EuiccPartnerAppSwitchableOverlayCtwo",
    src: "proprietary/product/overlay/EuiccPartnerAppSwitchableOverlayCtwo.apk",
    filename_from_src: true,
    product_specific: true,
}
''')
    ctx.product_mk_out.write('PRODUCT_PACKAGES += EuiccPartnerAppSwitchableOverlayCtwo\n\n')


main_files = next(
    files for files in module.proprietary_files
    if files.file_list_path == module.proprietary_file_path('proprietary-files.txt')
)
main_files.add_post_makefile_generation_fn(write_euicc_overlay)

carrier_settings = module.add_generated_carriersettings_file()
module.add_rro_package('CarrierConfigOverlay', 'com.android.carrierconfig', carrier_settings.partition)
module.add_postprocess_fn(partial(
    generate_carrier_settings,
    Path(module.proprietary_file_vendor_path(carrier_settings), 'product', 'etc', 'CarrierSettings'),
    Path(module.vendor_rro_path, 'CarrierConfigOverlay', 'res', 'xml'),
))

if __name__ == '__main__':
    ExtractUtils.device_with_common(module, 'sm8635-common', module.vendor).run()

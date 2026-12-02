#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0

from pathlib import Path
import sys
from xml.etree import ElementTree


E911_KEY = 'wfc_emergency_address_carrier_app_string'
WFC_AVAILABLE_KEY = 'carrier_wfc_ims_available_bool'
DISH_E911_COMPONENT = 'com.motorola.carriersettingsext/.dish.UpdateE911AddressActivity'


def isolate_dish_wfc(vendor_config):
    tree = ElementTree.parse(vendor_config)
    changed = False
    for profile in tree.findall("carrier_config[@mcc='310'][@mnc='240']"):
        if profile.findtext(f"string[@name='{E911_KEY}']") != DISH_E911_COMPONENT:
            continue

        # AOSP Settings cannot launch Motorola's private E911 activity.
        available = profile.find(f"boolean[@name='{WFC_AVAILABLE_KEY}']")
        if available is None:
            available = ElementTree.SubElement(profile, 'boolean', name=WFC_AVAILABLE_KEY)
        available.set('value', 'false')
        changed = True

    if changed:
        tree.write(vendor_config, encoding='utf-8', xml_declaration=True)


if __name__ == '__main__':
    extractor = Path(sys.argv.pop(1))
    sys.path.insert(0, str(extractor.parent))
    import carriersettings_extractor

    # Preserve each carrier's stock emergency-address activation entry point.
    carriersettings_extractor.unwanted_configs.remove(E911_KEY)
    vendor_dir = Path(carriersettings_extractor.parse_args().vendor)
    carriersettings_extractor.main()
    isolate_dish_wfc(vendor_dir / 'vendor.xml')

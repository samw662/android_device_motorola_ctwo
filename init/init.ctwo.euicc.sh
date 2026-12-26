#!/vendor/bin/sh
# SPDX-License-Identifier: Apache-2.0

set -eu

load_hardware_utags() {
    reload=/proc/hw/reload
    case "$(cat "$reload")" in
        2)
            # The UTAG driver loads the hardware partition into procfs on request.
            printf '1\n' > "$reload"
            ;;
        0) ;;
        *) return 1 ;;
    esac
    [ "$(cat "$reload")" = 0 ] || return 1
}

# Publish the hardware tags like the stock init.oem.hw.sh (vhw.xml, ro.vendor.hw. prefix).
# init.ctwo.rc needs ro.vendor.hw.dualsim to start qcrild and ro.vendor.hw.nfc for NFC.
# Also called in early-init (--select-thales) so init.ctwo.rc can derive
# ro.boot.product.hardware.sku before servicemanager reads the VINTF manifest (ODM per SKU).
publish_hw_props() {
    for name in dualsim nfc barometer uwb ecompass fps; do
        hw=/proc/hw/$name/ascii
        [ -f "$hw" ] || continue
        value=$(cat "$hw")
        case "$value" in
            ''|*[!A-Za-z0-9_-]*) continue ;;
        esac
        [ -n "$(getprop ro.vendor.hw.$name)" ] || setprop ro.vendor.hw.$name "$value"
    done
}

verify_thales_profile() {
    felica=$(getprop ro.vendor.hw.felica)
    case "$felica" in
        true|false) ;;
        *) return 1 ;;
    esac

    profiles=/vendor/etc/ctwo-thales
    cmp -s "$profiles/$felica/manifest.xml" "$profiles/active/manifest.xml" &&
        cmp -s "$profiles/$felica/permissions.xml" "$profiles/active/permissions.xml" &&
        cmp -s "$profiles/$felica/nfc.conf" "$profiles/active/nfc.conf" &&
        cmp -s "$profiles/$felica/manifest.xml" /vendor/etc/vintf/manifest/ctwo_thales.xml
}

case "${1:-}" in
    --select-thales)
        load_hardware_utags
        publish_hw_props
        # SKU like the stock vhw.xml (dualsim, uwb) -> ne/neu/dne/dneu. init.ctwo.rc copies it to
        # ro.boot.product.hardware.sku in the same early-init action, before servicemanager.
        case "$(getprop ro.vendor.hw.dualsim)-$(getprop ro.vendor.hw.uwb)" in
            true-qorvo) sku=dneu ;;
            true-*) sku=dne ;;
            *-qorvo) sku=neu ;;
            *) sku=ne ;;
        esac
        [ -n "$(getprop ro.vendor.hw.product_sku)" ] || setprop ro.vendor.hw.product_sku "$sku"
        # STOCK17 defaults to non-FeliCa only when the loaded descriptor
        # has no radio tag. A present but unusable tag is a read failure.
        radio=/proc/hw/radio
        felica=false
        if [ -e "$radio" ]; then
            region=$(cat "$radio/ascii")
            case "$region" in
                ''|*[!A-Za-z0-9_-]*) exit 1 ;;
                JPN) felica=true ;;
            esac
        fi

        configured=$(getprop ro.vendor.hw.felica)
        case "$configured" in
            '') setprop ro.vendor.hw.felica "$felica" ;;
            "$felica") ;;
            *) exit 1 ;;
        esac
        [ "$(getprop ro.vendor.hw.felica)" = "$felica" ]
        exit 0
        ;;
    --verify-thales)
        verify_thales_profile
        exit 0
        ;;
    --start-thales)
        verify_thales_profile
        if [ "$felica" = false ]; then
            # Thales StrongBox/Weaver are disabled (see configs/thales/manifest.xml).
            # setprop ctl.start vendor.keymint-strongbox
            # setprop ctl.start vendor.weaver_hal_service
            setprop ro.vendor.ctwo.thales.active true
        fi
        exit 0
        ;;
esac

load_hardware_utags
publish_hw_props
tag=/proc/hw/esim/ascii
# The stock hardware descriptor defaults to false when esim is absent.
esim=false
if [ -f "$tag" ]; then
    esim=$(cat "$tag")
fi

case "$esim" in
    true|false) setprop ro.vendor.hw.esim "$esim" ;;
    *) exit 1 ;;
esac

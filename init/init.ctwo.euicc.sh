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
            setprop ctl.start vendor.keymint-strongbox
            setprop ctl.start weaver_hal_service
            setprop ro.vendor.ctwo.thales.active true
        fi
        exit 0
        ;;
esac

load_hardware_utags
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

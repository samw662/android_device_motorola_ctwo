#!/vendor/bin/sh
# SPDX-License-Identifier: Apache-2.0

set -eu

reload=/proc/hw/reload
case "$(cat "$reload")" in
    2)
        # The UTAG driver loads the hardware partition into procfs on request.
        printf '1\n' > "$reload"
        ;;
    0) ;;
    *) exit 1 ;;
esac
[ "$(cat "$reload")" = 0 ] || exit 1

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

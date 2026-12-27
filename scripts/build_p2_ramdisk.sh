#!/usr/bin/env bash
set -e
REF="/tmp/foxy_linux_p1_ref/rd"
DST="/tmp/foxy_linux_p2_rd"
OUT_GZ="/mnt/e/tab work/work/foxy_linux_p1/ramdisk_p2.cpio.gz"

rm -rf "$DST"
mkdir -p "$DST/dev" "$DST/proc" "$DST/sys" "$DST/tmp" "$DST/data" "$DST/sbin" "$DST/system/bin" "$DST/etc"

cp -a "$REF/init" "$DST/"
cp -a "$REF/ueventd.rc" "$REF/ueventd.sun8i.rc" "$DST/"
cp -a "$REF/nand.ko" "$REF/sunxi-keyboard.ko" "$REF/disp.ko" "$REF/lcd.ko" "$REF/sw-device.ko" "$REF/gslX680.ko" "$DST/"

# Copy adbd, busybox, linker + core runtime libs so /sbin/sh works natively!
cp -a "$REF/sbin/adbd" "$REF/sbin/busybox" "$REF/sbin/linker" "$DST/sbin/"
for lib in libc.so libm.so libdl.so libcutils.so liblog.so libz.so libstdc++.so; do
    [ -f "$REF/sbin/$lib" ] && cp -a "$REF/sbin/$lib" "$DST/sbin/"
done
ln -sf /init "$DST/sbin/ueventd"
ln -sf busybox "$DST/sbin/sh"
cp -a "/mnt/e/tab work/work/foxy_linux_p1/foxy_gui" "$DST/sbin/foxy_gui"
chmod 0755 "$DST/init" "$DST/sbin/adbd" "$DST/sbin/busybox" "$DST/sbin/linker" "$DST/sbin/foxy_gui"

cat << 'PROP' > "$DST/default.prop"
ro.secure=0
ro.allow.mock.location=0
ro.debuggable=1
service.adb.root=1
persist.sys.usb.config=adb
ro.product.manufacturer=FOXLIGO
ro.product.model=FoxyLinux_OS
ro.product.device=astar_y3
ro.serialno=03509af9178500000000
PROP

cat << 'RC' > "$DST/init.rc"
on early-init
    start ueventd

    insmod /nand.ko
    insmod /sunxi-keyboard.ko
    insmod /disp.ko
    insmod /lcd.ko

    # gslX680.ko NOT loaded at boot (cracked glass ghost-touch protection).
    # Toggle ON anytime from PC Helper: insmod /sw-device.ko && insmod /gslX680.ko

on init
    export PATH /sbin:/system/bin
    export LD_LIBRARY_PATH .:/sbin
    mount tmpfs tmpfs /tmp
    mkdir /dev/graphics 0755 root root

on boot
    setprop service.adb.root 1
    ifup lo
    hostname foxy-linux
    domainname foxligo.local
    write /sys/devices/system/cpu/cpu0/cpufreq/scaling_max_freq 1344000
    write /sys/class/power_supply/battery/ihold 500000
    class_start default

service ueventd /sbin/ueventd
    critical

service foxy_gui /sbin/foxy_gui
    class default
    restart

service adbd /sbin/adbd recovery
    disabled

on property:ro.debuggable=1
    write /sys/class/android_usb/android0/enable 0
    write /sys/class/android_usb/android0/idVendor 18D1
    write /sys/class/android_usb/android0/idProduct D001
    write /sys/class/android_usb/android0/functions adb
    write /sys/class/android_usb/android0/enable 1
    start adbd

on property:service.adb.root=1
    write /sys/class/android_usb/android0/enable 0
    restart adbd
    write /sys/class/android_usb/android0/enable 1
RC

cd "$DST"
find . | cpio -o -H newc --quiet | gzip -9 > "$OUT_GZ"
ls -lh "$OUT_GZ"
echo "RAMDISK_P2_OK"

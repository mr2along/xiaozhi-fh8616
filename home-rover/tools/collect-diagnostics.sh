#!/bin/sh
# Read-only diagnostics: no GPIO export/write, config mutation or service restart.
OUT="fh8616-diagnostics-$(date +%Y%m%d-%H%M%S).txt"
exec >"$OUT" 2>&1
section() { echo; echo "===== $1 ====="; }
show_file() { [ -r "$1" ] && { echo "--- $1"; cat "$1"; } || echo "UNAVAILABLE: $1"; }
section IDENTITY
uname -a
show_file /proc/cpuinfo
section MEMORY_FILESYSTEM
free
df -h
mount
section PROCESSES_MODULES
ps
show_file /proc/modules
section GPIO_READ_ONLY
ls -la /sys/class/gpio 2>&1
[ -r /sys/kernel/debug/gpio ] && show_file /sys/kernel/debug/gpio
section PWM_AND_DEVICE_NODES
ls -la /sys/class/pwm 2>&1
ls -la /dev/*gpio* /dev/*pwm* 2>&1
section DRIVER_DIAGNOSTICS
ls -la /proc/driver 2>&1
for f in /proc/driver/chip /proc/driver/isp /proc/driver/vpu /proc/driver/media_process; do show_file "$f"; done
section APPLICATION_BINARIES
ls -la /app/bin /app/abin 2>&1
section NETWORK_LISTENERS
if command -v netstat >/dev/null 2>&1; then netstat -lnt 2>&1; else echo "netstat unavailable"; fi
section END
echo "Report: $OUT"

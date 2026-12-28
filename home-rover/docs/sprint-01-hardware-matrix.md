# Sprint 01 — FH8616 hardware matrix

| Domain | Research evidence | V1 decision | Acceptance item |
|---|---|---|---|
| CPU/OS | FH8616 ARMv6L, Linux 4.9.129 | Lightweight C/C++ runtime | Confirm exact ABI and loader |
| RAM | 64 MiB physical; sample Linux usable memory about 40 MiB | Externalize AI; minimize resident services | Measure with Apollo and runtime |
| Video | RTSP 1280x720; NV12 VPU capture demonstrated | RTSP first; raw capture optional | Measure CPU, latency, memory |
| PTZ | Local ONVIF movement demonstrated | ONVIF adapter first | Verify endpoint/profile on this unit |
| Audio input | RTSP audio used by sample | RTSP audio adapter first | Measure delay and stability |
| Audio output | AAC playback via firmware player demonstrated | Reuse player adapter | Verify codec/rate on target |
| GPIO | No safe write ABI established | Read-only inventory; adapter disabled | Pin map, ownership, voltage, driver ABI |
| PWM/GPIO wave | Device ABI not established | Disabled | Identify module and ioctl contract |
| Robot motors | PTZ movement is not wheel-drive proof | Motion HAL stub only | Motor/driver specs and bench test |
| Vision | PC-side YOLO11n sample | External Vision Server | Define transport and freshness |
| MCP | ESP-IDF implementation is not Linux ARMv6 port | Separate Linux MCP service and cloud bridge | Protocol/transport tests |

## Evidence limits

The research concerns two QN-L23PA0904 units; similar devices may differ. GC2375 MIPI is reported as active on the studied unit; presence of a GC1084 firmware library does not prove that sensor is fitted. GPIO getters are read-only evidence. A local Unix socket does not provide XiaoZhi Cloud connectivity. The PC-side AI sample is not an FH8616 executable.

## Exit criteria

Review the actual device diagnostic report, record ABI and memory budget, and classify every hardware adapter as verified, unsupported or awaiting a safe test. No GPIO write or wheel-motor test is included in Sprint 01.

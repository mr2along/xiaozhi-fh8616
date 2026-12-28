# HOME ROVER Full — FH8616 Linux ARMv6

HOME ROVER is a modular mobile home-assistant platform. FH8616 is the robot's central embedded controller. Compute-heavy ASR/LLM/TTS and computer vision remain external services.

## Architecture

XiaoZhi Cloud <-> authenticated XiaoZhi transport adapter <-> MCP bridge
<-> FH8616 runtime (command router, safety supervisor, local IPC)
<-> HAL adapters: audio, camera/PTZ, GPIO, differential-drive motion.
RTSP/NV12 video feeds the external Vision Server. Home Assistant is an optional smart-home service, not the robot MCU.

## Source layout

- runtime/: lifecycle, command dispatch and safety state machine.
- hal/: stable interfaces and platform-specific adapters.
- services/: audio, camera, vision client, MCP and XiaoZhi bridge.
- config/: device profiles and deployment configuration.
- tools/: read-only diagnostics and deployment helpers.
- tests/: host unit tests and hardware acceptance tests.
- docs/: architecture, protocols, safety and bring-up records.

## Sprint 01 status

Source scaffolding and read-only diagnostics are provided. This is not yet hardware-validated.

1. Record FH8616 target profile: ARMv6L, Linux 4.9.129, uClibc; exact ABI/toolchain pending.
2. Define HAL contracts for GPIO, camera/PTZ, audio and motion.
3. Collect diagnostics without exporting GPIOs, writing sysfs, changing firmware or stopping Apollo.
4. Use fail-closed stubs: unverified operations return HR_ERR_UNSUPPORTED.
5. Record evidence needed before enabling each adapter.

## Build safe host smoke test

Run make test from this directory. This tests the stub contract on the build host only; it does not access camera hardware and is not a cross-compiled target binary.

## Device diagnostics

Copy tools/collect-diagnostics.sh to an authorized FH8616 shell and run it with sh. Review and redact serials, MAC/IP addresses, keys and credentials before sharing the report.

## Hardware acceptance gate

Before enabling GPIO or motion adapters, collect uname, cpuinfo, free, proc/modules, GPIO/PWM sysfs and device-node inventories, proc/driver inventory, debug GPIO ownership (if available), pin numbering, voltage domain, schematic, motor/driver datasheets, current and thermal limits, and E-stop wiring.

A readable GPIO value or successful CLI response does not prove a pin is safe to drive.

## Safety invariants

- LLM output is never a raw GPIO/motor command.
- Motion commands are bounded and require a live safety permit.
- Timeout, stale vision, lost communication or process failure causes STOP.
- Reconnection never resumes motion automatically.
- A physical E-stop independently removes motor-driver enable/power.
- Unknown hardware capability returns unsupported; no guessed fallback.

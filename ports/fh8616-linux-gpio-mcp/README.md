# FH8616 Linux GPIO MCP daemon (research port)

This directory is a **Linux userspace port**, separate from the ESP-IDF firmware tree.
The upstream `main/mcp_server.*` implementation is ESP-IDF-specific and must not be
compiled for the FH8616 ARMv6/uClibc Linux target.

## Scope

- MCP JSON-RPC 2.0 over a local Unix-domain socket.
- Tools: `gpio.status`, `gpio.read`, `gpio.mode`, `gpio.write`.
- Linux GPIO sysfs backend for initial bring-up on the camera kernel.
- No automatic pin mapping, no GPIO numbers assumed safe, no motor waveform engine.
- No writes occur until the daemon is explicitly started and a tool call is received.

The daemon is a local MCP endpoint. A separate XiaoZhi transport adapter must forward
authenticated `type=mcp` payloads to this socket and return the response. This port
does not pretend that a local Unix socket alone connects cloud AI to the device.

## Build

Requires an ARMv6 hard/soft-float toolchain compatible with the device's uClibc ABI
and cJSON headers/library. Set `CC`, `CFLAGS`, `CJSON_CFLAGS`, and `CJSON_LIBS`
for the actual toolchain/sysroot.

```sh
make
```

Do not use a generic ARMv7/ARMv8 binary on the FH8616. Verify the produced ELF with
`file` and the target loader with `readelf -l`.

## GPIO backend

The initial backend uses `/sys/class/gpio`, if enabled by this kernel. Linux documents
this interface as deprecated; it may be absent, disabled, or restricted by existing
kernel drivers. The daemon deliberately does not seize already-owned pins automatically.
GPIO export/direction changes can conflict with Apollo, camera, Wi-Fi, IR or board drivers.

Before enabling a pin:
1. Inspect `/proc/modules`, `/sys/kernel/debug/gpio` (if mounted), device tree and
   board schematics.
2. Identify the GPIO controller numbering and line ownership.
3. Confirm voltage domain, direction, pull configuration and external circuit.
4. Add the pin to a reviewed allowlist; keep reserved pins denied.
5. Test with the motor driver physically disconnected.

## Safety contract

- The daemon is intended for isolated bench research, not unattended operation.
- A tool call has no authority to change pin mux, kernel ownership or device-tree state.
- No bit-banging / software PWM is provided. Timing-sensitive waveforms require the
  verified FH GPIO-wave driver ABI or a kernel driver.
- Motor power must have a separate physical E-STOP that interrupts driver enable/power.
- Never connect a GPIO directly to a motor, relay coil, or voltage above the SoC I/O rating.
- User-only tool visibility is not authorization. Enforce authorization in the gateway/socket ACL.

## Planned integration

```
XiaoZhi Cloud <-> existing authenticated XiaoZhi transport
                         |
                  MCP payload adapter
                         |
              /mnt/sd/home_rover/run/gpio-mcp.sock
                         |
                   fh_gpio_mcpd
                         |
                 Linux GPIO backend
```

The socket is local-only and should be mode 0660 in a dedicated group. Do not expose it
on Wi-Fi/TCP. The service should run under the least-privileged account that can access
the selected GPIO sysfs nodes.

## Known gaps (must be closed on hardware)

- Confirm whether `CONFIG_GPIO_SYSFS` is enabled.
- Confirm GPIO numbering and whether pins 7,0,1,2,3,6,50,51 are actual Linux GPIO IDs;
  the previously mapped motor-control numbers are not proof of sysfs numbering.
- Confirm cJSON availability/ABI and cross-toolchain.
- Implement/verify PWM only after inspecting `/sys/class/pwm`.
- Implement GPIO-wave only after identifying the exact ioctl/device ABI.
- Test Apollo coexistence, restart behavior, CPU/RAM and watchdog behavior.

# Controller behavior and development

## Data flow

The [number platform](../components/loctekmotion_desk/number.py) registers the target, measured height and motion status. [Desk](../components/loctekmotion_desk/desk.cpp) reads the desk UART and optionally a separate keypad UART. It passes valid events to [Motion](../components/loctekmotion_desk/motion.h), which runs locally without a Home Assistant connection. Do not assign additional readers to either bus.

The [frame decoder](../components/loctekmotion_protocol/frame.h) checks start and end markers, length and CRC16-Modbus. The checksum covers length, type and payload and is transmitted high byte first. Height messages use type `0x12` and length 7 or 10. Keypad messages use type `0x02` and length 5 or 6. The display is encoded as three seven-segment digits. Invalid digits and corrupt frames cannot refresh the feedback timer.

## Movement and timeouts

| Condition | Response |
| --- | --- |
| New target | Release any previous drive, wake the display and require fresh in-range feedback. Repeat neutral wake requests about every 500 ms while waiting for a remote target. |
| Valid height | Choose direction from measured height and target. Repeat the direction command every 108 ms by default. |
| Target reached or crossed, reversed travel or out-of-range reading | End the drive and send release. |
| No valid feedback for 1 s or no progress for 2 s | End the drive and send release. |
| 30 s from the initial request | End the drive even if progress continues. |
| Missing held-key repeats for 500 ms | End manual travel. Release and press again to restart. |
| Home Assistant preset | Wait 200 ms after the first new in-range height. Idle release also requires 1.25 s of screen enable. Send the memory command once if the latest sample is less than 1 s old. Stop cancels the queued command. |
| Keypad preset | Keep the 200 ms delay for physical keys. |
| After a Home Assistant preset | Request height about once per second for up to 25 s. Stop or a new movement request cancels polling. Never poll during a held direction command. |

During preset polling, the status retains the last observed direction for up to 1.5 s after a height change to bridge gaps between readings. Outside polling it uses 800 ms. This affects the displayed estimate only. Travel timeouts are independent.

Once dispatched, a stored preset runs on the control box. The ESP cannot guarantee interruption or enforce its target-move limits during that operation. The configured limits also do not constrain an independent physical controller.

## Child lock request

The ESP ignores a new toggle during an active request or preset polling. After a fresh in-range height, it waits 200 ms and requires a sample less than one second old. A timeout ends the request without sending M. Once the first M frame goes out, the ESP keeps enable asserted, repeats M at intervals of at least 108 ms and sends a neutral release after six seconds. A new target or preset supersedes the hold. No lock state is inferred from height replies.

## Wake confirmation

Remote requests discard buffered UART bytes and partial frames. An acknowledgement or heartbeat alone cannot confirm height. Without confirmation the request expires after 1.5 s. A late reply cannot start a cancelled or expired move. **Wake display** uses the same checks without requesting motion. It runs once at boot and ignores presses during a pending operation or post-preset polling.

With `screen_idle_release: "true"`, the direct controller starts with enable configured as an input with a weak pull-down. Another device can still hold it high. Before a request the ESP asserts HIGH and keeps it high through neutral retries. It releases the pin after probe completion, cancellation, timeout, target completion or the 25 s preset polling window. The final outgoing frame drains first. Configuration switches hold enable during transmission and single configuration presses hold it for 250 ms. This mode uses the 1.5 s deadline and cannot be combined with wake retry.

For a verified direct connection, `screen_wake_retry: "true"` enables one recovery attempt if there is no valid height after 500 ms. The ESP temporarily switches the enable pin to input with a weak pull-down for 150 ms, then restores the high output and requests height again. The line may stay high if another device drives it. Recovery extends the deadline from 1.5 s to 2.15 s after the initial request. The 200 ms wait must finish before this deadline. Target motion can begin upon fresh feedback. Travel watchdogs remain unchanged. The ESP never repeats a dispatched preset.

In idle-release mode, a remote preset waits at least 1,250 ms from the request or the assertion of screen enable, whichever comes later. The 200 ms delay after the first valid height runs in parallel. For example, a reply at 608 ms allows dispatch at 1,250 ms, and a first reply at 1,274 ms allows dispatch at 1,474 ms. At 1,500 ms the request expires even if the delays have just elapsed. The latest height must still be less than one second old. This experimental timing does not affect probes, target moves or keypad commands.

After the first valid height, the controller stops sending neutral wake retries. Additional samples do not restart the 200 ms wait. The enable output stays high when sending the native preset. If the deadline expires first, the pending command is discarded.

`direction_interval_ms` sets the spacing of repeated direction frames for target heights (80–150 ms, default 108). It leaves native presets, physical keypad timing and watchdogs unchanged.

## Tests

Run the native C++17 tests from the project root using Clang or GCC.

```sh
set -e
out=$(mktemp -d)
for test in protocol motion; do
  c++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -Icomponents "tests/$test.cpp" -o "$out/$test"
  "$out/$test"
done
```

The [protocol suite](../tests/protocol.cpp) covers fragmented and corrupt frames, embedded delimiter bytes and keypad variants. The [motion suite](../tests/motion.cpp) covers stale data, target changes, timeouts, reversal, lost releases, queued preset cancellation and timer rollover. GitHub Actions runs both suites on pushes to main and on pull requests. See [continuous integration](ci.md) for build, lint and release checks.

The native tests do not exercise physical UART hardware. Use the [build instructions](installation.md) to compile both configurations before changing hardware.

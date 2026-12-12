# Controller behavior and development

## Data flow

The [number platform](../components/loctekmotion_desk/number.py) registers the target, measured height and motion status. [Desk](../components/loctekmotion_desk/desk.cpp) reads the desk UART and optionally a separate keypad UART. It passes valid events to [Motion](../components/loctekmotion_desk/motion.h), which runs locally without a Home Assistant connection. Do not assign additional readers to either bus.

The [frame decoder](../components/loctekmotion_protocol/frame.h) checks start and end markers, length and CRC16-Modbus. The checksum covers length, type and payload and is transmitted high byte first. Height messages use type `0x12` and length 7 or 10. Keypad messages use type `0x02` and length 5 or 6. The display is encoded as three seven-segment digits. Invalid digits and corrupt frames cannot refresh the feedback timer.

## Movement and timeouts

| Condition | Response |
| --- | --- |
| New target | Release any previous drive, wake the display and wait up to 1.5 s for fresh feedback. |
| Valid height | Choose direction from measured height and target. Repeat the direction command every 108 ms. |
| Target reached or crossed, reversed travel or out-of-range reading | End the drive and send release. |
| No valid feedback for 1 s or no progress for 2 s | End the drive and send release. |
| 30 s from the initial request | End the drive even if progress continues. |
| Missing held-key repeats for 500 ms | End manual travel. Release and press again to restart. |
| Preset selected | Queue one command after a 200 ms wake delay. Stop can cancel it while queued. |

Once dispatched, a stored preset runs on the control box. The ESP cannot guarantee interruption or enforce its target-move limits during that operation. The configured limits also do not constrain an independent physical controller.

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

The [protocol suite](../tests/protocol.cpp) covers fragmented and corrupt frames, embedded delimiter bytes and keypad variants. The [motion suite](../tests/motion.cpp) covers stale data, target changes, timeouts, reversal, lost releases, queued preset cancellation and timer rollover. To enable CI, place the [optional GitHub Actions example](github-actions.example.yml) at `.github/workflows/tests.yml` using an account authorized to manage workflows. It runs both suites on pushes and pull requests.

The native tests do not exercise physical UART hardware. Use the [build instructions](installation.md) to compile both configurations before changing hardware.

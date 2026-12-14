#include "loctekmotion_desk/motion.h"
#include <cassert>
#include <string_view>

using esphome::loctekmotion_desk::Motion;
using namespace std::string_view_literals;

int main() {
  Motion desk;
  desk.limits(70, 125);
  assert(desk.status(0) == "unknown"sv);
  assert(desk.observe(80, 0) == 0);
  assert(desk.status(0) == "idle"sv);
  for (float invalid : {69.f, 126.f, NAN}) {
    assert(desk.request(invalid, 0) == 8);
    assert(!desk.active());
  }

  // Never start from a cached height, even after a previous successful read.
  assert(desk.request(90, 100) == 8);
  assert(desk.status(100) == "waiting"sv);
  assert(desk.tick(599) == 0);
  assert(desk.tick(600) == Motion::RELEASE);
  assert(desk.tick(601) == 0);
  assert(desk.tick(1100) == Motion::RELEASE);
  assert(desk.tick(1600) == 8);
  assert(desk.observe(81, 1700) == 0 && !desk.active());
  desk.request(81, 1800);
  assert(desk.observe(81, 1810) == 8);
  assert(desk.tick(1811) == 0);

  desk.request(90, 2000);
  desk.observe(81, 2050);
  assert(desk.status(2050) == "starting"sv);
  assert(desk.tick(2050) == 1);
  assert(desk.tick(2157) == 0);
  assert(desk.tick(2158) == 1);
  desk.observe(82, 2200);
  assert(desk.status(2200) == "up"sv);
  assert(desk.observe(90.1f, 2300) == 8);
  assert(desk.tick(2400) == 0);
  assert(desk.status(3200) == "idle"sv);

  desk.request(75, 3300);
  desk.observe(90, 3350);
  assert(desk.tick(3350) == 2);
  desk.observe(89, 3500);
  assert(desk.status(3500) == "down"sv);
  assert(desk.observe(75, 3600) == 8);

  // New target interrupts the previous drive and waits for fresh feedback.
  desk.request(95, 4000);
  desk.observe(75, 4100);
  assert(desk.tick(4100) == 1);
  assert(desk.request(72, 4200) == 8);
  assert(desk.tick(4300) == 0);
  desk.observe(76, 4350);
  assert(desk.tick(4350) == 2);
  assert(desk.observe(77, 4400) == 8); // Wrong direction
  desk.request(90, 4500);
  assert(desk.observe(126, 4600) == 8);
  assert(!desk.active());

  desk.request(100, 5000);
  desk.observe(80, 5100);
  assert(desk.tick(6100) == 8); // No feedback
  desk.request(100, 6200);
  desk.observe(80, 6300);
  for (unsigned t = 6800; t <= 7800; t += 500) {
    desk.observe(80, t);
    assert(desk.tick(t) == 1);
  }
  assert(desk.tick(8300) == 8); // Feedback but no progress

  // Time limit with continuous progress, across a millis() wrap.
  constexpr uint32_t start = UINT32_MAX - 10000;
  desk.request(125, start);
  for (uint32_t t = 0; t < 30000; t += 500) {
    desk.observe(75.f + t / 1000.f, start + t);
    assert(desk.tick(start + t) == 1);
  }
  assert(desk.tick(start + 30000) == 8);

  assert(desk.key(1, 0) == 8);
  desk.observe(90, 50);
  assert(desk.tick(50) == 1);
  assert(desk.key(1, 400) == 0);
  assert(desk.tick(800) == 1);
  assert(desk.tick(900) == 8); // Lost release
  assert(desk.key(1, 950) == 0 && !desk.active());
  desk.key(8, 960);
  desk.key(2, 1000);
  desk.observe(90, 1010);
  assert(desk.tick(1010) == 2);
  assert(desk.key(8, 1050) == 8);
  assert(desk.tick(1200) == 0);

  desk.key(9, 1300);
  desk.key(8, 1310);
  assert(desk.tick(1499) == 0);
  assert(desk.tick(1500) == 9);
  assert(desk.tick(1800) == 0);
  // A sleeping controller can ignore the first wake. Retry only neutral
  // frames, then send exactly one memory command and poll for feedback.
  desk.preset(5, 2000);
  assert(desk.tick(2200) == 0);
  assert(desk.tick(2505) == Motion::RELEASE);
  assert(desk.tick(3010) == Motion::RELEASE);
  assert(desk.tick(3049) == 0);
  desk.observe(80, 3050);
  assert(desk.tick(3249) == 0);
  assert(desk.tick(3250) == 5);
  assert(desk.tick(3251) == 0);
  assert(desk.tick(4250) == Motion::RELEASE);
  assert(desk.tick(4251) == 0);
  assert(desk.tick(27250) == Motion::RELEASE);
  assert(desk.tick(28250) == 0);

  desk.preset(9, 30000);
  desk.observe(80, 31050);
  assert(desk.tick(31250) == 9);
  desk.request(95, 32000);
  desk.observe(80, 32020);
  assert(desk.tick(32020) == 1);
  assert(desk.tick(32250) == 1); // No poll during a drive.
  desk.stop();
  assert(desk.tick(33250) == 0);

  desk.request(95, UINT32_MAX - 200);
  assert(desk.tick(299) == Motion::RELEASE);
  desk.observe(80, 350);
  assert(desk.tick(350) == 1);
  desk.stop();

  // Cancel pending work even after the last wake attempt.
  desk.preset(5, 2000);
  assert(desk.tick(3000) == Motion::RELEASE);
  assert(desk.stop() == 8);
  assert(desk.tick(3250) == 0);
  desk.preset(5, 2000);
  assert(desk.tick(3500) == Motion::RELEASE); // Stale command
  assert(desk.tick(3600) == 0);
  desk.preset(5, 4000);
  desk.observe(80, 5050);
  assert(desk.tick(5250) == 5);
  desk.stop();
  assert(desk.tick(6250) == 0);
  desk.request(90, 2300);
  desk.stop();
  desk.observe(80, 2350);
  assert(desk.tick(2350) == 0);

  // Remote presets require a fresh in-range height, even with cached data.
  desk.preset(5, 8000);
  assert(desk.tick(9250) != 5);
  assert(desk.tick(9500) == Motion::RELEASE);
  assert(!desk.active());
  desk.observe(85, 9550);
  assert(desk.tick(9600) == 0);

  // UART-only wake keeps enable asserted through probes, presets and expiry.
  Motion uart_only;
  uart_only.limits(70, 125);
  assert(uart_only.probe(0) == Motion::RELEASE);
  for (uint32_t t = 1; t <= 1500; ++t) {
    assert(uart_only.tick(t) == (t % 500 == 0 ? Motion::RELEASE : 0));
    assert(!uart_only.screen_released());
  }
  assert(!uart_only.active());

  // Replay the old height timestamp as a hypothetical independent reply.
  // The actual trace sent the preset at 1228 ms, before height at 1274 ms.
  assert(uart_only.preset(5, 2000) == Motion::RELEASE);
  for (uint32_t t = 1; t <= 2000; ++t) {
    if (t == 1274)
      uart_only.observe(73.5f, 2000 + t);
    const auto expected = t == 500 || t == 1000 ? Motion::RELEASE
                          : t == 1474           ? 5
                                                : 0;
    assert(uart_only.tick(2000 + t) == expected);
    assert(!uart_only.screen_released());
  }
  // With only a cached height, no memory command may be sent.
  assert(uart_only.preset(5, 5000) == Motion::RELEASE);
  for (uint32_t t = 1; t <= 1500; ++t) {
    assert(uart_only.tick(5000 + t) == (t % 500 == 0 ? Motion::RELEASE : 0));
    assert(!uart_only.screen_released());
  }
  assert(!uart_only.active());

  // Idle release is opt-in. Assert enable on demand, keep it through
  // neutral retries and final preset polling, release on all exit paths.
  Motion idle;
  idle.limits(70, 125);
  idle.set_idle_release(true);
  assert(idle.screen_released());
  assert(idle.probe(0) == Motion::RELEASE && !idle.screen_released());
  assert(idle.tick(500) == Motion::RELEASE && !idle.screen_released());
  assert(idle.observe(74, 590) == 0 && idle.screen_released());
  assert(idle.preset(5, 1000) == Motion::RELEASE && !idle.screen_released());
  assert(idle.tick(1500) == Motion::RELEASE && !idle.screen_released());
  assert(idle.tick(2000) == Motion::RELEASE && !idle.screen_released());
  assert(idle.tick(2500) == Motion::RELEASE && idle.screen_released());
  idle.observe(74, 2510);
  assert(idle.tick(2710) == 0 && idle.screen_released());

  // The desk reported 74 cm at 608 ms but ignored a preset at 791 ms.
  idle.preset(5, 3000);
  assert(idle.tick(3500) == Motion::RELEASE && !idle.screen_released());
  idle.observe(74, 3608);
  for (uint32_t t = 3608; t < 4250; ++t)
    assert(idle.tick(t) == 0 && !idle.screen_released());
  assert(idle.tick(4250) == 5 && !idle.screen_released());
  assert(idle.tick(4251) == 0);
  assert(idle.probe(4260) == 0 && !idle.screen_released());
  assert(idle.tick(5250) == Motion::RELEASE && !idle.screen_released());
  assert(idle.tick(29249) == Motion::RELEASE && !idle.screen_released());
  assert(idle.tick(29250) == 0 && idle.screen_released());

  // A stale sample cannot authorize dispatch. Late feedback still needs
  // 200 ms to settle and must fit inside the original request deadline.
  idle.preset(9, 0);
  idle.observe(114, 250);
  assert(idle.tick(1250) == 0);
  assert(idle.tick(1500) == Motion::RELEASE && idle.screen_released());
  idle.preset(9, 0);
  idle.observe(114, 1274);
  assert(idle.tick(1473) == 0);
  assert(idle.tick(1474) == 9);
  idle.preset(5, 0);
  idle.observe(74, 1300);
  assert(idle.tick(1500) == Motion::RELEASE && idle.screen_released());

  // Count from actual assertion across rollover. A replacement when
  // already enabled must still wait from its own request.
  idle.preset(5, UINT32_MAX - 509);
  idle.screen_enabled(UINT32_MAX - 499);
  idle.observe(74, 108);
  assert(idle.tick(749) == 0);
  assert(idle.tick(750) == 5);
  idle.preset(9, 800);
  idle.observe(114, 1400);
  assert(idle.tick(2049) == 0);
  assert(idle.tick(2050) == 9);
  idle.stop();

  idle.preset(9, 30000);
  idle.observe(114, 30590);
  assert(idle.stop() == Motion::RELEASE && idle.screen_released());
  assert(idle.tick(31250) == 0);
  idle.request(90, 31000);
  idle.observe(74, 31590);
  assert(idle.tick(31590) == 1 && !idle.screen_released());
  assert(idle.observe(90, 32000) == Motion::RELEASE && idle.screen_released());
  idle.request(90, 33000);
  assert(idle.observe(130, 33100) == Motion::RELEASE && idle.screen_released());
  idle.probe(UINT32_MAX - 499);
  assert(idle.tick(0) == Motion::RELEASE && !idle.screen_released());
  assert(idle.tick(1000) == Motion::RELEASE && idle.screen_released());

  // A 1.207 s gap between reports occurred during normal preset travel.
  for (bool up : {true, false}) {
    Motion preset;
    preset.limits(70, 125);
    preset.set_idle_release(true);
    preset.preset(up ? 5 : 9, 0);
    preset.observe(90, 600);
    assert(preset.tick(1250) == (up ? 5 : 9));
    preset.observe(90, 1450);
    preset.observe(up ? 93 : 87, 2450);
    assert(preset.status(3656) == (up ? "up"sv : "down"sv));
    preset.observe(up ? 96 : 84, 3657);
    assert(preset.status(5156) == (up ? "up"sv : "down"sv));
    assert(preset.status(5157) == "idle"sv);
  }

  desk.set_screen_retry(true);
  desk.preset(5, 0);
  assert(desk.status(0) == "waiting"sv);
  assert(desk.tick(499) == 0 && !desk.screen_released());
  assert(desk.tick(500) == 0 && desk.screen_released());
  desk.observe(85, 600); // No confirmation while the pin is released.
  assert(desk.tick(649) == 0 && desk.screen_released());
  assert(desk.tick(650) == Motion::RELEASE && !desk.screen_released());
  assert(desk.tick(1150) == Motion::RELEASE);
  assert(desk.tick(1650) == Motion::RELEASE);
  assert(desk.tick(1900) == 0);
  desk.observe(85, 1901);
  assert(desk.tick(2100) == 0);
  assert(desk.tick(2101) == 5);
  assert(desk.tick(2102) == 0);
  desk.stop();

  // No response, late response, stale response, out of range.
  desk.preset(9, 0);
  desk.tick(500);
  desk.tick(650);
  assert(desk.tick(2150) == Motion::RELEASE && !desk.active());
  desk.observe(85, 2151);
  assert(desk.tick(2152) == 0);
  desk.preset(9, 0);
  desk.observe(85, 50);
  assert(desk.tick(1050) == 0 && !desk.screen_released());
  assert(desk.tick(1250) != 9);
  assert(desk.observe(126, 1300) == Motion::RELEASE && !desk.active());

  // Stop and replacement restore the output without replaying the old request.
  desk.preset(3, 0);
  desk.tick(500);
  assert(desk.stop() == Motion::RELEASE && !desk.screen_released());
  desk.observe(80, 1200);
  assert(desk.tick(1900) == 0);
  desk.preset(4, 0);
  desk.tick(500);
  desk.request(95, 550);
  assert(!desk.screen_released());
  desk.tick(1050);
  assert(desk.screen_released());
  desk.tick(1200);
  desk.observe(80, 2300);
  assert(desk.tick(2300) == 1);
  assert(desk.tick(3300) == Motion::RELEASE);

  // The diagnostic probe can never dispatch movement, including across wrap.
  assert(desk.probe(UINT32_MAX - 200) == Motion::RELEASE);
  desk.tick(299);
  assert(desk.screen_released());
  assert(desk.tick(449) == Motion::RELEASE);
  assert(desk.observe(80, 500) == 0 && !desk.active());
  assert(desk.tick(1699) == 0);

  // Cold and warm response times from the display probe, in milliseconds.
  assert(desk.preset(5, 0) == Motion::RELEASE);
  assert(desk.tick(505) == 0 && desk.screen_released());
  assert(desk.tick(672) == Motion::RELEASE && !desk.screen_released());
  assert(desk.tick(1217) == Motion::RELEASE);
  desk.observe(74, 1261);
  assert(desk.tick(1460) == 0);
  assert(desk.tick(1461) == 5 && !desk.screen_released());
  assert(desk.tick(1462) == 0);
  desk.stop();

  desk.preset(9, 0);
  desk.observe(114, 57);
  assert(desk.tick(256) == 0);
  assert(desk.tick(257) == 9 && !desk.screen_released());
  desk.observe(114, 276);
  assert(desk.tick(477) == 0);
  desk.stop();

  // No neutral retry at 500 ms. New samples do not restart the delay.
  desk.preset(9, 0);
  desk.observe(114, 450);
  assert(desk.tick(500) == 0 && !desk.screen_released());
  desk.observe(114, 640);
  assert(desk.tick(650) == 9 && !desk.screen_released());
  desk.preset(5, 0);
  desk.observe(74, 57);
  desk.stop();
  assert(desk.tick(257) == 0);
  desk.preset(5, 0);
  desk.observe(74, 57);
  desk.preset(9, 100);
  assert(desk.tick(257) == 0);
  assert(desk.tick(1600) == Motion::RELEASE);
  desk.preset(5, 0);
  desk.tick(500);
  desk.tick(650);
  desk.observe(74, 1950);
  assert(desk.tick(2150) == Motion::RELEASE && !desk.active());
  desk.preset(5, UINT32_MAX - 150);
  desk.observe(74, UINT32_MAX - 99);
  assert(desk.tick(99) == 0);
  assert(desk.tick(100) == 5 && !desk.screen_released());
  desk.stop();

  desk.set_direction_interval(90);
  desk.request(95, 0);
  desk.observe(80, 10);
  assert(desk.tick(10) == 1 && desk.tick(99) == 0 && desk.tick(100) == 1);
  assert(desk.tick(1010) == Motion::RELEASE);

  Motion lock;
  lock.limits(70, 125);
  lock.set_idle_release(true);
  lock.observe(80, 0);
  assert(lock.child_lock(10) == Motion::RELEASE);
  assert(lock.lock_active() && !lock.screen_released());
  assert(lock.tick(510) == Motion::RELEASE);
  assert(lock.tick(1510) == Motion::RELEASE && !lock.lock_active());
  assert(lock.observe(80, 1511) == 0 && lock.tick(1800) == 0);
  lock.child_lock(2000);
  assert(lock.observe(69, 2010) == Motion::RELEASE && !lock.lock_active());

  // The six seconds start with the first M frame, not the wake request.
  lock.child_lock(3000);
  lock.observe(80, 3500);
  assert(lock.tick(3699) == 0);
  assert(lock.tick(3700) == 6);
  assert(lock.child_lock(3750) == 0);
  assert(lock.tick(3807) == 0);
  for (uint32_t t = 3808; t < 9700; t += 108) {
    assert(lock.tick(t) == 6);
    assert(lock.lock_active() && !lock.screen_released());
  }
  assert(lock.tick(9699) == 0);
  assert(lock.tick(9700) == Motion::RELEASE && lock.screen_released());
  assert(!lock.lock_active() && lock.tick(9800) == 0);

  lock.child_lock(10000);
  lock.stop();
  lock.observe(80, 10100);
  assert(lock.tick(10300) == 0 && !lock.lock_active());
  lock.child_lock(UINT32_MAX - 400);
  lock.observe(80, UINT32_MAX - 300);
  assert(lock.tick(UINT32_MAX - 100) == 6);
  assert(lock.stop() == Motion::RELEASE && lock.tick(10) == 0);
  assert(lock.screen_released());

  // Reject a stale sample even if a delayed loop missed the settle time.
  lock.child_lock(0);
  lock.observe(80, 10);
  assert(lock.tick(1010) == 0);
  assert(lock.tick(1500) == Motion::RELEASE && !lock.lock_active());

  // A preset replaces the hold. Polling must not be interrupted by a toggle.
  lock.child_lock(2000);
  lock.observe(80, 2200);
  assert(lock.tick(2400) == 6);
  assert(lock.preset(5, 2450) == Motion::RELEASE && !lock.lock_active());
  lock.observe(80, 3200);
  assert(lock.tick(3700) == 5);
  assert(lock.child_lock(3750) == 0 && !lock.lock_active());
  assert(lock.tick(4700) == Motion::RELEASE);
  lock.stop();

  // Keypad input takes precedence, including across timer rollover.
  lock.set_idle_release(false);
  lock.child_lock(UINT32_MAX - 400);
  lock.observe(80, UINT32_MAX - 300);
  assert(lock.tick(UINT32_MAX - 100) == 6);
  assert(lock.tick(7) == 6);
  assert(lock.key(1, 10) == Motion::RELEASE && !lock.lock_active());
  assert(lock.child_lock(11) == 0 && lock.targeting());
  assert(lock.key(Motion::RELEASE, 20) == Motion::RELEASE);
  assert(lock.tick(200) == 0);
}

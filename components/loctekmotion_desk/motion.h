#pragma once
#include <cmath>
#include <cstdint>

namespace esphome::loctekmotion_desk {

// One owner for movement, including the physical keypad. Command numbers
// match the keypad decoder. Zero means no transmission, 8 means release.
class Motion {
public:
  static constexpr uint8_t RELEASE = 8;
  enum class Phase {
    IDLE,
    WAIT_HEIGHT,
    MOVING,
    PRESET,
    PROBE,
    LOCK_WAIT,
    LOCK_HOLD
  };
  void set_screen_retry(bool enabled) { retry_enabled_ = enabled; }
  void set_direction_interval(uint32_t ms) { interval_ = ms; }
  void set_idle_release(bool enabled) { idle_release_ = enabled; }
  bool screen_released() const {
    return recovering_ || (idle_release_ && !active() && !polling_);
  }
  bool waiting() const {
    return phase_ == Phase::WAIT_HEIGHT || phase_ == Phase::PROBE ||
           phase_ == Phase::LOCK_WAIT ||
           (phase_ == Phase::PRESET && !keypad_preset_);
  }
  bool lock_active() const {
    return phase_ == Phase::LOCK_WAIT || phase_ == Phase::LOCK_HOLD;
  }
  uint8_t child_lock(uint32_t now) {
    if (active() || polling_)
      return 0;
    stop();
    phase_ = Phase::LOCK_WAIT;
    started_ = sent_ = now;
    return RELEASE;
  }
  uint8_t probe(uint32_t now) {
    if (active() || polling_)
      return 0;
    stop();
    phase_ = Phase::PROBE;
    started_ = sent_ = now;
    return RELEASE;
  }
  void limits(float low, float high) {
    low_ = low;
    high_ = high;
  }
  bool active() const { return phase_ != Phase::IDLE; }
  bool targeting() const {
    return phase_ == Phase::WAIT_HEIGHT || phase_ == Phase::MOVING;
  }
  float position() const { return position_; }
  bool in_range(float x) const { return x >= low_ && x <= high_; }

  uint8_t stop() {
    phase_ = Phase::IDLE;
    direction_ = 0;
    manual_ = false;
    polling_ = false;
    recovering_ = retried_ = confirmed_ = false;
    return RELEASE;
  }

  uint8_t request(float target, uint32_t now, bool manual = false) {
    stop();
    if (in_range(target)) {
      target_ = target;
      started_ = sent_ = now;
      manual_ = manual;
      phase_ = Phase::WAIT_HEIGHT;
    }
    return RELEASE; // Wake the display and require a NEW sample before driving.
  }

  uint8_t preset(uint8_t code, uint32_t now, bool keypad = false) {
    stop();
    if (code == 3 || code == 4 || code == 5 || code == 9) {
      preset_ = code;
      enabled_at_ = now;
      keypad_preset_ = keypad;
      phase_ = Phase::PRESET;
      started_ = sent_ = now;
    }
    return RELEASE;
  }

  // Pin setup may lag the request. Keep the expiry tied to started_.
  void screen_enabled(uint32_t now) { enabled_at_ = now; }

  uint8_t key(uint8_t code, uint32_t now) {
    last_key_ = now;
    if (code == key_)
      return 0;
    key_ = code;
    switch (code) {
    case 1:
    case 2:
      return request(code == 1 ? high_ : low_, now, true);
    case 3:
    case 4:
    case 5:
    case 9:
      return preset(code, now, true);
    case 6:
    case 7:
      stop();
      return code;
    case RELEASE:
      // Releasing a momentary preset key must not cancel the queued press.
      return phase_ == Phase::PRESET ? 0 : stop();
    default:
      return stop();
    }
  }

  uint8_t observe(float x, uint32_t now) {
    if (!in_range(x)) {
      position_ = NAN;
      observed_ = 0;
      return targeting() || waiting() ? stop() : 0;
    }
    if (in_range(position_) && x != position_ && now - sample_ < 1500) {
      observed_ = x > position_ ? 1 : -1;
      changed_ = now;
    }
    position_ = x;
    sample_ = now;
    if (waiting()) {
      if (expire(now))
        return RELEASE;
      if (recovering_)
        return 0;
      if (phase_ == Phase::PROBE) {
        stop();
        return 0;
      }
      if (!confirmed_) {
        confirmed_at_ = now;
        confirmed_ = true;
      }
    }
    if (!targeting())
      return 0;
    if (phase_ == Phase::WAIT_HEIGHT) {
      if (std::fabs(x - target_) < 0.05f ||
          (manual_ && ((key_ == 1 && x >= high_) || (key_ == 2 && x <= low_))))
        return stop();
      direction_ = x < target_ ? 1 : -1;
      phase_ = Phase::MOVING;
      progress_ = now;
      best_ = x;
      sent_ = now - (manual_ ? 108u : interval_);
    }
    if ((target_ - x) * direction_ <= 0.049f)
      return stop();
    if ((x - best_) * direction_ > 0) {
      progress_ = now;
      best_ = x;
    } else if ((x - best_) * direction_ < -0.05f) {
      return stop();
    }
    return 0;
  }

  // Check before draining queued data as well as before sending. A delayed
  // loop must not revive an expired move with buffered samples or key repeats.
  uint8_t expire(uint32_t now) {
    if (!active())
      return 0;
    if (now - started_ >= 30000 || (manual_ && now - last_key_ >= 500))
      return stop();
    if (phase_ == Phase::LOCK_HOLD)
      return now - started_ >= 6000 ? stop() : 0;
    if (phase_ == Phase::MOVING)
      return now - sample_ >= 1000 || now - progress_ >= 2000 ? stop() : 0;
    return now - started_ >= (retried_ ? 2150u : 1500u) ? stop() : 0;
  }

  uint8_t tick(uint32_t now) {
    if (expire(now))
      return RELEASE;
    const auto elapsed = now - started_;
    // Give the controller one chance to answer before releasing the enable
    // line. Do not drive low against a second handset sharing the line.
    if (waiting() && !manual_ && retry_enabled_ && !confirmed_) {
      if (!retried_ && elapsed >= 500 && elapsed < 750) {
        recovering_ = retried_ = true;
        sent_ = now;
        return 0;
      }
      if (recovering_) {
        if (now - sent_ < 150)
          return 0;
        recovering_ = false;
        sent_ = now;
        return RELEASE;
      }
    }
    if (phase_ == Phase::LOCK_WAIT && confirmed_ &&
        now - confirmed_at_ >= 200 && now - sample_ < 1000) {
      phase_ = Phase::LOCK_HOLD;
      started_ = sent_ = now;
      return 6; // M
    }
    if (phase_ == Phase::LOCK_HOLD && now - sent_ >= 108) {
      sent_ = now;
      return 6;
    }
    // Height can arrive before the controller accepts a memory command.
    const bool ready = !idle_release_ || now - enabled_at_ >= 1250;
    if (phase_ == Phase::PRESET &&
        (keypad_preset_ ? elapsed >= 200
                        : ready && confirmed_ && now - confirmed_at_ >= 200 &&
                              now - sample_ < 1000)) {
      phase_ = Phase::IDLE;
      polling_ = !keypad_preset_;
      started_ = sent_ = now;
      return preset_;
    }
    // Retry wake only before driving. A neutral frame during a direction
    // hold would release the motor. Never replay a memory command.
    if (waiting() && !manual_ && !confirmed_ && now - sent_ >= 500) {
      sent_ = now;
      return RELEASE;
    }
    if (polling_) {
      if (elapsed >= 25000)
        polling_ = false;
      else if (now - sent_ >= 1000) {
        sent_ = now;
        return RELEASE;
      }
    }
    if (phase_ != Phase::MOVING || now - sent_ < (manual_ ? 108u : interval_))
      return 0;
    sent_ = now;
    return direction_ > 0 ? 1 : 2;
  }

  const char *status(uint32_t now) const {
    if (waiting())
      return "waiting";
    // Preset feedback arrives about once per second, with UART jitter.
    if (observed_ && now - changed_ < (polling_ ? 1500u : 800u))
      return observed_ > 0 ? "up" : "down";
    if (phase_ == Phase::MOVING)
      return "starting";
    return in_range(position_) ? "idle" : "unknown";
  }

private:
  Phase phase_{Phase::IDLE};
  float low_{0}, high_{0}, target_{0}, position_{NAN}, best_{0};
  uint32_t started_{0}, sample_{0}, changed_{0}, progress_{0}, sent_{0},
      last_key_{0};
  int direction_{0}, observed_{0};
  uint8_t key_{0}, preset_{0};
  uint32_t enabled_at_{0}, confirmed_at_{0}, interval_{108};
  bool idle_release_{false};
  bool retry_enabled_{false}, recovering_{false}, retried_{false},
      confirmed_{false};
  bool manual_{false}, keypad_preset_{false}, polling_{false};
};
} // namespace esphome::loctekmotion_desk

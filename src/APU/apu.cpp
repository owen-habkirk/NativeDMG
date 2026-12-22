#include "apu.h"

namespace gb {

namespace {

constexpr std::uint8_t kDutyTable[4] = {0x01, 0x81, 0x87, 0x7E};  // bit i = duty step i

// Readback OR-masks for FF10-FF26 (unused bits read as 1).
constexpr std::uint8_t kReadMask[0x17] = {
    0x80, 0x3F, 0x00, 0xFF, 0xBF,  // NR10-NR14
    0xFF, 0x3F, 0x00, 0xFF, 0xBF,  // FF15, NR21-NR24
    0x7F, 0xFF, 0x9F, 0xFF, 0xBF,  // NR30-NR34
    0xFF, 0xFF, 0x00, 0x00, 0xBF,  // FF1F, NR41-NR44
    0x00, 0x00, 0x70,              // NR50-NR52
};

int noise_period(std::uint8_t nr43) {
  const int r = nr43 & 7;
  const int divisor = r == 0 ? 8 : r * 16;
  return divisor << (nr43 >> 4);
}

}  // namespace

Apu::Apu() = default;

void Apu::power_off() {
  const int p1_length = p1_.length;
  const int p2_length = p2_.length;
  const int wave_length = wave_length_;
  const int noise_length = noise_length_;
  p1_ = Pulse{};
  p2_ = Pulse{};
  p1_.length = p1_length;
  p2_.length = p2_length;
  nr10_ = 0;
  sweep_shadow_ = 0;
  sweep_timer_ = 0;
  sweep_enabled_ = false;
  sweep_negate_used_ = false;
  wave_dac_ = false;
  nr32_ = 0;
  wave_freq_ = 0;
  wave_timer_ = 0;
  wave_length_enable_ = false;
  wave_enabled_ = false;
  wave_ram_access_window_ = false;
  wave_length_ = wave_length;
  wave_pos_ = 0;
  wave_sample_ = 0;
  nr42_ = 0;
  nr43_ = 0;
  noise_length_enable_ = false;
  noise_enabled_ = false;
  noise_length_ = noise_length;
  noise_volume_ = 0;
  noise_env_timer_ = 0;
  noise_timer_ = 0;
  lfsr_ = 0x7FFF;
  nr50_ = 0;
  nr51_ = 0;
  regs_.fill(0);
}

void Apu::clock_length() {
  auto clock_one = [](bool enable, int& length, bool& enabled) {
    if (enable && length > 0 && --length == 0) enabled = false;
  };
  clock_one(p1_.length_enable, p1_.length, p1_.enabled);
  clock_one(p2_.length_enable, p2_.length, p2_.enabled);
  clock_one(wave_length_enable_, wave_length_, wave_enabled_);
  clock_one(noise_length_enable_, noise_length_, noise_enabled_);
}

void Apu::set_length_enable(
    bool& length_enable,
    bool enable,
    int& length,
    bool& channel_enabled) {
  const bool next_step_clocks_length = (fs_step_ & 1) == 0;
  if (!length_enable && enable && !next_step_clocks_length && length > 0) {
    if (--length == 0) channel_enabled = false;
  }
  length_enable = enable;
}

void Apu::clock_envelope_one(Pulse& p) {
  const int period = p.nr2 & 7;
  if (period == 0) return;
  if (--p.env_timer <= 0) {
    p.env_timer = period;
    if ((p.nr2 & 8) && p.volume < 15) ++p.volume;
    if (!(p.nr2 & 8) && p.volume > 0) --p.volume;
  }
}

void Apu::clock_envelopes() {
  clock_envelope_one(p1_);
  clock_envelope_one(p2_);
  const int period = nr42_ & 7;
  if (period != 0 && --noise_env_timer_ <= 0) {
    noise_env_timer_ = period;
    if ((nr42_ & 8) && noise_volume_ < 15) ++noise_volume_;
    if (!(nr42_ & 8) && noise_volume_ > 0) --noise_volume_;
  }
}

int Apu::sweep_calc() {
  const int shift = nr10_ & 7;
  int delta = sweep_shadow_ >> shift;
  int next;
  if (nr10_ & 8) {
    sweep_negate_used_ = true;
    next = sweep_shadow_ - delta;
  } else {
    next = sweep_shadow_ + delta;
  }
  if (next > 2047) p1_.enabled = false;
  return next;
}

void Apu::clock_sweep() {
  if (!sweep_enabled_) return;
  if (--sweep_timer_ > 0) return;
  const int period = (nr10_ >> 4) & 7;
  sweep_timer_ = period == 0 ? 8 : period;
  if (period == 0) return;
  const int next = sweep_calc();
  if (next <= 2047 && (nr10_ & 7) != 0) {
    sweep_shadow_ = static_cast<std::uint16_t>(next);
    p1_.freq = static_cast<std::uint16_t>(next);
    sweep_calc();  // second overflow check, result discarded
  }
}

void Apu::step_frame_sequencer() {
  switch (fs_step_) {
    case 0: clock_length(); break;
    case 2: clock_length(); clock_sweep(); break;
    case 4: clock_length(); break;
    case 6: clock_length(); clock_sweep(); break;
    case 7: clock_envelopes(); break;
    default: break;
  }
  fs_step_ = (fs_step_ + 1) & 7;
}

void Apu::trigger_pulse(Pulse& p, bool with_sweep) {
  p.enabled = p.dac_on();
  p.duty_started = true;
  if (p.length == 0) {
    p.length = 64;
    if (p.length_enable && (fs_step_ & 1)) --p.length;
  }
  p.timer = (2048 - p.freq) * 4;
  p.volume = p.nr2 >> 4;
  p.env_timer = p.nr2 & 7;
  if (with_sweep) {
    sweep_shadow_ = p.freq;
    sweep_negate_used_ = false;
    const int period = (nr10_ >> 4) & 7;
    sweep_timer_ = period == 0 ? 8 : period;
    sweep_enabled_ = period != 0 || (nr10_ & 7) != 0;
    if ((nr10_ & 7) != 0) sweep_calc();
  }
}

void Apu::trigger_wave() {
  wave_enabled_ = wave_dac_;
  if (wave_length_ == 0) {
    wave_length_ = 256;
    if (wave_length_enable_ && (fs_step_ & 1)) --wave_length_;
  }
  wave_timer_ = (2048 - wave_freq_) * 2;
  wave_pos_ = 0;
  wave_sample_ = wave_ram_[0] >> 4;
}

void Apu::trigger_noise() {
  noise_enabled_ = (nr42_ & 0xF8) != 0;
  if (noise_length_ == 0) {
    noise_length_ = 64;
    if (noise_length_enable_ && (fs_step_ & 1)) --noise_length_;
  }
  noise_timer_ = noise_period(nr43_);
  noise_volume_ = nr42_ >> 4;
  noise_env_timer_ = nr42_ & 7;
  lfsr_ = 0x7FFF;
}

std::array<int, 2> Apu::mix_output() const {
  int out[4] = {0, 0, 0, 0};
  if (p1_.dac_on()) {
    const int bit = p1_.enabled && !p1_.first_duty_step
        ? (kDutyTable[p1_.nr1 >> 6] >> p1_.duty_pos) & 1
        : 0;
    out[0] = 15 - (bit ? p1_.volume : 0) * 2;
  }
  if (p2_.dac_on()) {
    const int bit = p2_.enabled && !p2_.first_duty_step
        ? (kDutyTable[p2_.nr1 >> 6] >> p2_.duty_pos) & 1
        : 0;
    out[1] = 15 - (bit ? p2_.volume : 0) * 2;
  }
  if (wave_dac_) {
    static constexpr int kShift[4] = {4, 0, 1, 2};
    const int sample = wave_enabled_
        ? wave_sample_ >> kShift[(nr32_ >> 5) & 3]
        : 0;
    out[2] = 15 - sample * 2;
  }
  if ((nr42_ & 0xF8) != 0) {
    const int bit = noise_enabled_ ? (~lfsr_ & 1) : 0;
    out[3] = 15 - (bit ? noise_volume_ : 0) * 2;
  }

  int left = 0, right = 0;
  for (int ch = 0; ch < 4; ++ch) {
    if (nr51_ & (0x10 << ch)) left += out[ch];
    if (nr51_ & (0x01 << ch)) right += out[ch];
  }
  left *= ((nr50_ >> 4) & 7) + 1;
  right *= (nr50_ & 7) + 1;

  return {left, right};
}

void Apu::emit_sample(double left, double right) {
  // ~30Hz high-pass at 48kHz (charge factor exp(-2*pi*30/48000)).
  constexpr double kCharge = 0.9961;
  const double l_in = left * 24.0;
  const double r_in = right * 24.0;
  const double l_out = l_in - cap_left_;
  const double r_out = r_in - cap_right_;
  cap_left_ = l_in - l_out * kCharge;
  cap_right_ = r_in - r_out * kCharge;
  const auto clamp = [](double v) {
    if (v > 32767.0) return std::int16_t{32767};
    if (v < -32768.0) return std::int16_t{-32768};
    return static_cast<std::int16_t>(v);
  };
  samples_.push_back(clamp(l_out));
  samples_.push_back(clamp(r_out));
  if (samples_.size() > kSampleRate * 4)  // ~1s undrained: keep the tail
    samples_.erase(samples_.begin(), samples_.begin() + kSampleRate * 2);
}

void Apu::tick(int tcycles) {
  for (int i = 0; i < tcycles; ++i) {
    wave_ram_access_window_ = false;
    if (power_) {
      if (p1_.duty_started && --p1_.timer <= 0) {
        p1_.timer += (2048 - p1_.freq) * 4;
        p1_.first_duty_step = false;
        p1_.duty_pos = (p1_.duty_pos + 1) & 7;
      }
      if (p2_.duty_started && --p2_.timer <= 0) {
        p2_.timer += (2048 - p2_.freq) * 4;
        p2_.first_duty_step = false;
        p2_.duty_pos = (p2_.duty_pos + 1) & 7;
      }
      if (wave_enabled_ && --wave_timer_ <= 0) {
        wave_timer_ += (2048 - wave_freq_) * 2;
        wave_pos_ = (wave_pos_ + 1) & 31;
        const std::uint8_t byte = wave_ram_[wave_pos_ >> 1];
        wave_sample_ = (wave_pos_ & 1) ? (byte & 0x0F) : (byte >> 4);
        wave_ram_access_window_ = true;
      }
      if (noise_enabled_ && (nr43_ >> 4) < 14 && --noise_timer_ <= 0) {
        noise_timer_ += noise_period(nr43_);
        const std::uint16_t bit = (lfsr_ ^ (lfsr_ >> 1)) & 1;
        lfsr_ = static_cast<std::uint16_t>((lfsr_ >> 1) | (bit << 14));
        if (nr43_ & 8)
          lfsr_ = static_cast<std::uint16_t>((lfsr_ & ~0x40) | (bit << 6));
      }
    }
    const auto mixed = mix_output();
    sample_sum_left_ += mixed[0];
    sample_sum_right_ += mixed[1];
    ++sample_ticks_;
    sample_acc_ += kSampleRate;
    if (sample_acc_ >= kClockRate) {
      sample_acc_ -= kClockRate;
      const double left =
          static_cast<double>(sample_sum_left_) / sample_ticks_;
      const double right =
          static_cast<double>(sample_sum_right_) / sample_ticks_;
      emit_sample(left, right);
      sample_sum_left_ = 0;
      sample_sum_right_ = 0;
      sample_ticks_ = 0;
    }
  }
}

std::vector<std::int16_t> Apu::take_samples() {
  std::vector<std::int16_t> out;
  out.swap(samples_);
  return out;
}

std::uint8_t Apu::read(std::uint16_t addr) const {
  if (addr >= 0xFF30 && addr <= 0xFF3F) {
    if (wave_enabled_ && !wave_ram_access_window_) return 0xFF;
    return wave_ram_[addr - 0xFF30];
  }
  if (addr == 0xFF26) {
    std::uint8_t v = 0x70;
    if (power_) v |= 0x80;
    if (p1_.enabled) v |= 0x01;
    if (p2_.enabled) v |= 0x02;
    if (wave_enabled_) v |= 0x04;
    if (noise_enabled_) v |= 0x08;
    return v;
  }
  if (addr >= 0xFF10 && addr <= 0xFF25)
    return regs_[addr - 0xFF10] | kReadMask[addr - 0xFF10];
  return 0xFF;  // FF27-FF2F
}

void Apu::write(std::uint16_t addr, std::uint8_t value) {
  if (addr >= 0xFF30 && addr <= 0xFF3F) {
    if (wave_enabled_ && !wave_ram_access_window_) return;
    wave_ram_[addr - 0xFF30] = value;
    return;
  }
  if (addr == 0xFF26) {
    const bool on = value & 0x80;
    if (power_ && !on) power_off();
    if (!power_ && on) wave_sample_ = 0;
    power_ = on;
    return;
  }
  if (!power_ || addr < 0xFF10 || addr > 0xFF25) return;
  regs_[addr - 0xFF10] = value;

  switch (addr) {
    case 0xFF10:
      if ((nr10_ & 8) && !(value & 8) && sweep_negate_used_) {
        p1_.enabled = false;
      }
      nr10_ = value;
      break;
    case 0xFF11:
      p1_.nr1 = value;
      p1_.length = 64 - (value & 0x3F);
      break;
    case 0xFF12:
      p1_.nr2 = value;
      if (!p1_.dac_on()) p1_.enabled = false;
      break;
    case 0xFF13:
      p1_.freq = static_cast<std::uint16_t>((p1_.freq & 0x700) | value);
      break;
    case 0xFF14:
      p1_.freq = static_cast<std::uint16_t>((p1_.freq & 0xFF) | ((value & 7) << 8));
      set_length_enable(
          p1_.length_enable, value & 0x40, p1_.length, p1_.enabled);
      if (value & 0x80) trigger_pulse(p1_, true);
      break;
    case 0xFF16:
      p2_.nr1 = value;
      p2_.length = 64 - (value & 0x3F);
      break;
    case 0xFF17:
      p2_.nr2 = value;
      if (!p2_.dac_on()) p2_.enabled = false;
      break;
    case 0xFF18:
      p2_.freq = static_cast<std::uint16_t>((p2_.freq & 0x700) | value);
      break;
    case 0xFF19:
      p2_.freq = static_cast<std::uint16_t>((p2_.freq & 0xFF) | ((value & 7) << 8));
      set_length_enable(
          p2_.length_enable, value & 0x40, p2_.length, p2_.enabled);
      if (value & 0x80) trigger_pulse(p2_, false);
      break;
    case 0xFF1A:
      wave_dac_ = value & 0x80;
      if (!wave_dac_) wave_enabled_ = false;
      break;
    case 0xFF1B:
      wave_length_ = 256 - value;
      break;
    case 0xFF1C:
      nr32_ = value;
      break;
    case 0xFF1D:
      wave_freq_ = static_cast<std::uint16_t>((wave_freq_ & 0x700) | value);
      break;
    case 0xFF1E:
      wave_freq_ = static_cast<std::uint16_t>((wave_freq_ & 0xFF) | ((value & 7) << 8));
      set_length_enable(
          wave_length_enable_, value & 0x40, wave_length_, wave_enabled_);
      if (value & 0x80) trigger_wave();
      break;
    case 0xFF20:
      noise_length_ = 64 - (value & 0x3F);
      break;
    case 0xFF21:
      nr42_ = value;
      if ((nr42_ & 0xF8) == 0) noise_enabled_ = false;
      break;
    case 0xFF22:
      nr43_ = value;
      break;
    case 0xFF23:
      set_length_enable(
          noise_length_enable_, value & 0x40, noise_length_, noise_enabled_);
      if (value & 0x80) trigger_noise();
      break;
    case 0xFF24:
      nr50_ = value;
      break;
    case 0xFF25:
      nr51_ = value;
      break;
    default:
      break;
  }
}

}  // namespace gb

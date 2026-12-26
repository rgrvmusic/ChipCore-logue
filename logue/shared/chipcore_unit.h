/*
 * Shared drumlogue wrapper for ChipCore.
 *
 * Individual units define CHIPCORE_FIXED_CHIP (0..10) and expose 24 rows:
 *   NOTE, LANE, SHAPE, STACK, VOLUME, LEVEL, NOISE RATE, DECAY,
 *   STEP 1..4, LENGTH, TICKS, CLOCK, RUN, CHIP A..H
 * The unified unit leaves CHIPCORE_FIXED_CHIP undefined and swaps STACK for
 * CHIP (all 11 chips), keeping 24 rows:
 *   NOTE, CHIP, LANE, SHAPE, VOLUME, LEVEL, NOISE RATE, DECAY,
 *   STEP 1..4, LENGTH, TICKS, CLOCK, RUN, CHIP A..H
 *
 * NOTE is the pitch used by drumlogue sequencer gates; MIDI keys play their
 * own note. Parameter changes, presets and note events are applied on the
 * render thread, where ChipCore's Instrument lives.
 */
#pragma once

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "unit.h"
#include "chipcore_compat.h"
#include "../../core/instrument.h"

namespace chipcore_logue {

enum EventType : uint8_t {
  kNoteOn = 0,
  kNoteOff,
  kGateOn,
  kGateOff,
  kAllOff,
  kBend
};

struct Event {
  EventType type;
  uint8_t note;
  uint8_t velocity;
  uint16_t value;
};

class EventQueue {
 public:
  static const unsigned kSize = 64;

  EventQueue() : write_(0), read_(0) {}

  void push(EventType type, uint8_t note = 0, uint8_t velocity = 0,
            uint16_t value = 0) {
    const uint8_t w = write_.load(std::memory_order_relaxed);
    const uint8_t next = (uint8_t)((w + 1) % kSize);
    if (next == read_.load(std::memory_order_acquire))
      return;
    events_[w].type = type;
    events_[w].note = note;
    events_[w].velocity = velocity;
    events_[w].value = value;
    write_.store(next, std::memory_order_release);
  }

  bool pop(Event& out) {
    const uint8_t r = read_.load(std::memory_order_relaxed);
    if (r == write_.load(std::memory_order_acquire))
      return false;
    out = events_[r];
    read_.store((uint8_t)((r + 1) % kSize), std::memory_order_release);
    return true;
  }

  void clear() {
    read_.store(write_.load(std::memory_order_acquire),
                std::memory_order_release);
  }

 private:
  Event events_[kSize];
  std::atomic<uint8_t> write_;
  std::atomic<uint8_t> read_;
};

}  // namespace chipcore_logue

#if defined(CHIPCORE_FIXED_CHIP)
static const int kChipCoreFixedChip = CHIPCORE_FIXED_CHIP;
#else
static const int kChipCoreFixedChip = -1;
#endif

enum {
#if defined(CHIPCORE_FIXED_CHIP)
  PARAM_NOTE = 0,
  PARAM_LANE,
  PARAM_SHAPE,
  PARAM_STACK,
  PARAM_VOLUME,
  PARAM_LEVEL,
  PARAM_NOISE,
  PARAM_DECAY,
  PARAM_CHIP_A,
  PARAM_CHIP_B,
  PARAM_CHIP_C,
  PARAM_CHIP_D,
  PARAM_CHIP_E,
  PARAM_CHIP_F,
  PARAM_CHIP_G,
  PARAM_CHIP_H,
#else
  PARAM_NOTE = 0,
  PARAM_CHIP,
  PARAM_LANE,
  PARAM_SHAPE,
  PARAM_VOLUME,
  PARAM_LEVEL,
  PARAM_NOISE,
  PARAM_DECAY,
  PARAM_CHIP_A,
  PARAM_CHIP_B,
  PARAM_CHIP_C,
  PARAM_CHIP_D,
  PARAM_CHIP_E,
  PARAM_CHIP_F,
  PARAM_CHIP_G,
  PARAM_CHIP_H,
#endif
  PARAM_COUNT
};

#if defined(CHIPCORE_FIXED_CHIP)
static const int8_t kRowToIndex[PARAM_COUNT] = {
    -1,
    (int8_t)chipcore::Lane,
    (int8_t)chipcore::Shape,
    (int8_t)chipcore::Stack,
    (int8_t)chipcore::Volume,
    (int8_t)chipcore::Level,
    (int8_t)chipcore::Noise,
    (int8_t)chipcore::Decay,
    (int8_t)chipcore::ChipA,
    (int8_t)chipcore::ChipB,
    (int8_t)chipcore::ChipC,
    (int8_t)chipcore::ChipD,
    (int8_t)chipcore::ChipE,
    (int8_t)chipcore::ChipF,
    (int8_t)chipcore::ChipG,
    (int8_t)chipcore::ChipH};
#else
static const int8_t kRowToIndex[PARAM_COUNT] = {
    -1,
    (int8_t)chipcore::Chip,
    (int8_t)chipcore::Lane,
    (int8_t)chipcore::Shape,
    (int8_t)chipcore::Volume,
    (int8_t)chipcore::Level,
    (int8_t)chipcore::Noise,
    (int8_t)chipcore::Decay,
    (int8_t)chipcore::ChipA,
    (int8_t)chipcore::ChipB,
    (int8_t)chipcore::ChipC,
    (int8_t)chipcore::ChipD,
    (int8_t)chipcore::ChipE,
    (int8_t)chipcore::ChipF,
    (int8_t)chipcore::ChipG,
    (int8_t)chipcore::ChipH};
#endif

static inline int programForPreset(int idx) {
  if (idx < 0)
    return -1;
#if defined(CHIPCORE_FIXED_CHIP)
  int n = 0;
  for (int i = 0; i < chipcore::kProgramCount; ++i) {
    if ((int)chipcore::programs[i].values[chipcore::Chip] ==
        kChipCoreFixedChip) {
      if (n == idx)
        return i;
      ++n;
    }
  }
  return -1;
#else
  return idx < chipcore::kProgramCount ? idx : -1;
#endif
}

class ChipCoreUnit {
 public:
  ChipCoreUnit()
      : current_preset_(0),
        pending_preset_(-1),
        tempo_fixed_(120u << 16),
        last_tempo_(120u << 16),
        reset_request_(false),
        gate_note_(-1),
        note_on_handled_(false) {
    for (int i = 0; i < PARAM_COUNT; ++i) {
      values_[i].store(0, std::memory_order_relaxed);
      applied_[i] = 0;
    }
  }

  inline int8_t Init(const unit_runtime_desc_t* desc) {
    if (!desc)
      return k_unit_err_undef;
    if (desc->samplerate != 48000)
      return k_unit_err_samplerate;
    if (desc->output_channels != 2)
      return k_unit_err_geometry;

    inst_.prepare((double)desc->samplerate);
    if (kChipCoreFixedChip >= 0)
      inst_.setParam(chipcore::Chip, (float)kChipCoreFixedChip);

    for (int i = 0; i < PARAM_COUNT; ++i) {
      const int32_t v = (int32_t)unit_header.params[i].init;
      values_[i].store(v, std::memory_order_relaxed);
      applied_[i] = v;
      const int idx = kRowToIndex[i];
      if (idx >= 0)
        inst_.setParam(idx, (float)v);
    }

    /* Apply the hidden parameters of preset 0; exposed rows follow header init. */
    const int prog0 = programForPreset(0);
    if (prog0 >= 0) {
      for (int j = 0; j < chipcore::kParamCount; ++j)
        inst_.setParam(j, chipcore::programs[prog0].values[j]);
      if (kChipCoreFixedChip >= 0)
        inst_.setParam(chipcore::Chip, (float)kChipCoreFixedChip);
      for (int i = 0; i < PARAM_COUNT; ++i) {
        const int idx = kRowToIndex[i];
        if (idx >= 0)
          inst_.setParam(idx, (float)values_[i].load(std::memory_order_relaxed));
      }
    }
    current_preset_ = 0;
    pending_preset_.store(-1, std::memory_order_relaxed);
    reset_request_.store(false, std::memory_order_relaxed);
    gate_note_ = -1;
    note_on_handled_ = false;
    events_.clear();
    return k_unit_err_none;
  }

  inline void Teardown() {}

  inline void Reset() {
    events_.clear();
    reset_request_.store(true, std::memory_order_release);
  }

  inline void Resume() {}
  inline void Suspend() {}

  fast_inline void Render(float* out, size_t frames) {
    applyControl();
    drainEvents();

    size_t done = 0;
    while (done < frames) {
      int n = (int)(frames - done);
      if (n > kChunk)
        n = kChunk;
      inst_.render(left_, right_, n);
      for (int i = 0; i < n; ++i) {
        out[(done + (size_t)i) * 2] = left_[i];
        out[(done + (size_t)i) * 2 + 1] = right_[i];
      }
      done += (size_t)n;
    }
  }

  inline void setParameter(uint8_t index, int32_t value) {
    if (index >= PARAM_COUNT)
      return;
    const unit_param_t& d = unit_header.params[index];
    if (value < d.min)
      value = d.min;
    if (value > d.max)
      value = d.max;
    values_[index].store(value, std::memory_order_relaxed);
  }

  inline int32_t getParameterValue(uint8_t index) const {
    if (index >= PARAM_COUNT)
      return 0;
    return values_[index].load(std::memory_order_relaxed);
  }

  inline const char* getParameterStrValue(uint8_t index, int32_t value) const {
    switch (index) {
#if !defined(CHIPCORE_FIXED_CHIP)
      case PARAM_CHIP:
        if (value >= 0 && value < chipcore::kChipCount)
          return chipcore::chips[value];
        return nullptr;
#else
      case PARAM_STACK:
        if (value >= 0 && value < 2)
          return chipcore::stacks[value];
        return nullptr;
#endif
      case PARAM_LANE:
        if (value >= 0 && value < 3)
          return chipcore::lanes[value];
        return nullptr;
      case PARAM_CHIP_A:
      case PARAM_CHIP_B:
      case PARAM_CHIP_C:
      case PARAM_CHIP_D:
      case PARAM_CHIP_E:
      case PARAM_CHIP_F:
      case PARAM_CHIP_G:
      case PARAM_CHIP_H: {
        const int slot = (int)index - (int)PARAM_CHIP_A;
        if (value < 0)
          value = 0;
        if (value > 15)
          value = 15;
#if defined(CHIPCORE_FIXED_CHIP)
        const int chip = kChipCoreFixedChip;
#else
        const int chip = (int)values_[PARAM_CHIP].load(std::memory_order_relaxed);
#endif
        static char buf[32];
        if (chipcore::macroText(chip, slot, value, buf, sizeof(buf)))
          return buf;
        std::snprintf(buf, sizeof(buf), "%d", (int)value);
        return buf;
      }
      default:
        return nullptr;
    }
  }

  inline const uint8_t* getParameterBmpValue(uint8_t index,
                                             int32_t value) const {
    (void)index;
    (void)value;
    return nullptr;
  }

  inline void NoteOn(uint8_t note, uint8_t velocity) {
    events_.push(chipcore_logue::kNoteOn, note, velocity);
  }
  inline void NoteOff(uint8_t note) {
    events_.push(chipcore_logue::kNoteOff, note, 0);
  }
  inline void GateOn(uint8_t velocity) {
    events_.push(chipcore_logue::kGateOn, 0, velocity);
  }
  inline void GateOff() {
    events_.push(chipcore_logue::kGateOff, 0, 0);
  }
  inline void AllNoteOff() {
    events_.push(chipcore_logue::kAllOff, 0, 0);
  }
  inline void PitchBend(uint16_t bend) {
    events_.push(chipcore_logue::kBend, 0, 0, bend);
  }
  inline void ChannelPressure(uint8_t pressure) { (void)pressure; }
  inline void Aftertouch(uint8_t note, uint8_t aftertouch) {
    (void)note;
    (void)aftertouch;
  }

  inline void SetTempo(uint32_t tempo) {
    tempo_fixed_.store(tempo, std::memory_order_relaxed);
  }

  inline void LoadPreset(uint8_t idx) {
    const int prog = programForPreset((int)idx);
    if (prog < 0)
      return;
    current_preset_ = idx;
    for (int i = 0; i < PARAM_COUNT; ++i) {
      const int mapped = kRowToIndex[i];
      if (mapped >= 0)
        values_[i].store((int32_t)chipcore::programs[prog].values[mapped],
                         std::memory_order_relaxed);
    }
    pending_preset_.store(prog, std::memory_order_release);
  }

  inline uint8_t getPresetIndex() const { return current_preset_; }

  static inline const char* getPresetName(uint8_t idx) {
    const int prog = programForPreset((int)idx);
    return prog >= 0 ? chipcore::programs[prog].name : nullptr;
  }

 private:
  static const int kChunk = 256;

  inline void applyControl() {
    if (reset_request_.exchange(false, std::memory_order_acq_rel)) {
      inst_.reset();
      if (kChipCoreFixedChip >= 0)
        inst_.setParam(chipcore::Chip, (float)kChipCoreFixedChip);
    }

    const uint32_t tf = tempo_fixed_.load(std::memory_order_relaxed);
    if (tf != last_tempo_) {
      last_tempo_ = tf;
      const double bpm = (double)(tf >> 16) + (double)(tf & 0xffffu) / 65536.0;
      inst_.tempo(bpm);
    }

    const int prog = pending_preset_.exchange(-1, std::memory_order_acq_rel);
    if (prog >= 0) {
      for (int j = 0; j < chipcore::kParamCount; ++j)
        inst_.setParam(j, chipcore::programs[prog].values[j]);
      if (kChipCoreFixedChip >= 0)
        inst_.setParam(chipcore::Chip, (float)kChipCoreFixedChip);
      for (int i = 0; i < PARAM_COUNT; ++i) {
        const int idx = kRowToIndex[i];
        if (idx >= 0)
          applied_[i] = (int32_t)chipcore::programs[prog].values[idx];
        else
          applied_[i] = values_[i].load(std::memory_order_relaxed);
      }
    }

    for (int i = 0; i < PARAM_COUNT; ++i) {
      const int32_t v = values_[i].load(std::memory_order_relaxed);
      if (v != applied_[i]) {
        const int idx = kRowToIndex[i];
        if (idx >= 0)
          inst_.setParam(idx, (float)v);
        applied_[i] = v;
      }
    }
  }

  inline void drainEvents() {
    chipcore_logue::Event e;
    while (events_.pop(e)) {
      switch (e.type) {
        case chipcore_logue::kNoteOn:
          gate_note_ = e.note;
          note_on_handled_ = true;
          inst_.noteOn(e.note, e.velocity ? e.velocity : 1);
          break;
        case chipcore_logue::kNoteOff:
          note_on_handled_ = false;
          gate_note_ = -1;
          inst_.noteOff(e.note);
          break;
        case chipcore_logue::kGateOn:
          if (note_on_handled_)
            break;
          gate_note_ = values_[PARAM_NOTE].load(std::memory_order_relaxed);
          inst_.noteOn((int)gate_note_, e.velocity ? e.velocity : 1);
          break;
        case chipcore_logue::kGateOff:
          note_on_handled_ = false;
          if (gate_note_ >= 0) {
            inst_.noteOff((int)gate_note_);
            gate_note_ = -1;
          }
          break;
        case chipcore_logue::kAllOff:
          inst_.reset();
          if (kChipCoreFixedChip >= 0)
            inst_.setParam(chipcore::Chip, (float)kChipCoreFixedChip);
          gate_note_ = -1;
          note_on_handled_ = false;
          break;
        case chipcore_logue::kBend:
          inst_.bendWheel(((float)e.value - 8192.0f) / 8192.0f);
          break;
      }
    }
  }

  chipcore::Instrument inst_;
  std::atomic<int32_t> values_[PARAM_COUNT];
  int32_t applied_[PARAM_COUNT];
  uint8_t current_preset_;
  std::atomic<int> pending_preset_;
  std::atomic<uint32_t> tempo_fixed_;
  uint32_t last_tempo_;
  std::atomic<bool> reset_request_;
  int32_t gate_note_;
  bool note_on_handled_;
  chipcore_logue::EventQueue events_;
  float left_[kChunk];
  float right_[kChunk];
};

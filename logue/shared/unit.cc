/**
 * ChipCore - Drumlogue unit interface.
 * Shared by the unified and fixed-chip unit directories.
 */

#include <cstddef>
#include <cstdint>

#include "unit.h"
#include "chipcore_unit.h"

static ChipCoreUnit s_unit;

__unit_callback int8_t unit_init(const unit_runtime_desc_t* desc) {
  if (!desc)
    return k_unit_err_undef;
  if (desc->target != unit_header.target)
    return k_unit_err_target;
  if (!UNIT_API_IS_COMPAT(desc->api))
    return k_unit_err_api_version;
  return s_unit.Init(desc);
}

__unit_callback void unit_teardown() { s_unit.Teardown(); }
__unit_callback void unit_reset() { s_unit.Reset(); }
__unit_callback void unit_resume() { s_unit.Resume(); }
__unit_callback void unit_suspend() { s_unit.Suspend(); }

__unit_callback void unit_render(const float* in, float* out, uint32_t frames) {
  (void)in;
  s_unit.Render(out, (size_t)frames);
}

__unit_callback void unit_set_param_value(uint8_t id, int32_t value) {
  s_unit.setParameter(id, value);
}

__unit_callback int32_t unit_get_param_value(uint8_t id) {
  return s_unit.getParameterValue(id);
}

__unit_callback const char* unit_get_param_str_value(uint8_t id, int32_t value) {
  return s_unit.getParameterStrValue(id, value);
}

__unit_callback const uint8_t* unit_get_param_bmp_value(uint8_t id, int32_t value) {
  return s_unit.getParameterBmpValue(id, value);
}

__unit_callback void unit_set_tempo(uint32_t tempo) {
  s_unit.SetTempo(tempo);
}

__unit_callback void unit_note_on(uint8_t note, uint8_t velocity) {
  s_unit.NoteOn(note, velocity);
}

__unit_callback void unit_note_off(uint8_t note) {
  s_unit.NoteOff(note);
}

__unit_callback void unit_gate_on(uint8_t velocity) {
  s_unit.GateOn(velocity);
}

__unit_callback void unit_gate_off() {
  s_unit.GateOff();
}

__unit_callback void unit_all_note_off() {
  s_unit.AllNoteOff();
}

__unit_callback void unit_pitch_bend(uint16_t bend) {
  s_unit.PitchBend(bend);
}

__unit_callback void unit_channel_pressure(uint8_t pressure) {
  s_unit.ChannelPressure(pressure);
}

__unit_callback void unit_aftertouch(uint8_t note, uint8_t aftertouch) {
  s_unit.Aftertouch(note, aftertouch);
}

__unit_callback void unit_load_preset(uint8_t idx) {
  s_unit.LoadPreset(idx);
}

__unit_callback uint8_t unit_get_preset_index() {
  return s_unit.getPresetIndex();
}

__unit_callback const char* unit_get_preset_name(uint8_t idx) {
  return ChipCoreUnit::getPresetName(idx);
}

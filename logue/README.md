# ChipCore drumlogue units

Drumlogue synth units for the ChipCore engine. There is one unified unit and
one fixed-chip unit for each of the 11 chips.

All units have 16 parameters and use Drumlogue presets. `NOTE` is the pitch for
Drumlogue sequencer gates. MIDI keys use their own note. The step and tracker
rows (Step 1..4, Length, Ticks, Clock, Run) are not exposed because the
Drumlogue has no active-step feedback. Presets still set their values.

## Units

| Directory | Output | Chips | Presets |
|---|---|---|---|
| `units/unified` | `bin/chipcore.drmlgunit` | all 11, selected with `CHIP` | all 64 factory programs |
| `units/2a03` | `bin/chipcore_2a03.drmlgunit` | 2A03 NTSC | 2A03 programs |
| `units/2a07` | `bin/chipcore_2a07.drmlgunit` | 2A07 PAL | 2A07 programs |
| `units/dmg` | `bin/chipcore_dmg.drmlgunit` | Pocket DMG | DMG programs |
| `units/cgb` | `bin/chipcore_cgb.drmlgunit` | Pocket CGB | CGB programs |
| `units/ay8910` | `bin/chipcore_ay8910.drmlgunit` | 3-8910 | 3-8910 programs |
| `units/sn76489` | `bin/chipcore_sn76489.drmlgunit` | 76489 | 76489 programs |
| `units/keygen` | `bin/chipcore_keygen.drmlgunit` | Keygen | Keygen programs |
| `units/fm2612` | `bin/chipcore_fm2612.drmlgunit` | 2612 FM | 2612 FM programs |
| `units/sid6581` | `bin/chipcore_sid6581.drmlgunit` | 6581 | 6581 programs |
| `units/beeper` | `bin/chipcore_beeper.drmlgunit` | Beeper | Beeper programs |
| `units/block25` | `bin/chipcore_block25.drmlgunit` | Block 25 | Block 25 programs |

Unified unit parameters:

```
NOTE, CHIP, LANE, SHAPE, VOLUME, LEVEL, NOISE RATE, DECAY, CHIP A..H
```

Fixed-chip unit parameters:

```
NOTE, LANE, SHAPE, STACK, VOLUME, LEVEL, NOISE RATE, DECAY, CHIP A..H
```

`CHIP A` to `CHIP H` show the register names and values from
`core/chip_controls.h`. FX, BENT, macro lanes, arp mode and order, vibrato,
mono and glide are not on the panel. Factory presets set them.

## Build

```bash
./logue/build.sh
```

The script regenerates the unit directories with `logue/tools/gen_units.py`,
then builds every unit in the logue SDK drumlogue container. It writes the
`.drmlgunit` files to `bin/`.

## Source layout

- `logue/shared/chipcore_unit.h`: shared wrapper, note queue, parameter
  mapping and preset handling.
- `logue/shared/unit.cc`: Drumlogue callback entry points.
- `logue/shared/chipcore_compat.h`: `std::clamp` shim for GCC 6.5.
- `logue/units/<unit>/header.c`, `config.mk`, `Makefile`: generated unit files.
- `logue/tools/gen_units.py`: generates the unit directories and headers.

## GCC 6.5 compatibility

The logue SDK uses GCC 6.5. The core headers do not use C++17 features that
this compiler lacks: `inline constexpr` is `static constexpr`, `std::array`
helpers and program tables are not constexpr, constant `if constexpr` is a
plain `if`, and `std::clamp` uses the shim in
`logue/shared/chipcore_compat.h`.

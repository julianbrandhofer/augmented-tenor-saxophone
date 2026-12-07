# Augmented Tenor Saxophone

**A tenor saxophone extended with a loudspeaker in the bell, two microphones and a motion-sensing MIDI controller at the thumb hook.**

<p align="center"><img src="images/sax_lower_half.jpg" width="320" alt="Tenor saxophone with a loudspeaker in the bell and a gooseneck microphone"> <img src="images/sensor_wide.jpg" width="320" alt="MIDI controller on a brass plate at the thumb hook of the saxophone"></p>

This is the documentation of the augmented tenor saxophone I've developed for my master's thesis in music informatics at the Hochschule für Musik Karlsruhe.
It consists of three different modules (see below) to allow for artistic exploration and reproducibility of actions.  
This repo is meant to show what I built and how it works to give a conceptual understanding of the instrument. It is not a step-by-step guide.

**Contents:** 
[Listen](#listen)
[Overview](#overview)
[Background](#background)
[Hardware](#hardware)
[Firmware](#firmware)
[Max and Ableton files](#max-and-ableton-files)
[Experiments and thesis](#experiments-and-thesis)
[Known limitations](#known-limitations) · [License](#license)

| Folder | Contents |
|---|---|
| [`hardware/`](hardware) | Parts list, schematics, 3D-printed speaker mount |
| [`firmware/`](firmware) | Arduino code for the MIDI controller |
| [`software/`](software) | Max patches, Max for Live devices and Ableton Live sets |
| [`images/`](images) | Photos |
| [`docs/`](docs) | [Video page](https://julianbrandhofer.github.io/augmented-tenor-saxophone/) and video examples |

## Listen

All examples were recorded without post-processing. Everything you hear comes straight out of the instrument.

| All modules | Noise | Reverb | Chords |
|:---:|:---:|:---:|:---:|
| [![Video: all modules](docs/media/all-modules.jpg)](https://julianbrandhofer.github.io/augmented-tenor-saxophone/#all-modules) | [![Video: noise](docs/media/noise.jpg)](https://julianbrandhofer.github.io/augmented-tenor-saxophone/#noise) | [![Video: reverb](docs/media/reverb.jpg)](https://julianbrandhofer.github.io/augmented-tenor-saxophone/#reverb) | [![Video: chords](docs/media/chords.jpg)](https://julianbrandhofer.github.io/augmented-tenor-saxophone/#chords) |

## Overview

| Module | What it does |
|---|---|
| **Loudspeaker in the bell** | Plays electronic sound through the saxophone itself. The instrument vibrates under your hands, and opening or closing keys filters the sound. |
| **Two microphones** | A gooseneck microphone and a contact microphone pick up the instrument. Their position decides how much feedback builds up with the loudspeaker. |
| **MIDI controller at the thumb hook ("ReedMotion")** | Five buttons and an orientation sensor. Hold a button and move the saxophone to control effects without letting go of the instrument. |

None of these modules is new on its own. What makes the instrument unique is how they interact: feedback between microphones and loudspeaker invites open exploration, while the controller makes movements deliberate and repeatable.

## Background

Coming from a background in engineering and electronic music, this artistic project is based on personal conversations and experiences as a performer. Such as conversations about the topic of  *analogue discovery* (the path from trying things out, at random or systematically, to an action you can repeat on the instrument) or personal experiences at concerts with live electronics where I constantly had to switch between saxophone and MIDI controller, while the sound came from loudspeakers far away from me.

That led to three goals:

1. Build an instrument that is the focus of the artistic work, not a tool for one piece.
2. Leave freedom in how it is used: an instrument you encounter rather than control.
3. Judge every change only by whether it makes for a better subjective aesthetic experience.

## Hardware

### Equipment and wiring

![Signal flow between computer, audio interface, power amplifier and the modules on the saxophone](hardware/schematics/signal-flow.png)

| Device | Model | Connects to |
|---|---|---|
| Audio interface | Focusrite Scarlett 2i2 (3rd generation) | Computer (USB) |
| Instrument microphone | Audio-Technica ATM350UL | Interface input |
| Contact microphone | AKG C 411 PP | Interface input |
| Power amplifier | LEPY LP-V3S | Interface output, via Y-cable (stereo mini jack to 2× mono jack) |
| Loudspeaker | SPX-30M | Amplifier, via standard speaker cable |
| MIDI controller | ReedMotion (see below) | Computer (USB-C) |

Both microphones are condensers and need 48 V phantom power from the interface.

> [!WARNING]
> Microphones and loudspeaker sit on the same instrument, so feedback can build up suddenly. Put a limiter at the end of your signal chain to protect the loudspeaker and your ears, and start with the amplifier turned down.

### Module 1: Loudspeaker in the bell

<img src="images/speaker_iterations.jpg" width="600" alt="Three iterations of the 3D-printed speaker mount, the last one with the loudspeaker installed">

The loudspeaker is screwed into a 3D-printed mount: [`speaker-mount_v3.3mf`](hardware/3d-print/speaker-mount_v3.3mf). I found the geometry step by step over several prints.

EVA foam on the outside of the mount holds it in the bell. This needs no permanent changes to the saxophone, does not damage it, and the springy foam lets the mount fit tenor saxophones from different manufacturers.

### Module 2: Microphones

<img src="images/mouthpiece.jpg" width="280" alt="Contact microphone on the mouthpiece"> <img src="images/sax_behind.jpg" width="280" alt="Gooseneck microphone clipped to the bell">

The two microphones are there to shape feedback, not just to amplify:

- **Less feedback:** use the contact microphone on the mouthpiece. Key noise also stays moderate there, but the sound is less natural.
- **More feedback:** point the gooseneck microphone at the loudspeaker. The feedback frequency changes with its position.

Everything in between, and any mix of the two, is worth trying.

### Module 3: MIDI controller at the thumb hook

<img src="images/sensor_close.jpg" width="280" alt="Front of the controller with five buttons and the thumb hook"> <img src="images/sensor_finished.jpg" width="280" alt="Back of the controller with microcontroller and sensor on a perfboard">

**Bracket.** A 2 mm brass plate carries the electronics and replaces the original thumb hook. It is screwed to the saxophone's existing thumb hook mount. I worked out the shape with cardboard prototypes until it fit my hand. Do the same for yours before cutting metal.

<img src="images/sensor_prototypes2.jpg" width="280" alt="Four cardboard prototypes and the finished brass plate"> <img src="images/sensor_mount.jpg" width="280" alt="Thumb hook mount on the saxophone without the controller">

**Electronics.** An Arduino Nano ESP32 reads a BNO085 orientation sensor over I²C and five buttons, and sends USB MIDI. The parts sit on a perfboard that is screwed to the plate with standoffs. Insulate the board from the brass plate. More I²C modules can be chained to the sensor.

![Schematic of the MIDI controller](hardware/schematics/reedmotion_schematic.png)

**Parts.** About €61 in total (October 2026). Prices and notes are in [`bom.csv`](hardware/bom.csv).

| Part | Qty |
|---|:---:|
| Arduino Nano ESP32 | 1 |
| Adafruit BNO085 9-DoF IMU breakout | 1 |
| Mini push button | 5 |
| STEMMA QT / Qwiic cable to pin header | 1 |
| Perfboard, 2.54 mm pitch | 1 |
| Pin header 1×15, 2.54 mm | 2 |
| Stranded wire, AWG 26 | approx. 1 m |
| Brass standoff, screw and nut, M2.5 | 4 each |
| Brass sheet, 2 mm, approx. 100 × 60 mm | 1 |
| Insulating tape; aluminium or fabric tape | 1 each |

## Firmware

The current code is [`ReedMotion.ino`](firmware/ReedMotion/ReedMotion.ino). It needs the Arduino libraries *Adafruit TinyUSB*, *MIDI Library* and *Adafruit BNO08x*.

All messages are sent on MIDI channel 1:

| Control | Pin | MIDI | Behaviour |
|---|:---:|:---:|---|
| Pitch, roll, yaw | I²C | CC 1, 2, 3 | Sent only while button 1 is held |
| Button 1 | D5 | CC 4 | Momentary, activates motion control |
| Button 2 | D4 | CC 5 | Toggle |
| Button 3 | D3 | CC 6 | Toggle |
| Button 4 | D2 | CC 7 | Momentary |
| Button 5 | D6 | CC 8 | Momentary |
| Buttons 1 + 5 held | | CC 1–4 | Pairing mode |

The following four points are where it differs from a standard motion controller.

### 1. Movement only counts while a button is held

Orientation sensors drift, and a saxophonist moves all the time. So the controller does not send absolute angles. Think of a slider: holding button 1 grabs it, moving the saxophone shifts it, and letting go leaves it where it is. You can cue an ensemble with the instrument without changing an effect.

```cpp
if (b1state) {            // button 1 is held: move the slider
  cc1 = getMIDICCValue(ypr.pitch, current_pitch_value, last_cc1_value, CC1_RANGE);
} else {                  // button 1 is not held: remember the current angle
  current_pitch_value = ypr.pitch;
}
```

This is shown for pitch. Roll and yaw work the same way.

`getMIDICCValue()` turns the movement since the button press into a new MIDI value. It takes four inputs:

| Parameter | In the code above | Meaning |
|---|---|---|
| `sensor_data` | `ypr.pitch` | The angle right now, in degrees |
| `current_sensor_value` | `current_pitch_value` | The starting angle: where the saxophone was when button 1 was pressed. It stays fixed while the button is held. |
| `last_ccX_value` | `last_cc1_value` | The MIDI value (0–127) where the slider was last left |
| `cc_range` | `CC1_RANGE` | How sensitive the axis is (see [point 3](#3-small-movements-adjustable-per-axis)) |

The function then works in four steps:

1. Subtract the starting angle from the current angle. The result is the movement, `angle_diff`.
2. Correct `angle_diff` if it crossed ±180° (see [point 2](#2-no-jumps-at-180)).
3. Ignore the first 0.1° of movement, so that sensor noise does not send messages.
4. Convert the movement to MIDI steps, add them to the last value and keep the result between 0 and 127.

**Example:** the slider was left at 40. You press button 1 and tilt the saxophone by 5°. With `CC1_RANGE = 25` that adds 50 steps, so the controller sends 90.

### 2. No jumps at ±180°

The sensor reports angles from −180° to 180°. Turn past the end and the reading jumps to the other side, although the saxophone has barely moved. Without a correction, the MIDI value would jump too.

```cpp
float angle_diff = sensor_data - current_sensor_value;   // movement = angle now - starting angle
if (angle_diff > 180.0f) angle_diff -= 360.0f;
else if (angle_diff < -180.0f) angle_diff += 360.0f;
```

A difference of more than 180° means that the reading jumped. Adding or subtracting a full turn gives the real movement.

**Example:** you press the button at 175° and turn 10° further.

| Variable | Value |
|---|---|
| `current_sensor_value` (starting angle) | 175° |
| `sensor_data` (angle now) | −175°, because the reading jumped |
| `angle_diff` before the correction | −175° − 175° = −350° |
| `angle_diff` after the correction | −350° + 360° = **10°** |

### 3. Small movements, adjustable per axis

Large movements get in the way of playing, so each axis has its own range. Half of `CC_RANGE` takes a value from 0 to 127:

| Axis | Constant | Movement for 0 → 127 |
|---|---|:---:|
| Pitch | `CC1_RANGE = 25` | 12.5° |
| Roll | `CC2_RANGE = 30` | 15° |
| Yaw | `CC3_RANGE = 40` | 20° |

You can also limit the range of a mapping in Ableton Live instead of changing the firmware.

### 4. Pairing mode for MIDI mapping

Moving the saxophone changes all three axes at once, so MIDI mapping in Ableton Live cannot tell which one you mean. While buttons 1 and 5 are held together, the controller sends CC 1, 2, 3 and 4 one after the other, one per second. Select a parameter in mapping mode and wait for the CC you want. Normal operation resumes half a second after both buttons are released.

### Iterations

The firmware grew with the experiments. All versions are in [`firmware/iterations`](firmware/iterations).

| Version | Change |
|---|---|
| `motion_track`, `interrupt…` | First tests of sensor and buttons |
| `ReedMotion_v1`, `v2` | Motion control while button 1 is held, tried with ranges of 20 and 40 |
| `ReedMotion_v3` | No more jumps at ±180°, separate range per axis |
| `ReedMotion_v4` | Pairing mode |
| `ReedMotion_v5` | Code cleaned up, toggle or momentary mode per button (current version) |

## Max and Ableton files

The software is part of the instrument, not just a way to test it: it shapes both the sound and how you interact with it. I started in Max/MSP and moved to Ableton Live with Max for Live devices, because combining and adjusting effects was much faster there.

### Max patches

![Max patch that receives the MIDI data of the controller](software/max/reedmotion_patch.jpg)

[`ReedMotion1.maxpat`](software/max/ReedMotion1.maxpat) (above) is the starting point for your own patches. It receives the controller's MIDI data and splits it by CC number. The three outlets on the left are the axes, shown as two sliders and a dial. Roll and yaw are inverted with `127 - $i1`. The other five are the buttons. CC 1 to 5 are passed on to a MIDI port, here `to Max 1`. Choose one that exists on your system.

| Patch | Contents |
|---|---|
| [`ReedMotion1.maxpat`](software/max/ReedMotion1.maxpat) | Receives, displays and forwards the controller data |
| [`Master_Sax_Experiments.maxpat`](software/max/Master_Sax_Experiments.maxpat) | Working patch from the first experiments: delay, filters, pitch shifting, controller input. Load your own audio file for playback. |
| [`Chords.maxpat`](software/max/Chords.maxpat) | Detects the pitch you play and transposes a saxophone recording to it, with added intervals |

### Max for Live devices

| Device | What it does |
|---|---|
| [`Chords.amxd`](software/ableton/Chords.amxd) | Adds up to three intervals to the note you play, using a saxophone recording |
| [`Pedal.amxd`](software/ableton/Pedal.amxd) | Plays up to three sustained saxophone notes as a pedal tone |
| [`Open_Delay.amxd`](software/ableton/Open_Delay.amxd) | Simple delay with adjustable time |
| [`StereoRoute.amxd`](software/ableton/StereoRoute.amxd) | Routes and sets the level of the stereo channels |
| [`ReedMotion_test.amxd`](software/ableton/ReedMotion_test.amxd) | Shows the incoming controller data |

`Chords` and `Pedal` use the recording `05-260310_1222-01.wav`. Keep it in the same folder.

### Ableton Live sets

The sets are in [`software/ableton/ReedMotion Project`](software/ableton/ReedMotion%20Project) and were made with Live 12.2. Most effects use two tracks: the first cleans up the microphone signal with a gate and an EQ, the second adds the effect and sends it to the loudspeaker.

- **`ReedMotion_Speaker+Mic.als`** uses loudspeaker and microphone without the controller: a plain delay and a version with pitch shifting.
- **`ReedMotion_All-Modules.als`** adds the controller:

| Group | Control | Effect |
|---|---|---|
| Reverb, simple | Pitch (CC 1) | Level sent into the effect |
| Reverb, complex | Pitch (CC 1) | Level sent into the effect and filter frequency |
| | Yaw (CC 3) | Pitch shift |
| | Button 2 (CC 5) | Pitch shift on/off |
| Pedal | Button 2 (CC 5) | Switches between recording into the reverb and playing it back, which avoids feedback |
| | Pitch (CC 1) | Reverb mix |
| | Button 3 (CC 6) | Clears the reverb |
| Chords | Pitch (CC 1) | Raises the intervals by a semitone, for example from a minor to a major third |

`Chords` is switched off in the saved set, so turn the device on to use it. In both reverb groups, the reverb is created by `Open_Delay`.

The sets use the plug-ins Valhalla Supermassive, TDR Nova and D16 Frontier. Frontier is the limiter that protects the loudspeaker. If you do not have it, put another limiter on the main track before you turn up the amplifier.

## Experiments and thesis

> Julian Brandhofer: *Das augmentierte Tenorsaxophon als künstlerisch musikalische Praxis im Experimentalsystem – Friktionen zwischen Theorie und Praxis*. Master's thesis, Hochschule für Musik Karlsruhe, winter semester 2026/27 (in German). The PDF will be added here once the final version is available.

The thesis asks how such an instrument, and the artistic practice around it, can be described without the description restricting it. Its starting point is Hans-Jörg Rheinberger's *experimental system*, in which vagueness is not a flaw but what drives research.

I explored the finished modules in eight experiments. Each was a session of setting up, playing and listening, documented in a research diary and with audio and video recordings. The order did not follow a strict plan. Some experiments built on the one before, others came from simply wanting to try something.

| # | Setup | What I found | Videos |
|:---:|---|---|---|
| 1 | Loudspeaker, Max | Fingerings change the overtones of the loudspeaker sound, especially with noise. Recorded saxophone sounds very natural, for example for playing a canon with yourself. | [1.1](https://julianbrandhofer.github.io/augmented-tenor-saxophone/#E1_1) [1.2](https://julianbrandhofer.github.io/augmented-tenor-saxophone/#E1_2) [1.3](https://julianbrandhofer.github.io/augmented-tenor-saxophone/#E1_3) [1.4](https://julianbrandhofer.github.io/augmented-tenor-saxophone/#E1_4) |
| 2 | Loudspeaker, instrument microphone, Max | A delay sounds like natural reverb and feels great to play, but feedback is hard to control. Filters help. | [2.1](https://julianbrandhofer.github.io/augmented-tenor-saxophone/#E2_1) [2.2](https://julianbrandhofer.github.io/augmented-tenor-saxophone/#E2_2) [2.3](https://julianbrandhofer.github.io/augmented-tenor-saxophone/#E2_3) [2.4](https://julianbrandhofer.github.io/augmented-tenor-saxophone/#E2_4) |
| 3 | Loudspeaker, contact microphone, Max | Feedback is much easier to control, but the sound is less natural. | – |
| 4 | Loudspeaker, instrument microphone, controller, Max | Motion control works, with smaller angles than expected. Controlling only volume is boring. Angle jumps had to be fixed in the firmware. | – |
| 5 | All modules, Ableton Live | Trying out ideas is much faster. The controller needs a pairing mode. | [5.1](https://julianbrandhofer.github.io/augmented-tenor-saxophone/#E5_1) [5.2](https://julianbrandhofer.github.io/augmented-tenor-saxophone/#E5_2) [5.3](https://julianbrandhofer.github.io/augmented-tenor-saxophone/#E5_3) [5.4](https://julianbrandhofer.github.io/augmented-tenor-saxophone/#E5_4) [5.5](https://julianbrandhofer.github.io/augmented-tenor-saxophone/#E5_5) [5.6](https://julianbrandhofer.github.io/augmented-tenor-saxophone/#E5_6) |
| 6 | Loudspeaker, instrument microphone, in-ear monitor | With in-ear monitoring, the recording and my own playing are hard to tell apart. Not pursued. | – |
| 7 | Loudspeaker, instrument microphone, controller, Ableton Live, Bach | Violin Concerto in A minor: the mix works, but the sound is far from Bach. Movements should be chosen to suit the piece. | [7.1](https://julianbrandhofer.github.io/augmented-tenor-saxophone/#E7_1) [7.2](https://julianbrandhofer.github.io/augmented-tenor-saxophone/#E7_2) [7.3](https://julianbrandhofer.github.io/augmented-tenor-saxophone/#E7_3) [7.4](https://julianbrandhofer.github.io/augmented-tenor-saxophone/#E7_4) |
| 8 | Loudspeaker, instrument microphone, controller, Ableton Live | Strong reverb becomes a pedal effect if playback is muted while recording. | – |

Two more recordings were made for a presentation in October 2026: [1](https://julianbrandhofer.github.io/augmented-tenor-saxophone/#Presentation_1), [2](https://julianbrandhofer.github.io/augmented-tenor-saxophone/#Presentation_2). All videos are working recordings, trimmed and reduced in size. You can watch them all on the [video page](https://julianbrandhofer.github.io/augmented-tenor-saxophone/) or download larger versions from the [release *Experiment videos*](../../releases/tag/experiment-videos).

**What this means for the thesis.** Rheinberger's experiments need a stable environment, so that differences become visible. In my experiments, little stayed stable apart from the computer, interface and amplifier and the places I worked in. My own aesthetic decisions changed from session to session, and they shaped everything else. Experiment 1 shows this well: at first, the saxophone with only a loudspeaker did not feel like an augmented instrument to me. Later, while preparing a talk, it did.

Forcing stability would have restricted the artistic work. The thesis therefore replaces it with *transferability*, a criterion from the OECD's Frascati Manual: experiments do not have to be repeatable in identical form, but the knowledge gained from them must be transferable to other people, instruments and works.

This repository follows the same idea. You do not need to copy my instrument exactly. Take what is useful and make it your own.

## Known limitations

- With the loudspeaker in the bell, low B and B♭ do not speak, and the intonation of the low notes changes.
- The loudspeaker has little bass. One idea is to send the low end to a PA, since low frequencies are hard to locate by ear.
- The thumb position is unfamiliar and makes playing harder at first.
- Setting up takes much longer than with an ordinary saxophone.

## License

[CC BY-NC-SA 4.0](LICENSE.md): share and adapt for non-commercial purposes, with credit and under the same license.

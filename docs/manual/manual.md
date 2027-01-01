---
title: NitroTron3 — User Manual
subtitle: Firmware 1.0 beta
---

{{cover}}

A project of [Nitro Mahalia](https://nitromahalia.net). This pedal
packages several of their signature bass-through-synth sounds into a
single unit and more: six distinct modules, each doing something not
easily found in off-the-shelf pedals. Three of them are loaded at a time,
chosen in a browser editor. Voiced for bass, with a guitar setting. Built on the
Electro-Smith Daisy Seed and Cleveland Music Co. Hothouse DSP kit.

## Modules at a glance

**BORDUN.** A second voice bound to the instrument: sometimes a
shadow, sometimes a fixed point. Inspired by a specific use of the Moog
Moogerfooger FreqBox MF-107, BORDUN places an envelope-gated oscillator beside
the dry signal, without forcing it into conventional synth behaviour. It can
follow the played pitch, lock notes into a chosen octave, or hold a drone while
the instrument moves around it. Use it for clean intervals, fifths and octaves,
detuned bodies, unstable chords, or FM rupture. Before overdrive or fuzz, both
voices fuse into a single larger sound.

**SPRAWL.** A granular delay and texture system for sounds that refuse
to stay where they were played. An 8-second rolling buffer is cut into grains
that can drift, reverse, scatter, repeat, stretch, and lose their original
pitch. The texture stages add crush, fold, bucket-brigade failure, worn tape, or
ring modulation, on the grains or on the live input. Feedback turns
fragments into clouds; frequency shifting inside the loop makes each return
less related to the source until the material spreads beyond recognition.

**SCHISM.** A signal divided, damaged, and rebuilt: drive first, then
filter. Wavefolding, harmonic shaping, a PLL after the Parasit Studio Ray Gun
Youth, and a pitch-tracked synth voice feed a Moog-style ladder, formant filter, or
phaser. The filters range from movement and emphasis to resonance and controlled
self-oscillation. SCHISM is equally suited to precise harmonic construction and
the point where the sound starts to come apart. The phaser is provisional and
may be replaced in a future firmware release.

**ARMITAGE.** A polyphonic synth voice without pitch tracking. The input is split
into 84 frequency bands, and each band drives its own oscillator: FM, wavetables,
or the harmonics of the instrument itself. Chords, bends, and noise are followed
without note detection. The touch envelope stays with the string over the whole
note, so muting it softly is part of the playing.

**MNEMONIC.** A tap-tempo delay in the tradition of the Electro-Harmonix Memory Man
and Deluxe Memory Boy. Changing the delay time bends the pitch. Saturation,
filtering, and wear sit inside the feedback loop: the longer it rings, the further
the sound ages. Two delay lines can interlock into one rhythm; loop, freeze, and
spin-up are under the foot.

**VESTIGE.** An automatic looper and freeze. It records each phrase as it is played
and keeps what is left of it: one loop, two loops that drift against each other, or
a frozen fragment. Rhythms from traditional timelines, slow decay, playback errors,
or a shutter take the loops apart again.

## Hardware overview

- 6 knobs: Knob 1 to Knob 6 (K1 to K6), left to right, top row first
- 3 three-position toggle switches: Switch 1 to Switch 3 (SW1 to SW3)
- 2 footswitches: Footswitch 1, left, and Footswitch 2, right (FS1, FS2)
- 2 LEDs: LED 1, left, and LED 2, right
- USB socket for the editor and for firmware updates

**Switch 3** selects one of the three loaded modules: UP, MIDDLE, or DOWN. Knob 1
to Knob 5, Switch 1, Switch 2, and the footswitches change their function with
the module. **Knob 6** is the mix of dry and effect signal in every module.

A new pedal has Bordun on UP, Sprawl on MIDDLE, and Schism on DOWN, and is set to
bass. To load other modules or to set the pedal to guitar, see _Editor_.

## Stored settings and knob positions

Each module keeps its own sound: all knobs, Switch 1, Switch 2, and the tapped
tempo. After switching on, or after changing the module with Switch 3, the stored
sound plays, not the positions of the knobs.

- A knob takes effect again as soon as it is turned.
- Switch 1 and Switch 2 take effect again as soon as they are moved.
- A module that has never been used starts with the positions of the knobs and
  switches.
- Changes are stored 3 seconds after the last one.

## Reading the symbols

The symbols are the same as in the editor.

| SYMBOL | MEANING |
| :---: | --- |
{{legend}}

On the pedal drawings, the word that applies to the present knob position is
printed white on black.

---

{{band bordun}}

BORDUN adds an internally generated oscillator beside the dry instrument. The
input envelope opens and shapes the voice, so it follows the force and timing
of the performance rather than behaving like a continuously running synth.
SW2 determines whether the oscillator holds, locks, or follows pitch; SW1
selects its basic waveform. K4 shapes the spectrum, while K5 moves from added
mass and harmonic structure on the left to input-driven audio-rate FM on the
right.

{{pedal bordun}}

## Controls

{{controls bordun}}

## Footswitches and LEDs

| CONTROL | FUNCTION |
|---|---|
| **Footswitch 1** | No function. |
| **Footswitch 2** | **Tap:** Bypass. |
| **LED 1** | Off. |
| **LED 2** | On: effect on. Off: bypass. |

---

{{band sprawl}}

SPRAWL continuously records into an 8-second buffer and releases the material
through eight granular voices. Away from noon, K2 opens the buffer in either
forward or reverse; at noon, the grains stay on the live input without delay. SW1 selects the type of damage or transformation.
SW2 determines whether the grains keep an interval, scatter across harmonics,
or pass through a frequency shifter. K5 places reverb to the left of noon and
feedback to the right: one widens the space, the other lets the space begin to
consume the source.

{{pedal sprawl}}

## Controls

{{controls sprawl}}

## Footswitches and LEDs

| CONTROL | FUNCTION |
|---|---|
| **Footswitch 1** | **Tap twice or more:** Sets the echo time, 0.1 to 7 s. Turning Knob 2 cancels the tapped time. With Knob 2 at noon there is no echo, and the tapped time has no effect.<br/>**Hold, 0.5 s:** Freezes the buffer. Nothing new is recorded, the grains keep playing what is in it. Hold again to release it. |
| **Footswitch 2** | **Tap:** Bypass. Echoes and feedback fade out on their own.<br/>**Hold, 0.5 s:** Clears everything: bypass on, buffer empty, freeze off. |
| **LED 1** | Flashes in the echo time. Buffer frozen: on, with short gaps in the echo time. |
| **LED 2** | On: effect on. Off: bypass. |

---

{{band schism}}

SCHISM is a two-stage chain: source/drive into filter. SW1 selects what enters
the filter: wavefolding and harmonic shaping, a PLL, or a pitch-tracked synth
oscillator. SW2 selects the filter:
Moog-style ladder, Grendel-style formant, or six-stage phaser. K1-K3 control the
selected filter; K4 controls the selected source; K5 sets how hard the filter is
hit. The range extends from controlled reinforcement to self-oscillation,
clipping, sputter, and broken digital edges, with no attempt to hide the
transitions between them.

{{pedal schism}}

## Controls

{{controls schism}}

## PLL

The PLL is inspired by the [Ray Gun Youth](https://parasitstudio.com/pedals/raygunyouth/)
by Parasit Studio: an oscillator chases the input and never quite settles. Knob 4
steps through 13 preselected settings, from unstable tracking to octaves, fifths, and
higher multiples. This is work in progress; the selection may change.

## Footswitches and LEDs

| CONTROL | FUNCTION |
|---|---|
| **Footswitch 1** | No function. |
| **Footswitch 2** | **Tap:** Bypass. |
| **LED 1** | Off. |
| **LED 2** | On: effect on. Off: bypass. |

---

{{band armitage}}

ARMITAGE splits the input into 84 frequency bands. Each band controls the level
and the pitch of its own oscillator, so chords, bends, and noises are followed
without a pitch tracker. Switch 1 selects the voice: FM, wavetable, or a voice
that shifts the harmonics, the frequency, or the pitch. Switch 2 sets the octave.
Knob 4 and Knob 5 move the sound with each note and with an LFO.

{{pedal armitage}}

## Controls

{{controls armitage}}

## Footswitches and LEDs

| CONTROL | FUNCTION |
|---|---|
| **Footswitch 1** | No function. |
| **Footswitch 2** | **Tap:** Bypass. |
| **LED 1** | Off. |
| **LED 2** | On: effect on. Off: bypass. |

---

{{band mnemonic}}

MNEMONIC is a delay with a tapped tempo. Knob 2 sets the delay time as a fraction
or a multiple of the tapped beat. When the delay time changes, the pitch of the
repeats bends, as on a tape machine. Tone and colour are inside the feedback loop,
so each repeat is darker, thinner, or more worn than the one before. Switch 2 adds
a second delay line or a PLL square wave. Switch 1 selects what holding Footswitch
1 does.

{{pedal mnemonic}}

## Controls

{{controls mnemonic}}

## Two delays

With Switch 2 on MIDDLE, a second, quieter delay line with the sound of a telephone
plays its own rhythm. It depends on the division selected with Knob 2:

<table class="divisions">
<tr><th>Knob 2</th><td>1/4</td><td>1/3</td><td>1/2</td><td>2/3</td><td>3/4</td><td>1/1</td><td>4/3</td><td>3/2</td><td>2/1</td><td>3/1</td><td>4/1</td></tr>
<tr><th>Second line</th><td>1/2</td><td>1/2</td><td>3/4</td><td>1/1</td><td>1/2</td><td>3/4</td><td>1/1</td><td>1/1</td><td>3/4</td><td>1/1</td><td>3/2</td></tr>
</table>

## PLL

The PLL is inspired by the [Ray Gun Youth](https://parasitstudio.com/pedals/raygunyouth/)
by Parasit Studio: an oscillator chases the input and never quite settles. Knob 3
steps through 15 preselected settings, from unstable tracking to octaves, fifths, and
higher multiples. This is work in progress; the selection may change.

## Footswitches and LEDs

| CONTROL | FUNCTION |
|---|---|
| **Footswitch 1** | **Tap twice or more:** Sets the beat, up to 2 s. The pedal uses the last four intervals.<br/><span class="pos">SW1 UP Spin up</span> **Hold:** Delay time falls and feedback rises while the switch is held. Release to return.<br/><span class="pos">SW1 MIDDLE Loop</span> **Hold:** Records while the switch is held, up to 16 s. Release to play the loop into the delay. Hold again to record a new one.<br/><span class="pos">SW1 DOWN Freeze</span> **Hold:** Release to sustain the last 0.4 s. Hold again to freeze another sound. |
| **Footswitch 2** | **Tap:** Bypass. Repeats fade out on their own.<br/>**Hold, 0.5 s:** Clears everything: bypass on, repeats, loop, and freeze removed. |
| **LED 1** | Flashes in the delay time. |
| **LED 2** | On: effect on. Off: bypass. Recording a loop: on. Loop playing: fast blinking, in bypass slow and dim. |

---

{{band vestige}}

VESTIGE records without a footswitch. Recording starts when a note is played and
ends when the sound falls silent or the time set with Knob 2 is reached. The phrase
then repeats. Switch 1 selects one loop, two loops, or freeze. Knob 3 changes the
loops with rhythms, errors, or a shutter, depending on Switch 2.

{{pedal vestige}}

## Controls

{{controls vestige}}

## Time

Knob 2 has its own scale. In this example, a phrase of 1.2 s was played and the knob
is set to 280 ms, so the loop is 280 ms long.

{{time}}

## Shutter

With Switch 2 on DOWN, Knob 3 opens and closes the loops in time. Left of noon, it
selects the number of pulses in the time set with Knob 2. Right of noon, it selects
a pattern.

| KNOB 3 | VALUES FROM NOON TO THE END STOP |
|---|---|
| **Left:** pulses | {{values vestige 3 left 0 2}} |
| **Right:** patterns | {{values vestige 3 right 0 2}} |

## Footswitches and LEDs

| CONTROL | FUNCTION |
|---|---|
| **Footswitch 1** | **Tap three times or more:** Sets the time. Two intervals in a row must be about equal. Turning Knob 2 cancels the tapped time. |
| **Footswitch 2** | **Tap:** On / off. Off fades the loops out with the time set with Knob 5 and then deletes them.<br/>**Hold, 0.7 s:** Keeps the loops. Nothing new is recorded, and the loops stay when the effect is switched off. Hold again to end it.<br/>Selecting VESTIGE with Switch 3 while the pedal is off also deletes loops that are not kept. |
| **LED 1** | Flashes in time. Knob 2 at an end stop: on, with short gaps in time. |
| **LED 2** | On: effect on. Off: effect off. Recording: flickers. Loops kept: blinks, slower when the effect is off. |

If Vestige records too easily or not at all, set the input sensitivity in the editor.

---

# Presets

Every module has its current sound and two presets. The current sound is stored
automatically, presets are saved by hand. A preset contains all knobs, Switch 1, Switch
2, and the tapped tempo. Recorded loops, frozen sounds, and bypass are not stored.

The pedal always starts with the current sound, switched on. On / off applies to the
whole pedal: it stays the same when Switch 3 selects another module.

## Preset mode

Press both footswitches together and release them. Both LEDs flash alternately:
preset mode is open. It stays open until one of these is done:

| CONTROL | FUNCTION |
|---|---|
| **Footswitch 1 or 2, tap** | Loads preset 1 or 2. |
| **Footswitch 1 or 2, hold** | Saves the sound to preset 1 or 2 after 1.5 s. The LED on that side starts to blink when it is saved. |
| **Footswitch 1 + 2** | Returns to the current sound. |

An empty preset cannot be loaded; preset mode stays open.

| LEDS | MEANING |
|---|---|
| **Both flash alternately** | Preset mode is open. |
| **One on, 1 s** | Preset 1, left, or preset 2, right, is loaded. |
| **One blinks, 2 s** | Saved to preset 1, left, or preset 2, right. |
| **Both on, 1 s** | Current sound. |

## Changing a preset

Changes to a loaded preset are temporary. They stay when another module is
selected with Switch 3. They are lost when another sound is loaded or the pedal is
switched off, unless they are saved.

To return to the saved version, load the preset again.

---

# Editor

The editor runs in the browser. It shows the pedal with the functions of all
controls, and it needs no installation.

**<https://tronstoner.github.io/NitroTron3/editor/>**

Click _Manual_ there to open this manual.

{{editor}}

Connecting requires Chrome, Edge, or Opera on a computer. In other browsers, the
editor shows the modules, but it cannot connect.

## Connecting

1. Connect the pedal to the computer with a USB data cable and switch it on.
2. Click _Connect_ and select the pedal in the list of the browser.

The browser remembers the pedal. From then on, the editor connects when the page
is opened or the pedal is plugged in.

## Sounds

A knob turned in the editor changes the sound at once, and a knob turned on the
pedal moves in the editor. Click a control to read what it does. To change a
switch, click it once to select it, then click the position. On a phone, each tap on a
switch moves it to the next position.

Below the pedal:

- **Play:** _No preset_ plays the current sound. _Preset 1_ and _Preset 2_ load a preset.
  _changed_ means: the preset was changed and not saved.
- **Save as:** stores what is playing as preset 1 or 2.
- **Examples:** three sounds per module. An example overwrites nothing until it is saved.
- **Undo** (also Ctrl+Z, on a Mac Cmd+Z): takes back one step made in the editor, which is a
  turn of a knob, a switch, a loaded sound, an overwritten preset, or a chosen module.

## Choosing modules

1. Click the module at the position to change, then _Change_.
2. Choose one of the six modules.
3. Click _Restart pedal_. The pedal plays the old modules until then.

_Undo changes_ returns to the modules and the instrument on the pedal. Changes are also
dropped when the editor is disconnected before the restart.

Presets stay with their module. They are still there when a module is loaded again
later. The same module can be loaded at two or three positions, each with its own
sounds. In Sprawl, Mnemonic, and Vestige these positions share loops and delay
tails.

## Settings

**Instrument.** Bass or guitar. Sets pitch tracking, envelope, and filter ranges of
Bordun and Schism. Click _Restart pedal_ to apply it.

**Input sensitivity.** Sets how easily the modules react to the playing, −12 to
+12 dB, for all modules together and for each one. Raise it if soft notes are
missed. Lower it if noise triggers the effect. The volume does not change.

| MODULE | AFFECTS |
|---|---|
{{sensitivity}}

The _Input_ meter shows the level for the module that is playing. The red line is
the point at which the module reacts.

## Backup

_Save backup_ stores the modules, all settings, and all presets in one file.
_Restore from file_ replaces everything on the pedal with the contents of a backup.

---

# Firmware update

Updates are installed in the editor, on the page _Firmware and backup_.

The editor leads through the update step by step:

1. **Backup.** Connect the pedal, click _Update_, then _Save backup and update_. The
   browser saves one file with your modules, settings, and presets, or asks where to
   save it.
2. **Choose pedal.** Only at the first update: click _Choose pedal_. The browser opens a
   small window. Click the entry in it, then _Connect_.
3. **Install.** Do not unplug the USB cable. The pedal is silent until it has restarted.
4. **Done.** The editor shows the installed version. Click _Finish_.

**If an update fails,** the pedal is not damaged. Hold both footswitches for 2
seconds. Both LEDs flash alternately, then the pedal waits in update mode. Start
the update again.

**From firmware 0.5 or older:** the editor cannot connect to this firmware. Click
_Update_ without connecting, hold both footswitches for 2 seconds to start update
mode, then click _Next_ and continue with step 2. The 24 presets of the old firmware
are not carried over. Firmware older than 0.5 also needs the Daisy bootloader; see
`INSTALL.md`.

**Windows:** if the list in the browser is empty, install the WinUSB driver once
with [Zadig](https://zadig.akeo.ie/).

# Troubleshooting

| PROBLEM | SOLUTION |
|---|---|
| **A knob does nothing** | The stored sound is playing. Turn the knob a little further. |
| **The sound does not match the knobs** | The stored sound is playing, see _Stored settings and knob positions_. |
| **The pedal does not appear in the browser** | Use a USB data cable, not a charging cable. Close other programs and browser tabs that use the pedal. |
| **The editor says the pedal does not answer** | The firmware is older than 1.0. Update it. |
| **A new module does not play** | Click _Restart pedal_. |
| **Bordun or Schism jump between notes** | Set the instrument to bass or guitar in the editor. Play single notes: both track one note at a time. |
| **Feedback does not stop** | Sprawl, Mnemonic: hold Footswitch 2. |

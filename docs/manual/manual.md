---
title: NitroTron3 — User Manual
subtitle: Firmware 1.0 beta
---

{{cover}}

NitroTron3 is a digital pedal for bass and guitar, a project of
[Nitro Mahalia](https://nitromahalia.net). It contains six modules. Three of
them are loaded at a time and selected with Switch 3. Which three is set in the
NitroTron3 editor, a web page that connects to the pedal by USB. Built on the
Electro-Smith Daisy Seed and the Cleveland Music Co. Hothouse DSP kit.

## Modules at a glance

**BORDUN.** Oscillator and drone. A second voice beside the dry signal, opened
by the envelope of the instrument. It follows the played pitch, locks notes into
a chosen octave, or holds a drone. Use it for fifths and octaves, detuned
unison, chords, or FM. Before an overdrive or fuzz, both voices fuse into one
larger sound.

**SPRAWL.** Granular delay. An 8-second buffer is cut into grains that drift,
reverse, scatter, and change pitch. A texture stage adds crushing, folding,
bucket-brigade or tape colour, or ring modulation.

**SCHISM.** Distortion and filter. A wavefolder, a PLL square wave, or a
pitch-tracked synth voice feeds a Moog-style ladder, a formant filter, or a
phaser.

**ARMITAGE.** Polyphonic synth. The input is split into 84 frequency bands, and
each band drives its own oscillator. It plays chords and follows bends, without
pitch tracking.

**MNEMONIC.** Tap-tempo delay with tape and bucket-brigade colour, a second delay
line, a looper, and a freeze function.

**VESTIGE.** Automatic looper. It records each phrase as it is played and repeats
it, as one loop, two loops, or a frozen sound.

## Hardware overview

- 6 knobs: Knob 1 to Knob 6, left to right, top row first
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

Bordun adds an oscillator to the dry instrument. The envelope of the input opens
it, so it follows the force and the timing of the playing. Switch 2 sets whether
the oscillator holds a note, locks to an octave, or follows the pitch. Switch 1
selects the waveform. Knob 5 adds further voices to the left and FM from the
instrument to the right.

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

Sprawl continuously records the input into an 8-second buffer and plays it back in
grains, short overlapping pieces. Knob 2 sets how far back the grains start and
whether they play forward or in reverse. At noon they play the live input without
delay. Switch 1 selects the texture, Switch 2 what happens to the pitch. Knob 5
adds reverb to the left and feedback to the right.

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

Schism has two stages: drive first, then filter. Switch 1 selects what enters the
filter, Switch 2 selects the filter. Knob 1 to Knob 3 control the filter, Knob 4
the drive, and Knob 5 the level between the two. The range extends from a firm
reinforcement of the bass to self-oscillation and broken digital edges.

{{pedal schism}}

## Controls

{{controls schism}}

## PLL types

With Switch 1 on MIDDLE, the input becomes a square wave that an oscillator tries
to follow. Knob 4 selects one of 13 settings, left to right:

<div class="types">

1. Input and oscillator combined, slow tracking
2. Oscillator at the played pitch, slow tracking
3. Short pulses, slow tracking
4. Input and oscillator combined, fast tracking
5. Short pulses, fast tracking
6. Fifth harmonic
7. One octave up
8. A fifth up
9. Two octaves up
10. Input and oscillator combined, one octave up, slow tracking
11. Seventh harmonic
12. One octave and a fifth up
13. Three octaves up

</div>

With slow tracking, the oscillator slides to each new note. Harder playing makes
it faster. Play single notes; chords make it jump between pitches.

## Footswitches and LEDs

| CONTROL | FUNCTION |
|---|---|
| **Footswitch 1** | No function. |
| **Footswitch 2** | **Tap:** Bypass. |
| **LED 1** | Off. |
| **LED 2** | On: effect on. Off: bypass. |

---

{{band armitage}}

Armitage splits the input into 84 frequency bands. Each band controls the level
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
| **Footswitch 1** | **Tap:** Mutes the effect signal. The dry signal keeps its level. Tap again to bring it back. |
| **Footswitch 2** | **Tap:** Bypass. |
| **LED 1** | On. |
| **LED 2** | On: effect on. Off: bypass. |

---

{{band mnemonic}}

Mnemonic is a delay with a tapped tempo. Knob 2 sets the delay time as a fraction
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

## PLL types {.new-page}

With Switch 2 on DOWN, the input becomes a square wave that an oscillator tries to
follow. Knob 3 selects one of 15 settings, left to right:

<div class="types">

1. Input and oscillator combined, slow tracking, tremolo in triplets
2. Oscillator at the played pitch, slow tracking, straight tremolo
3. Oscillator at the played pitch, slow tracking
4. Short pulses, slow tracking
5. Input and oscillator combined, fast tracking
6. Short pulses, fast tracking
7. Fifth harmonic
8. One octave up
9. A fifth up
10. Two octaves up
11. Input and oscillator combined, one octave up, slow tracking
12. Seventh harmonic
13. One octave and a fifth up
14. One octave and a fifth up, straight tremolo
15. Three octaves up, tremolo in triplets

</div>

The tremolo runs in time with the delay.

## Footswitches and LEDs

| CONTROL | FUNCTION |
|---|---|
| **Footswitch 1** | **Tap twice or more:** Sets the beat, up to 2 s. The pedal uses the last four intervals.<br/><span class="pos">SW1 UP Spin up</span> **Hold:** Delay time falls and feedback rises while the switch is held. Release to return.<br/><span class="pos">SW1 MIDDLE Loop</span> **Hold:** Records while the switch is held, up to 16 s. Release to play the loop into the delay. Hold again to record a new one.<br/><span class="pos">SW1 DOWN Freeze</span> **Hold:** Release to sustain the last 0.4 s. Hold again to freeze another sound. |
| **Footswitch 2** | **Tap:** Bypass. Repeats fade out on their own.<br/>**Hold, 0.5 s:** Clears everything: bypass on, repeats, loop, and freeze removed. |
| **LED 1** | Flashes in the delay time. |
| **LED 2** | On: effect on. Off: bypass. Recording a loop: on. Loop playing: fast blinking, in bypass slow and dim. |

---

{{band vestige}}

Vestige records without a footswitch. Recording starts when a note is played and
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
| **Footswitch 2** | **Tap:** On / off. Off fades the loops out with the time set with Knob 5 and then deletes them.<br/>**Hold, 0.7 s:** Keeps the loops. Nothing new is recorded, and the loops stay when the effect is switched off. Hold again to end it. |
| **LED 1** | Flashes in time. Knob 2 at an end stop: on, with short gaps in time. |
| **LED 2** | On: effect on. Off: effect off. Recording: flickers. Loops kept: blinks, slower when the effect is off. |

If Vestige records too easily or not at all, set the input sensitivity in the editor.

---

# Presets

Every module has its current sound and two presets. The current sound is stored
automatically, presets are saved by hand. A preset contains all knobs, Switch 1, Switch
2, and the tapped tempo. Recorded loops, frozen sounds, and bypass are not stored.

The pedal always starts with the current sound.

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
switch, click it once to select it, then click the position.

_Save_ stores the sound as preset 1 or 2. Each module has three examples. An
example overwrites nothing until it is saved.

## Choosing modules

1. Click the module at the position to change, then _Change_.
2. Choose one of the six modules.
3. Click _Restart pedal_. The pedal plays the old modules until then.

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

Updates are installed in the editor, on the page _Firmware and backup_. Presets and
settings stay on the pedal.

1. Connect the pedal and click _Update_. The editor saves a backup file, then the
   pedal changes to update mode.
2. Click _Choose pedal_ and select the entry in the list of the browser.
3. Keep the USB cable connected until the pedal has restarted.

**If an update fails,** the pedal is not damaged. Hold both footswitches for 2
seconds. Both LEDs flash alternately, then the pedal waits in update mode. Start
the update again.

**From firmware 0.5 or older:** the editor cannot connect to this firmware. Click
_Update_ without connecting, hold both footswitches for 2 seconds to start update
mode, then continue with step 2. The 24 presets of the old firmware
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
| **A new module does not play** | Click _Restart pedal_, or switch the pedal off and on. |
| **Bordun or Schism jump between notes** | Set the instrument to bass or guitar in the editor. Play single notes: both track one note at a time. |
| **Feedback does not stop** | Sprawl, Mnemonic: hold Footswitch 2. |

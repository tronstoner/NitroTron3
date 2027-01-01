# Example sounds

Ready-made sounds per module that show what the pedal can do. The builder wants
these in the editor ("I don't want to lose this", 2026-12-31). Rescued from the
first mockup (`git show 44de24d:docs/mockups/editor.html`), where they were
buttons under "Set it like this"; they fell out in the rework `b6db157`.

**Status: drafts, never heard.** The positions were written at the desk. Each one
has to be tuned by ear on the pedal before it ships; the builder decides on
names, positions and which ones stay. Positions tuned on bass may need a second
look on guitar.

**The app plays what is in `examples` in `app/src/modules/*.ts`: tune there.** The
table is the original draft.

Knobs 0 to 1 (0.5 = noon), order K1 to K6. "Check" = compared with the controls
as they are now (labels in `docs/mockups/editor.html`).

| Module | Name | K1 | K2 | K3 | K4 | K5 | K6 | SW1 | SW2 | Shows | Check |
|-|-|-|-|-|-|-|-|-|-|-|-|
| Bordun | Sub drone in A | .5 | .3 | .5 | .4 | .5 | .5 | UP Saw | UP Fixed | Held low note under the playing | |
| Bordun | Follow me, detuned | .5 | .42 | .54 | .45 | .2 | .55 | UP Saw | DOWN Direct | Pitch following, unison voices | |
| Bordun | FM wreck | .7 | .5 | .5 | .75 | .92 | .7 | MIDDLE Triangle | MIDDLE Octave-lock | FM from the instrument, wavefolder | |
| Sprawl | Slow cloud | .5 | .85 | .15 | .5 | .3 | .6 | MIDDLE BBD/Tape | MIDDLE Cloud | Long smeared grains, reverb | |
| Sprawl | Broken echo | .5 | .62 | .8 | .3 | .72 | .5 | UP Crush/Fold | UP Interval | Glitching grains, crush, feedback | |
| Sprawl | Falling forever | .35 | .7 | .5 | .6 | .85 | .55 | MIDDLE BBD/Tape | DOWN Shift | Every repeat shifted further down | |
| Schism | Talking bass | .4 | .5 | .8 | .75 | .6 | .8 | UP Cheby/Fold | MIDDLE Grendel | Vowels moved by the playing | |
| Schism | Tracker on fire | .6 | .4 | .6 | .55 | .7 | .75 | MIDDLE PLL | UP Moog | PLL into a driven filter | |
| Schism | Slow swirl | .4 | .2 | .3 | .5 | .5 | .6 | UP Cheby/Fold | DOWN Phaser | Clean phaser, triangle LFO | |
| Armitage | Glass bass | .3 | .25 | .6 | .35 | .5 | .7 | UP FM | MIDDLE As played | Plucked FM voice | Written for 15 FM ratios, there are 11: K1 now lands on 1.5 |
| Armitage | Organ swell | .68 | .4 | .7 | .8 | .35 | .8 | MIDDLE Wavetable | UP +1 octave | Slow swell on the Organ table | |
| Armitage | Metal crawl | .85 | .6 | .5 | .2 | .8 | .75 | MIDDLE Wavetable | DOWN -1 octave | Metal table, stepped LFO | |
| Mnemonic | Worn slapback | .45 | .3 | .5 | .7 | .6 | .4 | UP Spin up | UP Delay | Short tape echo | |
| Mnemonic | Two broken clocks | .4 | .6 | .6 | .3 | .68 | .5 | MIDDLE Loop | MIDDLE Two delays | Two rhythms, BBD wear | |
| Mnemonic | Endless | .5 | .7 | .5 | .8 | .95 | .55 | DOWN Freeze | UP Delay | Feedback that keeps itself going, tape | |
| Vestige | Ghost choir | .4 | .7 | .5 | .4 | .8 | .6 | MIDDLE Two loops | MIDDLE Random | Layered loops, soft fades, half speed | Written for six loops, there are two |
| Vestige | Frozen rhythm | .5 | .55 | .3 | .5 | .2 | .6 | DOWN Freeze | UP Rhythm | Frozen sound cut into patterns | K5 was "short fade"; it now limits the sustain time. Start from noon (endless) |
| Vestige | Backwards room | .35 | .2 | .65 | .7 | .6 | .5 | UP One loop | MIDDLE Random | Reverse loop with errors | |

## In the editor (built 2026-12-31)

- Shown with the module, also without a pedal, where they explain the module.
- Choosing one is heard at once and behaves like a loaded preset: temporary, it
  overwrites nothing. Save puts it on preset 1 or 2; loading "current" goes back.
- They live in the app (one list in each module's description file), not on the
  pedal, so they take no preset and can be corrected without a firmware update.
- Each one carries the module's control revision, so one that no longer fits
  after a change is noticed.

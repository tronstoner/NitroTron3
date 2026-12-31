// The one state of the app. The rules are in lib/model.ts.
import { type Editor, newEditor, save, setKnob } from '../lib/model.ts';
import { MODULES, setting } from '../modules/index.ts';
import { bank } from '../lib/model.ts';

export const editor: Editor = $state(newEditor());

/** k0..k5 knobs, s0..s2 switches, f0 / f1 footswitches, '' = none. */
export type ControlId = '' | `k${number}` | `s${number}` | `f${number}`;
export const view = $state({ page: 'editor' as 'editor' | 'settings', selected: 'k0' as ControlId });

/** ?pedal=simulated: a pretend pedal, to try and test everything that needs one until the USB link exists. */
export const simulated = new URLSearchParams(location.search).get('pedal') === 'simulated';
if (simulated) {
  editor.link = 'connected';
  for (const s of [0, 1, 2]) { // something to load
    editor.slot = s;
    setKnob(editor, 3, 0.7);
    save(editor, 1);
    bank(editor).loaded = { from: 'current' };
  }
  editor.slot = 0;
}
export function restart() {
  editor.link = 'restarting';
  setTimeout(() => {
    editor.running = { modules: [...editor.setup.modules], instrument: editor.setup.instrument };
    editor.link = 'connected';
  }, 1200);
}

export const module = () => MODULES[editor.setup.modules[editor.slot]];
export const playing = () => {
  const p = bank(editor).playing;
  return setting(p.sw, p.knobs, editor.setup.instrument);
};

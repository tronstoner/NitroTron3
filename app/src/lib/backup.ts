// The backup file: modules, settings and all sounds, exactly as the pedal stores them.
import { type Backup, isHex, readSound, SOUND_COUNT } from './link.ts';

const FORMAT = 'nitrotron3-backup', VERSION = 1;
export interface BackupFile extends Backup {
  format: string;
  version: number; /** ISO */
  saved: string;
  firmware: string;
}

export const toFile = (b: Backup, firmware: string, now: Date): string =>
  JSON.stringify(
    { format: FORMAT, version: VERSION, saved: now.toISOString(), firmware, setup: b.setup, sounds: b.sounds } satisfies BackupFile,
    null,
    1,
  );
const two = (n: number) => String(n).padStart(2, '0');
/** Local date and time, so it sorts by age. */
export const fileName = (d: Date) =>
  `nitrotron3-${d.getFullYear()}-${two(d.getMonth() + 1)}-${two(d.getDate())}-${two(d.getHours())}${two(d.getMinutes())}.json`;

export function fromFile(text: string): BackupFile {
  let f: BackupFile;
  try {
    f = JSON.parse(text);
  } catch {
    throw new Error('This file is not a backup.');
  }
  if (f?.format !== FORMAT) throw new Error('This file is not a backup.');
  if (f.version > VERSION) throw new Error('This backup comes from a newer version of the editor. Reload this page.');
  const complete = isHex(f.setup, 15) && Array.isArray(f.sounds) && f.sounds.length === SOUND_COUNT && f.sounds.every((s) => isHex(s, 40)) &&
    !isNaN(Date.parse(f.saved));
  if (!complete) throw new Error('This backup is damaged.');
  return f;
}
/** Number of saved presets in it. */
export const presetCount = (b: Backup) => b.sounds.filter((s, i) => i % 3 > 0 && readSound(s).valid).length;

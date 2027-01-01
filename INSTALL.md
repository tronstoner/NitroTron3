# Installing NitroTron3 firmware

| THE PEDAL | WHAT TO DO |
|---|---|
| **NitroTron3 with firmware 0.5 or newer** | [Install with the editor](#1-install-with-the-editor) |
| **NitroTron3 with firmware 0.4 or older** | [Install the bootloader](#2-install-the-daisy-bootloader-once), then install with the editor |
| **New Hothouse, or one with another firmware** | [Install the bootloader](#2-install-the-daisy-bootloader-once), then install with the editor |
| **Only the Daisy bootloader on it** | [Install with the editor](#1-install-with-the-editor). The pedal is in update mode as soon as it is switched on. |

An interrupted installation does not damage the pedal. It can always be repeated.

## 1. Install with the editor

Needed: Chrome, Edge, or Opera on a computer, and a USB data cable.

1. Open the [NitroTron3 editor](https://tronstoner.github.io/NitroTron3/editor/), page
   _Firmware and backup_.
2. Firmware 1.0 or newer: click _Connect_ and choose the pedal. Firmware 0.5 and new
   pedals cannot be connected: skip this step.
3. Click _Update_ and follow the steps.

**Windows:** if the list in the browser is empty, install the WinUSB driver once with
[Zadig](https://zadig.akeo.ie/).

The 24 presets of firmware 0.5 are not carried over.

## 2. Install the Daisy bootloader (once)

Firmware 0.5 and newer is started by the Electro-Smith Daisy bootloader. Each pedal needs
it once.

1. Start the update mode of the chip:
   - NitroTron3 0.4 or older: hold both footswitches for 2 seconds.
   - Many other Hothouse firmwares: hold the left footswitch for 2 seconds.
   - New pedal, or if nothing else works: open the enclosure. On the Daisy Seed, hold
     **BOOT**, press and release **RESET**, then release **BOOT**.
2. Open the [Electro-Smith Web Programmer](https://electro-smith.github.io/Programmer/),
   click **Connect** and choose the device. Then use **Flash Bootloader Image**.
   From a source checkout, `make program-boot` does the same.
3. Switch the pedal off and on. It now waits in update mode. Continue with
   [the editor](#1-install-with-the-editor); click _Update_ without connecting, then _Next_.

## 3. Install with dfu-util

For the command line (macOS: `brew install dfu-util`, Debian / Ubuntu:
`sudo apt install dfu-util`). Hold both footswitches for 2 seconds, then:

```sh
dfu-util -a 0 -s 0x90040000:leave -D NitroTron3-vX.Y.bin
```

The address `0x90040000` is required since firmware 0.5. The Daisy bootloader has to be on
the pedal and waiting: this does not work in the update mode of the chip (BOOT / RESET).

## 4. Back to firmware 0.5.1

Hold both footswitches for 2 seconds, open the
[updater for firmware 0.5](https://tronstoner.github.io/NitroTron3/updater/) and flash
v0.5.1. The presets of both versions are stored in different places.

## 5. Source code

NitroTron3 is licensed under GPL v3. Every release is tagged in the repository:

```sh
git clone --recurse-submodules https://github.com/tronstoner/NitroTron3.git
cd NitroTron3
git checkout vX.Y
make PEDAL=unified
make PEDAL=unified program-dfu
```

Before the first build, build the libraries; see `README.md`. Modified firmware is
installed in the same way: no keys, no signing. `THIRD_PARTY_LICENSES.md` in the release
holds the licenses of all bundled code.

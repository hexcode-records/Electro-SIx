# Electro Six

Electro Six is firmware for the M-VAVE FM-1 by dbcl Music. It has six independent drum synth voices, a 64-step sequencer with per-track lengths, and USB audio for the stereo mix and six individual tracks. Version 1.0 includes six wavetable banks with independent morph envelopes, twelve kits built from 72 curated Random sounds, and twelve matching grooves.

![Electro Six cover showing two people at a vintage computer terminal](docs/card.png)

## Install

Download the `.fwsc` and install it with an FM-1 updater. Back up your user kits before changing firmware. Electro Six 1.0 uses USB identity `FM-1_35810000`. The firmware and update loader recognise the Puya P25Q80 and the UCUN UC25HQ80. [Electro Six v1.0](https://github.com/hexcode-records/Electro-SIx/releases/tag/v1.0) · [German user guide](Firmware/electro-six-release/INSTALL.md) · [Return to stock firmware](https://thefirmwarehub.com/kb/)

## Factory sounds

Open RANDOM with two presses of **GLO** to generate one voice or a whole kit in **TIGHT** or **WIDE**. The WT TOM snare combines a tuned body, high-passed noise and overdrive. [Factory kits](Firmware/electro-six-release/FACTORY-KITS.md) · [Grooves](Firmware/electro-six-release/FACTORY-PATTERNS.md) · [Release history](Firmware/electro-six-release/RELEASE-NOTES.md)

## Source and credits

The Electro Six implementation, generators and tests are in [Firmware/electro-six-release](Firmware/electro-six-release). The repository includes the pinned Elixir base prepared for this build. Electro Six builds on [Elixir](https://github.com/dmajka/elixir) and [Felucca](https://github.com/hugelton/Felucca). [Build instructions](docs/BUILDING.md) · [GPL-3.0 license](LICENSE) · [Third-party notices](Firmware/elixir-six-release-upstream/NOTICE.md)

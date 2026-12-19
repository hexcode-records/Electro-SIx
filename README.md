# Electro Six

Electro Six is firmware for the M-VAVE FM-1 by dbcl Music. It has six independent drum synth voices, a 64-step sequencer with per-track lengths, and USB audio for the stereo mix and six individual tracks. Version 0.20.5 includes six wavetable banks with independent morph envelopes, twelve kits and grooves, and a Random page for sounds and effects.

![Electro Six cover showing two people at a vintage computer terminal](docs/card.png)

## Install

Download the `.fwsc` and install it with an FM-1 updater. Back up your user kits before changing firmware. Electro Six 0.20.5 uses USB identity `FM-1_35802005`. The firmware and update loader recognise the Puya P25Q80 and the UCUN UC25HQ80. [Electro Six 0.20.5](https://github.com/hexcode-records/Electro-SIx/releases/tag/v0.20.5) · [German user guide](Firmware/electro-six-release/INSTALL.md) · [Return to stock firmware](https://thefirmwarehub.com/kb/)

## Source and credits

The Electro Six implementation, generators and tests are in [Firmware/electro-six-release](Firmware/electro-six-release). The repository includes the pinned Elixir base prepared for this build. Electro Six builds on [Elixir](https://github.com/dmajka/elixir) and [Felucca](https://github.com/hugelton/Felucca). [Build instructions](docs/BUILDING.md) · [GPL-3.0 license](LICENSE) · [Third-party notices](Firmware/elixir-six-release-upstream/NOTICE.md)

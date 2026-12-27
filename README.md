# LPF - Simple LV2 Low Pass Filter

A simple LV2 plugin that implements a second-order (12 dB per octave) low-pass filter.

## Features
- Adjustable cutoff frequency
- Smooth filtering with minimal CPU usage
- Simple and clean implementation

## Building

To build the plugin, simply run:

```
make
```

### For 64-bit ARM Linux

Ubuntu's own ARM cross-compiler works (tested on Ubuntu 24.04):

```sh
sudo apt install make gcc-aarch64-linux-gnu lv2-dev
make clean
make CC=aarch64-linux-gnu-gcc STRIP=aarch64-linux-gnu-strip
```

This replaces any PC build in `lpf.lv2/`. Copy that directory to `~/.lv2/` on
the ARM computer. Built on Ubuntu 24.04, the plugin needs glibc 2.17 or newer
there.

## Installation

Copy the built `.lv2` directory to your LV2 plugin directory:

```
cp -r lpf.lv2 ~/.lv2/
```

or for system-wide installation:

```
sudo cp -r lpf.lv2 /usr/lib/lv2/
```

## Usage

Load the plugin in any LV2 compatible host such as Ardour, Carla, or Jalv.

## Status

Experimental. A plain LV2 plugin for Linux, not built for the LoopPad.

## License

Copyright (C) 2025 Robert Amstadt

This program is free software: you can redistribute it and/or modify it under
the terms of version 3 of the GNU General Public License, as published by the
Free Software Foundation. It comes with NO WARRANTY. See [LICENSE](LICENSE).

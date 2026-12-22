# Alder Lake Surface Optimized WhateverXe fork notes

> [!IMPORTANT]
> Use this version with [WhateverXe Graphics pkg 0.4.6](https://github.com/b00t0x/WhateverXe-Graphics/releases/tag/v0.4.6).

This fork contains the official WhateverXe 0.9.0 code plus:

1. **Graphics speed follows the load.** With `-disablegfxfirmware`, the official version asks for the highest graphics speed whenever the graphics chip is awake ([#176](https://github.com/b00t0x/WhateverXe/issues/176)). This fork picks the speed from how busy the graphics chip is. Written by [lucaseduardo1656](https://github.com/lucaseduardo1656), who tested it on an i5-1235U with the same iGPU (46a8). The `-wex-hostrps-max` boot-arg brings back the old behavior.
2. **USB-C monitors plugged in after startup.** Apple's driver asks a new monitor for its data for about 0.15 seconds and then gives up. USB-C to HDMI cables and adapters can need longer to start. This fork asks again once a second, up to 5 times, like Linux does.
3. **120 Hz panels.** The official version allows one pixel per display clock tick, but this hardware handles two ([#182](https://github.com/b00t0x/WhateverXe/issues/182)). The Surface Pro 9 needs 715.2 MHz at 120 Hz and was refused above 652.8 MHz. Found by [small-jp](https://github.com/small-jp), code from [coolchenK](https://github.com/coolchenK).
4. **Garbled pointer.** When the pointer changed size (another pointer type on a HiDPI screen, or shaking it to find it), the driver switched back to the previous pointer image but read it with the new size. The queued update now uses the image that is active. The new image and its new position also reach the screen together; before, the image was shown at the old position for at least one frame. While the pointer grows, a new image is no longer drawn into the buffer that is about to be displayed. When it gets too big for the hardware (256x256), the old hardware pointer is hidden. Known problem: while the pointer grows, a small piece can still show for a moment.
5. **Backlight smoother** (off by default), see below. It now makes the same steps as WhateverGreen's: it starts at the level the panel really has, always uses the full number of steps, and finishes before the panel turns off.

## Changes since the 0.8.2 version of this fork

The two eDP hand-off commits by [Thatisjigen](https://github.com/Thatisjigen) and the TRANS_DDI_FUNC_CTL2 change are gone. The official 0.9.0 starts the Surface Pro 9 panel without them.

## Made for

| Device model | Hardware | Software |
| --- | --- | --- |
| Surface Pro 9 | i7-1265U, iGPU 46a8 revision 000c, 2880x1920 eDP | macOS 26.7.1, OpenCore 1.0.8, WhateverXe Graphics 0.4.6 pkg |

Other machines and other macOS versions are not tested.

## Expected result

Preflight passes, Metal 2, 1536 MB VRAM.

120 Hz works. At startup the link training of the built-in screen sometimes failed at 120 Hz; it is now repeated up to 5 times. Every startup since then worked, but that is only a few.

## Enable and customize the behavior of the backlight smoother to improve your experience

This backlight smoother implementation follows the behavior of the implementation found in [acidanthera's WhateverGreen kext](https://github.com/acidanthera/WhateverGreen). You can use the instructions from the WhateverGreen [FAQ.IntelHD.en.md](https://github.com/acidanthera/WhateverGreen/blob/master/Manual/FAQ.IntelHD.en.md#customize-the-behavior-of-the-backlight-smoother-to-improve-your-experience), but keep in mind that the boot-arg for enabling the backlight smoother is `-wex-bls`. The properties are the same. `backlight-smoother-threshold`, `-lowerbound` and `-upperbound` are values of the brightness register, so their range depends on the panel.

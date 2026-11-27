# Porting notes

Technical notes for developers. They describe the problems met while bringing
Tux Racer (an OpenGL 1.x + SDL 1.2 + Tcl game from 2001) to the Wii with devkitPro,
SDL-wii and OpenGX.

Each problem below worked fine in the Dolphin emulator but broke on a real Wii, so
always test on real hardware.

## Blank screen: UI geometry on the far plane

**Symptom:** on a real Wii the menus were an empty blue screen, but music played and
input worked. In Dolphin everything was visible.

**Cause:** the game sets up its 2D interface with `glOrtho(0, w, 0, h, -1, 1)` followed by
`glTranslatef(x, y, -1)`, which puts every vertex exactly on the far clipping plane.
Dolphin keeps that geometry, while the real GX hardware clips it away.

**Fix:** `glOrtho` is wrapped (`port/wii/wii_gl.c`) to widen the near/far range by 1%.

## Course loading that seemed to freeze: row-by-row file reads

**Symptom:** the loading screen never finished on a real Wii.

**Cause:** the SGI `.rgb` image loader (`image.c`) calls `fseek` and `fread` for every
row of every image. That costs almost nothing in Dolphin, but on a real SD card it is
slow enough to make loading look frozen.

**Fix:** images are read into RAM in one go and parsed from memory
(`wii_fopen_mem` in `port/wii/wii_sys.c`).

## Stutter: writing to the SD card stalls the game

Each write to the SD card that is synced to disk takes tens of milliseconds on real
hardware. Debug logging every button press or slow frame caused visible hitches.
Release builds therefore only write a log at load time, or if a watchdog thread sees
that the game has stopped making progress.

## Quitting to a black screen

`SDL_Quit()` and `Mix_CloseAudio()` never return on the Wii. When quitting, the game
now saves its settings, stops audio DMA and video itself, unmounts the SD card and
returns to the loader (`wii_exit` in `port/wii/wii_sys.c`).

## Other notes

- OpenGX does not provide `glLockArraysEXT`, but SDL-wii's `SDL_GL_GetProcAddress`
  does not return NULL for it, so the extension lookup is disabled on the Wii.
- OpenGX does not implement `glGetTexLevelParameteriv`. Texture sizes are tracked by
  wrapping `glBindTexture` and `glTexImage2D`.
- Mipmaps are disabled for UI textures: OpenGX showed the lowest mip level for them.
- The Tcl 8.3 C API used by the game is reimplemented on top of Jim Tcl
  (`port/tclcompat/`). Data `.tcl` files must use LF line endings.

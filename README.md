# Tux Racer for Wii (unofficial port)

An unofficial Wii homebrew port of **Tux Racer 0.61**, the free 3D racing game
where Tux the penguin slides down snowy mountains and collects herring.

This is the original 2001 open-source release by Sunspire Studios (GPL v2), with
its courses, music and Tcl scripts, running natively on the Wii through
[OpenGX](https://github.com/devkitPro/opengx) and SDL.

It is not affiliated with Sunspire Studios or with Nintendo.

## Install

1. Download `TuxRacer-Wii-0.61-wii1.zip` from the Releases page.
2. Extract it to the root of your SD card. You should get `apps/tuxracer/`.
3. Launch **Tux Racer** from the Homebrew Channel.

Options and saved progress are kept in `sd:/apps/tuxracer/.tuxracer/`.

## Controls

| | Wii Remote (sideways) | Wii Remote + Nunchuk | GameCube controller |
|---|---|---|---|
| Steer | Tilt | Stick | Stick |
| Paddle | 2 | A | A |
| Brake | 1 | B | B |
| Jump | A | Z | X |
| Tricks | B | C | Y |
| Pause | + | + | Start |
| Back / quit | HOME | HOME | |

In menus, point and press A, or use the D-Pad with 2 / A.

## Building from source

You need [devkitPro](https://devkitpro.org/wiki/Getting_Started) with these packages:

```
dkp-pacman -S wii-dev wii-sdl wii-sdl_mixer wii-opengx wii-glu \
              ppc-libvorbis ppc-libogg ppc-libmodplug ppc-libmad
```

Then, from a devkitPro shell:

```
cd port
./build.sh
```

This produces `port/tuxracer.dol`. Copy it to `sd:/apps/tuxracer/boot.dol`
together with the game's `data/` folder, `meta.xml` and `icon.png` (all found in the release zip).

### Source layout

| Path | Contents |
|---|---|
| `src/tuxracer-0.61/` | Tux Racer 0.61 source with the Wii changes applied |
| `tuxracer-0.61-wii.patch` | Every change made to the original Tux Racer source |
| `port/` | Wii glue code: Makefile, Wii input, GL wrappers, SD card and system shims |
| `port/tclcompat/` | Implements the Tcl 8.3 C API that the game uses, on top of Jim Tcl |
| `jimtcl/` | Jim Tcl source (commit 2f8e155) |

## What was changed for the Wii

The game plays the same as the original PC version: same courses, music, modes and
graphics. The changes are only what the Wii needs:

- **Controls** were added for the Wii Remote, Nunchuk and GameCube controller.
  The original game only supported a keyboard and mouse.
- **Graphics** go through OpenGX, a library that translates the game's PC graphics
  calls into ones the Wii understands.
- **Scripts**: the game describes its courses and menus in the Tcl scripting language,
  which has no Wii version. A small compatible engine (Jim Tcl) runs them instead.
- **A few bugs** that only appeared on a real console, not in the Dolphin emulator,
  were fixed. These included a blank blue screen, course loading that seemed to freeze,
  and quitting to a black screen.

Developers porting other OpenGL games to the Wii may find the technical details in
[PORTING_NOTES.md](PORTING_NOTES.md) useful.

## Credits

- **Tux Racer**: Jasmin F. Patry and Sunspire Studios (1999–2001).
- **Music**: Joseph Toscano.
- **Jim Tcl**: Steve Bennett, Salvatore Sanfilippo and contributors.
- **OpenGX**: David Guillen Fandos, Alberto Mardegan and contributors.
- **devkitPro, libogc, SDL Wii port**: the devkitPro team and contributors.
- **Wii port**: made with the help of an AI assistant (Claude).

## License

GNU General Public License v2. See `LICENSE`. Third-party components and their
licenses are listed in `licenses/THIRD_PARTY.md`.

"Tux Racer" is a trademark of Jasmin F. Patry. Wii is a trademark of Nintendo.
This project is not endorsed by either.

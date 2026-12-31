# FC 27 60 fps mod on Switch 2

[Español](README.es.md)

<img src="docs/menu.png" alt="The mod's menu with the default settings" width="432">

A mod for [kaiHEN](https://github.com/ouncebrew/kaihen) that raises FC 27 on Switch 2 to 60 fps and lets you change the resolution, up to 4K on a TV. Without the mod, matches run at 30 fps and the output is 1080p, both docked and in handheld mode.

- **At 60 fps:** matches, set pieces and skill games.
- **At 30 fps by default:** menus, replays and cutscenes. You can raise them to 60 in the mod's menu, but they don't hold it unless you lower the internal resolution.

## What you need

- FC 27 for Switch 2, **version 1.8f** (title ID `0400CE0025D42000`). On any other version, the mod changes no setting and shows no menu.
- kaiHEN.
- SeedSwap, unless you install the mod by hand.

## Installation

Before you start, back up your save, for example with [JKSV-NS2](https://github.com/Aster145/JKSV-NS2).

### With SeedSwap

1. Download the zip from [Releases](../../releases/latest) and extract it to the root of the SD card. The mod must end up in `SD:/switch/seedswap/mods/0400CE0025D42000/FC27-60fps/`.
2. In SeedSwap, open **Mods** and choose FC 27. Turn off any other mod that has an `exefs/subsdk9` file.
3. Press **A** to turn on `FC27-60fps` and **X** to put it in the game.

To remove it, turn it off in the same place and press **X** again.

### By hand (untested)

Copy `subsdk9` from the zip to `SD:/kaihen/contents/0400CE0025D42000/exefs/subsdk9`. To remove it, delete that file; delete it too before you install the mod with SeedSwap.

## In-game menu

Press both sticks at once to open it. The D-pad picks and changes a setting, and **B** closes the menu. Changes apply right away, but they **are not saved**: when you close the game, the defaults come back.

| Setting | What it does | Default |
|---|---|---|
| Match | Frame rate limit of the match: 120, 60, 40 or 30. | 60 fps |
| Menus/replays | Frame rate limit of menus, replays and cutscenes. | 30 fps |
| Screen | 60 or 120 Hz screen. The 120 and 40 fps limits need 120 Hz. | 60 Hz |
| VRR | Allows VRR or turns it off. It only works in handheld mode. | On |
| TV output | Size of the picture sent to the TV: 1080p, 1440p or 4K. It is always 1080p in handheld mode. | 1440p |
| Internal res. | Size at which the game draws before the picture is enlarged to the output size. `Auto` adjusts it to the load. | Auto |
| DLSS | Draws smaller and rebuilds the picture up to the output size. While it is on, it sets the internal resolution. | Off |
| DLSS model | `J` and `K` are the newest models; `I (light)` is the lightest one. | Default |
| FPS counter | Keeps the frame rate and the internal resolution on screen. | Off |

On a TV, 120 Hz needs the console's "120 Hz Output" option and an output of 1440p at most.

### DLSS (experimental)

| Profile | 1080p output | 1440p output | 4K output |
|---|---|---|---|
| `DLAA` | 1920x1080 | 2560x1440 | 3840x2160 |
| `Quality` | 1517x853 | 2022x1137 | 3033x1706 |
| `Balanced` | 1114x626 | 1485x835 | 2227x1253 |
| `Performance` | 960x540 | 1280x720 | 1920x1080 |
| `Ultra perf.` | 640x360 | 853x480 | 1280x720 |

The table shows the size at which the game draws. DLSS improves the picture, but it also takes GPU time, mostly at 4K: if the frame rate drops, pick a lower profile or output.

In my tests it improves the picture slightly, but it isn't a radical change. If you can run more measured tests and report them, that would be great.

## Performance

- **Docked:** 60 fps with 1080p or 1440p output, but with `Internal res.` on `Auto`.
- **Handheld:** 60 fps with `Internal res.` on `Auto`. You can also play at 1080p with 40 fps, 120 Hz and VRR. My impression is that it looks sharper, but less smooth than at 60.

To hold 60 fps when `Internal res.` is on `Auto`, the game lowers the internal resolution in demanding moments.

## How it works

The mod is a module (`subsdk9`) that kaiHEN loads next to the game. It doesn't patch the game's code: it changes its frame rate, resolution and DLSS settings while it runs, and draws the menu on top of the picture. It uses about 41 MB of memory, almost all of it for the DLSS models.

## Credits

- [SeedSwap](https://github.com/Hinoaaaaaf212/SeedSwap): `tools/module.ld` and `tools/nso_plain.py`.
- [nx2-imgui](https://github.com/capibawa/nx2-imgui), for showing how to draw with NVN inside of a game.
- [font8x8](https://github.com/dhepper/font8x8) by Daniel Hepper: the menu's font (public domain).
- [nxnative](https://github.com/seedds/nxnative), for its notes on the frame rate limits of the Switch 1 version.

## License

[GPL-2.0](LICENSE). Unofficial project, not affiliated with EA, Nintendo or FIFA.

# FC 27 60 fps mod on Switch 2

[Español](README.es.md)

A mod for [kaiHEN](https://github.com/ouncebrew/kaihen) that unlocks the frame rate of FC 27 on Switch 2 to 60 fps.

Improved to 60 fps:

- Matches
- Set pieces
- Skill games

Not changed (for now):

- Menus and kit selection
- Replays and highlights
- Tunnel, line-ups, celebrations and other cutscenes

## What you need

- FC 27 for Switch 2; title ID `0400CE0025D42000`; **version 1.8f**.
- kaiHEN.
- SeedSwap, unless you install the mod by hand.

On any other version of the game the mod does nothing. It checks the game's build ID first
(`59F0C969E2D73B5AFDB899D5D4B7789D490BDD24`).

## Installation

### With SeedSwap

1. Back up your save if you want to, as a precaution (**[JKSV-NS2](https://github.com/Aster145/JKSV-NS2)**).
2. Download `FC27-60fps-0.1.zip` from [Releases](../../releases/latest). The mod has to end up in
   `SD:/switch/seedswap/mods/0400CE0025D42000/FC27-60fps/`.
3. In SeedSwap, open **Mods** and pick FC 27. Press **A** to turn on `FC27-60fps`, then **X** to put it in the game.
   Turn off any other FC 27 mod that has an `exefs/subsdk9` file.

To remove it, turn it off in the same place and press **X** again.

### By hand

This may work too, but I haven't tested it.

1. Back up your save.
2. Copy `subsdk9` from the zip to `SD:/kaihen/contents/0400CE0025D42000/exefs/subsdk9`.
3. Start the game.

To remove it, delete that file. Delete it too before you install the mod with SeedSwap, which doesn't replace it.

## Performance

In my experimental tests I got 59.79 fps on average over 50 seconds of play, but in general it runs at a locked 60 fps and I had no problems. I checked handheld mode by eye, without measuring it, and it also runs at 60 fps.

The game's dynamic resolution now aims for 16 ms per frame instead of 33 ms, so the image can look a bit softer in demanding moments.

## How it works

The mod is a module (`subsdk9`) that kaiHEN loads next to the game's code. While you play, it sets the display interval to 1, the frame limiter to 60 and the GPU time target to 16 ms.

## Credits

- [SeedSwap](https://github.com/Hinoaaaaaf212/SeedSwap): `tools/module.ld` and `tools/nso_plain.py`.
- [nxnative](https://github.com/seedds/nxnative), for its notes on the frame rate limits of the Switch 1 version.

## License

[GPL-2.0](LICENSE). Unofficial project, not affiliated with EA, Nintendo or FIFA.

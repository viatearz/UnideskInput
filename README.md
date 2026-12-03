# UnideskInput

A mod plugin that activates the built-in PC mode in Unity mobile games and
provides full keyboard and mouse support, designed primarily for iOS games
running through PlayCover on macOS.

> Parts of the code are iOS-compatible, but this repository does not provide full
> support for iOS users.

> Using any mod plugin carries a risk of an account ban. Use at your own risk.

## Usage

1. Use PlayCover 4.0 or the Nightly build.
2. Download the dylib from the releases.
3. Right-click the game in PlayCover, open the "Misc" settings, find
   "Custom Plugin", and click "Add…" to select the downloaded dylib.

Press `Command` + `,` to open the plugin settings.

## Supported games

| Game | Instructions |
|---|---|
| Arknights | — |
| Arknights: Endfield | [View](GAME_NOTES.md#arknights-endfield) |
| Azur Promilia | — |
| Genshin Impact | — |
| Honkai: Star Rail | — |
| Lumin: Echo of Spacetime | [View](GAME_NOTES.md#lumin-echo-of-spacetime) |
| NIKKE | [View](GAME_NOTES.md#nikke) |
| Zenless Zone Zero | [View](GAME_NOTES.md#zenless-zone-zero) |

Extra steps and known issues for each game are documented in
[GAME_NOTES.md](GAME_NOTES.md).

## Building

```bash
./build.sh
```

## About libil2cpp.a

The library involves game reverse engineering, so it stays closed source to
avoid abuse.

## License

[MIT](LICENSE)

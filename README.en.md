<div align="center">

<img src="app/icons/128x128.png" width="72" alt="SkinLab">

# SkinLab

**A learning project on how the League of Legends client organizes character data and refreshes models**

[![CI](https://github.com/wty92911/skinlab/actions/workflows/ci.yml/badge.svg)](https://github.com/wty92911/skinlab/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/wty92911/skinlab?include_prereleases&label=release)](https://github.com/wty92911/skinlab/releases)
[![License: PolyForm Noncommercial](https://img.shields.io/badge/license-PolyForm%20Noncommercial%201.0.0-c96442)](LICENSE)

[简体中文](README.md) · English

<img src="docs/images/screenshot.jpg" width="760" alt="SkinLab UI (light / dark)">

</div>

> [!WARNING]
> - SkinLab is a personal learning and research project with public source. It is **not a commercial skin changer and offers no paid service**.
> - Visual changes are local to your machine; other players do not see them.
> - Modifying game memory **violates the League of Legends terms of service and may get your account penalized**. There is **no guarantee against bans**; you use it at your own risk.
> - If you like a skin, **please buy it in the official store** to support the game's developers.
> - **Commercial use is prohibited** (see [License](#license)).
> - Not affiliated with, endorsed by, or sponsored by Riot Games or Tencent. Game names and art belong to their respective owners.

## Features

- **Experimental camera zoom** starts off each session. Check the camera zoom box in the footer to zoom out with the mouse wheel. Uncheck it to restore the limit. Closing SkinLab also attempts to restore it. An unsupported camera signature leaves skin selection available. The actual camera behavior still needs practice-mode validation. Changing the zoom limit may affect fair play and put your account at risk.

- Detects the current champion automatically once a match loads.
- Skins shown as art cards with search and rarity filters; click to apply locally, one click to restore.
- Chromas: cards show color dots and a count. Selecting the skin unfolds a swatch row under the champion card; hover to preview the model (when the website has one), click to apply. Chromas have their own skin numbers and use the same update path.
- Ultimate forms: adapted ultimate skins get a form switcher under the champion card once applied.
- Weapons and Valor: Battle Queen Katarina and MVP T1 Miss Fortune display their weapons correctly. Quinn's Valor follows the selected skin during R flight, including after landing and casting R again.
- DJ Sona Ultimate Remix: initializes its form configuration, restoring Q/W/E effects as confirmed in practice mode. Switching between its three themed forms still needs adaptation.
- Transformations and summons: adapted forms for Nidalee, Elise, Gnar, Shyvana and Kled follow skin changes. Teemo's mushrooms, Orianna's ball and supported summons such as Malzahar's voidlings share the update and restoration flow. Orianna's model layer while the ball is detached also follows the selected skin.
- Resolves the running game's code features and champion data when connecting. Compatible small updates can connect without waiting for a version allowlist update.
- Remembers the last successfully selected skin or chroma for each champion and applies it in the next match. Closing the app restores this match's original skin while keeping the choice; explicitly restoring clears that champion's saved choice.
- Restores the original skin and stops the session when the window closes. After a clean stop, reopening reconnects to the same match. <kbd>Insert</kbd> shows/hides the window.
- Runs as a single instance. Launching it again shows the existing window and a notice instead of starting another session.

Elementalist Lux offers ten elemental forms, switched manually under the champion card after applying the skin. Catalog skins and chromas are directly selectable; cards show rarity, chroma counts and available forms.

Special behavior is adapted and verified per mechanism; a selectable catalog entry does not imply full support for every effect. MVP T1 Miss Fortune's automatic post-R weapon cycling and three W effect variants remain pending. See the [adaptation guide](docs/ADAPTATION.md) and [TODO](docs/TODO.md) for current coverage and limitations.

Skin refreshes now skip resource notifications that reload spell slots, reducing interference with cooldown displays and evolved or weapon-swapped abilities. Kha'Zix and Aphelios still need practice-mode regression checks. Persistent effects, such as an existing Malzahar passive shield, may temporarily retain their previous appearance.

## Download

Get `SkinLab_*_x64-setup.exe` from [Releases](https://github.com/wty92911/skinlab/releases). Each release highlights the currently verified game build, catalog version and changes, with `SHA256SUMS.txt`. The installer is unsigned and needs administrator rights; some security software may flag it because it loads a component into the game process.

Currently verified game build: **16.23.843.7614 (CN)**. Compatible small updates can connect through runtime code and champion data resolution without a version allowlist update.

Connection validation for 16.24.845.8005 is fixed; Kha'Zix skin selection has succeeded on the frame thread. Restoration and evolution visuals still await practice-mode verification.

Requires **Windows 11 x64**. **Windows 10 does not work**, based on previous testing.

## Build from source

Requires Rust stable 1.90+ (MSVC), x64 MinGW-w64 g++ and Node.js.

```powershell
cargo xtask native     # native components into out/session/
cargo xtask verify     # end-to-end check against SkinLab's own WARP window
cargo run -p skinlab
```

PowerShell users can also run `scripts/build-session.ps1`, which delegates to the same native build. Use `-Bundle session-dev1` while an existing match holds an older DLL; development runs and `cargo xtask verify` use the bundle selected by `out/current.json`. Installer builds use `out/session/`.

To update a debug build in the same match, close SkinLab normally and confirm restoration, build a new bundle, run `cargo xtask verify`, then restart the development app. Compatible frame-bridge interfaces transfer session callbacks on the original frame thread while keeping old DLLs resident. An incompatible interface or incomplete restoration requires a new match; see the adaptation guide.

Windows development builds inherit the terminal's permissions; use an administrator terminal when connecting to the game. Release builds still request administrator rights at launch.

On macOS/Linux, `cargo run -p skinlab` starts a demo mode with an in-memory backend for UI work. See [CONTRIBUTING.md](CONTRIBUTING.md) (Chinese) and [`docs/ADAPTATION.md`](docs/ADAPTATION.md) for adapting to new game builds.

## License

[PolyForm Noncommercial License 1.0.0](LICENSE): source is available for learning, research and personal noncommercial use; **any commercial use is prohibited**. Keep the `Required Notice:` lines from `LICENSE` when redistributing. Because it restricts commercial use, this is source-available rather than OSI open source.

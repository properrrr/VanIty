<p align="center">
  <img src="VanIty-Logo.png" width="420" alt="VanIty by Proper — three Leonida license plates">
</p>

# VanIty
### by Proper

Custom license plates for GTA VI on VODKA.

VanIty is a lightweight ASI plugin that lets you personalize your vehicle's license plate through a custom, Leonida-inspired editor.

> [!IMPORTANT]
> **VanIty requires the [VISE plugin loader](https://github.com/letilav0/VISE/releases).** The VISE trainer menu is optional. You can keep using Kerosene as your trainer.

## 📥 Download VanIty

**[Download VanIty for Windows — GitHub Releases](https://github.com/properrrr/VanIty/releases)**

> [!TIP]
> In the chosen release's **Assets** section, download the player ZIP named `VanIty-vX.X.X.zip` (for example, `VanIty-v0.3.2.zip` when available). **Do not download** `VanIty-vX.X.X-Source.zip`, `Source code (zip)`, or `Source code (tar.gz)` unless you want to build the plugin yourself.

[Source code](src/) · [Build instructions](BUILD.md) · [Usage terms](NOTICE.md)

## Features

- Custom plate text (up to 8 characters, including spaces)
- Borderless plate editor with live character counter
- Save notifications and automatic plate restoration

## Requirements

- GTA VI running on VODKA
- VISE plugin loader installed and working
- Windows; borderless or windowed mode recommended

Developed for VODKA 0.7.7. Compatibility with other builds is not guaranteed.

## Installation

1. Close the game. If you haven’t installed the VISE plugin loader yet, install it in your VODKA runner folder first.
2. Download the player ZIP from the release's **Assets** section (not a source archive).
3. Extract the ZIP and place `plugins/VanIty.asi` in your existing VODKA `plugins` folder. Replace the previous `VanIty.asi` if prompted; do not create a nested `plugins/plugins` folder.
4. Launch the game and enter a vehicle.

When updating, retain `VanIty.ini` to preserve saved plates.

## Controls

| Key | Action |
| --- | --- |
| F8 | Open plate editor |
| Ctrl + Shift + V | Alternate editor shortcut |
| Enter | Apply and save |
| Escape | Cancel |

## Plate persistence

VanIty stores custom plates locally in `plugins/VanIty.ini`. Restoration uses the vehicle model and plate identity. A newly spawned vehicle with a different random plate may not be recognized as the original vehicle. Persistence across full game restarts is still being tested.

## Troubleshooting

- If a plate fails to apply or save, try inserting a space between letters and numbers (for example, `ABC123` → `ABC 123`).
- If the editor does not open, verify that VISE is loading the plugin and try the alternate shortcut.
- Use borderless or windowed mode if the editor is not visible.
- When reporting a bug, include your VODKA and VISE versions, game build, VanIty version and `VanIty.log` (if available).

## Release status

**v0.3.1 — Preview / test build**

Custom GUI, Proper branding, and generalized plate-saving guidance. The latest text patch and restart persistence require further in-game verification.

## Disclaimer

Unofficial, community-made modification. Not affiliated with or endorsed by Rockstar Games or Take-Two Interactive. Intended for offline single-player use. Back up your saves before installing mods. No game files are included.

**Created by Proper.**

<p align="center">
  <img src="VanIty-Logo.png" width="850" alt="VanIty by Proper — Custom Plate Editor">
</p>

# VanIty
### by Proper

VanIty is a lightweight custom license plate editor for GTA VI on VODKA. Choose a custom registration, select a state and plate design, and save your preferences per vehicle.

<p align="center">
  <img src="assets/VanIty-editor.webp" width="536" alt="VanIty editor preview showing a Massachusetts plate">
</p>
<p align="center"><sub>VanIty editor showing the Massachusetts Standard plate.</sub></p>

## 📥 Download VanIty

**[Download VanIty for Windows — GitHub Releases](https://github.com/properrrr/VanIty/releases)**

> [!TIP]
> Players should download the **VanIty-vX.X.X.zip** file in the release's Assets section (for v0.5.0, **VanIty-v0.5.0.zip**). Do not download the automatic Source code (zip) or Source code (tar.gz) archives; those are for developers.

[Source code](src/) · [Build instructions](BUILD.md) · [Usage terms](NOTICE.md) · [Plate artwork credits](assets/Texture-Provenance.csv)

## What’s new in v0.5.0

- Florida now includes Standard and Endless Summer. Endless Summer shifts lettering toward the right when space permits.
- Leading spaces on custom designs adjust the display without changing the saved registration.
- Parked cars retry restoration during loading, then return to normal scanning after a successful restoration.
- Old `BOB  RU` placeholder profiles no longer block a unique saved registration. Recovery requires a matching stored vehicle copy.
- Some dual-plate vehicles may still update only one plate. Front plate removal is not included.

## Features

- 50 US states and 52 plate designs, including Massachusetts Standard and 250th Anniversary.
- Custom registration text, up to 8 characters, rendered with the game's native lettering.
- Automatic, Dark and White lettering choices, including a fix for vanilla plate styles that previously ignored the selected color.
- State and design selectors with style counts and smooth keyboard/mouse navigation.
- Automatic plate and design restoration for matching saved vehicles, including parked restoration.
- Gameplay input protection while editing: typing F does not exit the vehicle and typing V no longer opens the map. Normal controls resume when the editor closes.
- Lightweight idle and rendering paths, with no extra per-frame vehicle scans.

## Requirements

- Windows x64
- VODKA with game build 1.0.2.1
- [VISE plugin loader](https://github.com/letilav0/VISE/releases) (the trainer menu is optional; you may continue using Kerosene)
- Borderless or windowed mode recommended

Other builds are not guaranteed to be compatible.

## Installation

1. Fully close VODKA.
2. Install VISE if needed.
3. Download the player ZIP from Releases.
4. Extract into the VODKA root, merging the included `plugins` folder. Allow replacement of VanIty.asi and the supplied plate collection. Do not create a nested plugins folder.
5. Leave your existing `plugins/VanIty.ini` and VISE files in place. Back up any custom plate artwork or catalog before upgrading.
6. Launch, sit in the driver's seat, and press F8.

**Updating from v0.4.x?** Install the full player package for the updated catalog and Florida artwork. Keep your INI.

## Controls

| Key | Action |
| --- | --- |
| F8 or Ctrl + Shift + V | Open editor |
| Home | State selector |
| End | Design selector |
| Up / Down or mouse wheel | Move one row |
| Page Up / Down | Move 11 rows |
| Enter | Confirm a selection; apply and save in main editor |
| Esc | Back or cancel |

## Plate persistence

VanIty stores text, design, spacing and lettering preferences in `plugins/VanIty.ini`. Matching uses the model and plate identity, not model alone. A randomized replacement vehicle may not match the original vehicle. Original (game) restores the native plate design.

## Troubleshooting

- Verify VISE loads the plugin and try Ctrl + Shift + V if F8 is occupied.
- If a plate fails to apply, try inserting a space between letters and digits.
- Use borderless or windowed mode if the editor is not visible.
- Include your VODKA, VISE and VanIty versions, the game build and `plugins/VanIty.log` in [bug reports](https://github.com/properrrr/VanIty/issues).

## Credits

Created by Proper. Thanks to [c4k3ss](https://github.com/c4k3ss/GTA-VI-Plate-Fix) for documenting the placeholder issue. VanIty handles recovery independently.

Plate imagery is credited in the downloadable README and [source reference index](assets/Texture-Provenance.csv); the artwork retains its respective rights. VISE SDK portions are licensed under the upstream [MIT license](VISE-LICENSE.txt).

Unofficial community-made mod; not affiliated with Rockstar Games or Take-Two Interactive. Intended for offline single-player use. Back up your saves. No original game assets are included.

<p align="center">
  <img src="VanIty-Logo.png" width="850" alt="VanIty by Proper — Custom Plate Editor">
</p>

# VanIty
### by Proper

> [!IMPORTANT]
> **Press Home to open or close VanIty.** Home replaced F8 to avoid mod conflicts. In v0.5.2, press **Page Up** from the editor to choose a state. Closing with Home discards unsaved edits.

VanIty is a lightweight custom license plate editor for GTA VI on VODKA. Choose a custom registration, select a state and plate design, and save your preferences per vehicle.

<p align="center">
  <img src="assets/VanIty-editor.webp" width="536" alt="VanIty editor preview showing a Massachusetts plate">
</p>
<p align="center"><sub>VanIty editor showing the Massachusetts Standard plate.</sub></p>

## 📥 Download VanIty

**[Download VanIty for Windows — GitHub Releases](https://github.com/properrrr/VanIty/releases)**

> [!TIP]
> Download **VanIty-v0.5.2.zip** from the release assets for the plugin and all 52 plate designs. The source archives are for developers.

[Source code](src/) · [Build instructions](BUILD.md) · [Usage terms](NOTICE.md) · [Plate artwork credits](assets/Texture-Provenance.csv)

## VanIty v0.5.2

### Improvements
- Added VI-Stance compatibility to preserve saved suspension settings and Air Lift presets when changing registrations.
- Improved parked vehicle plate restoration before entering vehicles.
- Fixed conflicting registration histories preventing saved plate designs from loading.
- Optimized plate rendering and reduced background processing while driving.

### Updated Controls
- **Home** — Open and close VanIty.
- **Page Up** — Open state selection from the main editor.
- **End** — Open design selection.
- **Ctrl + Shift + V** — Alternative opening shortcut.

### Installation
Extract into your VODKA directory and replace existing files when prompted. Keep your existing VanIty.ini to preserve saved plates.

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

## Detailed installation instructions

1. Fully close VODKA.
2. Install VISE if needed.
3. Download the player ZIP from Releases.
4. Extract into the VODKA root, merging the included `plugins` folder. Allow replacement of VanIty.asi and the supplied plate collection. Do not create a nested plugins folder.
5. Leave your existing `plugins/VanIty.ini` and VISE files in place. Back up any custom plate artwork or catalog before upgrading.
6. Launch, sit in the driver's seat, and press Home.

**Updating from v0.4.x?** Install the full player package for the updated catalog and Florida artwork. Keep your INI.

## Controls

| Key | Action |
| --- | --- |
| Home | Open or close the editor without applying unsaved changes |
| Ctrl + Shift + V | Alternate shortcut to open the editor |
| Page Up in the main editor | Open States |
| End | Design selector |
| Up / Down or mouse wheel | Move one row |
| Page Up / Down in a list | Move 11 rows |
| Enter | Confirm a selection or apply and save in main editor |
| Esc | Back or cancel |

## Plate persistence

VanIty stores text, design and lettering preferences in `plugins/VanIty.ini`. Matching uses the model and plate identity, not model alone. A randomized replacement vehicle may not match the original vehicle. Original (game) restores the native plate design.

## Troubleshooting

- Verify VISE loads the plugin and try Ctrl + Shift + V if Home is occupied.
- If a plate fails to apply, try inserting a space between letters and digits.
- Use borderless or windowed mode if the editor is not visible.
- Include your VODKA, VISE and VanIty versions, the game build and `plugins/VanIty.log` in [bug reports](https://github.com/properrrr/VanIty/issues).

## Credits

Created by Proper. Thanks to [c4k3ss](https://github.com/c4k3ss/GTA-VI-Plate-Fix) for documenting the placeholder issue. VanIty handles recovery independently.

Plate imagery is credited in the downloadable README and [source reference index](assets/Texture-Provenance.csv); the artwork retains its respective rights. VISE SDK portions are licensed under the upstream [MIT license](VISE-LICENSE.txt).

Unofficial community-made mod; not affiliated with Rockstar Games or Take-Two Interactive. Intended for offline single-player use. Back up your saves. No original game assets are included.

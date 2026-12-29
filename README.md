<p align="center">
  <img src="VanIty-Logo.png" width="850" alt="VanIty by Proper — Custom Plate Editor">
</p>

# VanIty
### by Proper

> [!IMPORTANT]
> **Press Home to open or close VanIty.** Home replaced F8 to avoid mod conflicts. Press **Page Up** from the editor to choose a state. Closing with Home discards unsaved edits.

VanIty is a lightweight custom license plate editor for GTA VI on VODKA. Choose the text displayed on your plate, select a state and plate design, and save your preferences per vehicle.

<p align="center">
  <img src="assets/VanIty-editor.webp" width="536" alt="VanIty editor preview showing a Massachusetts plate">
</p>
<p align="center"><sub>VanIty editor showing the Massachusetts Standard plate.</sub></p>

## 📥 Download VanIty

**[Download VanIty for Windows — GitHub Releases](https://github.com/properrrr/VanIty/releases)**

> [!TIP]
> Download **VanIty-v0.6.0.zip** from the release assets for the plugin and all 52 plate designs. The source archives are for developers.

For the exact v0.6.0 source and build instructions, use **VanIty-v0.6.0-Source.zip** or **VanIty-v0.6.0-Source.tar.gz** from the release assets.

## VanIty v0.6.0

### Improvements
- Introduced a new visual plate system that preserves the vehicle's underlying registration.
- Improved VI-Stance compatibility to prevent wheel sizing and suspension changes when editing plates.
- Improved registration lettering alignment and native font compatibility.
- Improved lettering color overrides across vanilla plate designs, including specialty plates.
- Improved automatic plate restoration on parked vehicles before entering them.
- Improved saving and restoration of custom text, designs and lettering colors.
- Optimized background processing and reduced unnecessary vehicle inspections while driving.
- Improved texture preloading and compatibility with updated VODKA builds.
- Added readable date and time stamps to diagnostic logs.

### Controls
- **Home** — Open and close VanIty.
- **Page Up** — Open state selection.
- **End** — Open design selection.
- **Ctrl + Shift + V** — Alternative opening shortcut.

### Installation
Extract into your VODKA directory and replace existing files when prompted. Keep your existing VanIty.ini to preserve saved plates.

No additional plate mods are required.

## Features

- 50 US states and 52 plate designs, including Massachusetts Standard and 250th Anniversary.
- Custom registration text, up to 8 characters, rendered with the game's native lettering.
- Automatic, Dark and White lettering choices, including a fix for vanilla plate styles that previously ignored the selected color.
- State and design selectors with style counts and smooth keyboard/mouse navigation.
- Automatic plate and design restoration for matching saved vehicles, including parked restoration.
- Gameplay input protection while editing. Typing F does not exit the vehicle and typing V no longer opens the map. Normal controls resume when the editor closes.
- Lightweight idle and rendering paths, with no extra per-frame vehicle scans.

## Requirements

- Windows x64
- VODKA with game build 1.0.2.1
- [VISE plugin loader](https://github.com/letilav0/VISE/releases) (the trainer menu is optional)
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

VanIty saves visual overrides in the `[VisualPlates]` section of `plugins/VanIty.ini` and reads older saved profiles. The game and other mods still see the underlying registration. Vehicles with the same model and native registration share an override. A randomized replacement vehicle may have a different registration.

Choose **Original (game)** to restore the native design. Enter the original registration shown in the editor to restore the native text as well.

## Troubleshooting

- Verify VISE loads the plugin and try Ctrl + Shift + V if Home is occupied.
- If the registration is still loading, wait for the vehicle to finish loading and reopen the editor.
- Use borderless or windowed mode if the editor is not visible.
- Include your VODKA, VISE and VanIty versions, the game build and `plugins/VanIty.log` in [bug reports](https://github.com/properrrr/VanIty/issues).

## Credits

Created by Proper. Thanks to [c4k3ss](https://github.com/c4k3ss/GTA-VI-Plate-Fix) for documenting the placeholder issue. Centering and local texture reading are adapted from [DMVI by UnimpressivelyRural](https://github.com/UnimpressivelyRural/dmvi). Third-party notices are included in the release archives.

Plate imagery is credited in the downloadable README and [source reference index](assets/Texture-Provenance.csv); the artwork retains its respective rights. VISE SDK portions are licensed under the upstream [MIT license](VISE-LICENSE.txt).

Unofficial community-made mod; not affiliated with Rockstar Games or Take-Two Interactive. Intended for offline single-player use. Back up your saves. No original game assets are included.

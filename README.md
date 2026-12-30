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

**[Download VanIty v0.6.1 for Windows](https://github.com/properrrr/VanIty/releases/download/v0.6.1/VanIty-v0.6.1.zip)** · [Release notes](https://github.com/properrrr/VanIty/releases/tag/v0.6.1)

The player ZIP includes the plugin and all 52 designs. Developers can download the matching source as a [ZIP](https://github.com/properrrr/VanIty/releases/download/v0.6.1/VanIty-v0.6.1-Source.zip) or [tar.gz](https://github.com/properrrr/VanIty/releases/download/v0.6.1/VanIty-v0.6.1-Source.tar.gz).

> [!IMPORTANT]
> **Back up your saves before updating.** Automatic registration repair is on by default and can change saved `BOB  RU` registrations across saves on this installation. Remove the standalone `vi_platefix.asi` if installed. Keep your existing `plugins/VanIty.ini`.

## Latest updates

### [v0.6.1](https://github.com/properrrr/VanIty/releases/tag/v0.6.1) · Automatic registration repair

- VanIty now repairs the exact `BOB  RU` placeholder when the game stores or retrieves a vehicle. Valid registrations stay intact. No separate repair mod is required.
- Open the editor even while a car has a temporary registration. **Apply and save** remembers the text, design and lettering color automatically.
- Recover a previous custom plate after repair. Open **Home**, check the suggested plate and press **Enter** to link it to the new registration.
- Improved compatibility with garage mods and saved vehicles while preserving existing profiles and settings.
- Reduced background vehicle inspections, repeated memory checks and logging overhead. Parked vehicle checks run in smaller batches, and the log summarizes timing every 30 seconds.

<details>
<summary><strong>v0.6.0 · Visual plates and VI-Stance compatibility</strong></summary>

- Visual edits preserve the original registration so VI-Stance can keep wheel and suspension settings in place.
- Improved lettering alignment, native font and color support, parked vehicle restoration and profile saving.
- Improved texture preloading and compatibility with updated VODKA builds. Added timestamps to diagnostic logs.

[Full v0.6.0 notes](https://github.com/properrrr/VanIty/releases/tag/v0.6.0)

</details>

<details>
<summary><strong>v0.5.3 · Performance and startup improvements</strong></summary>

- Reduced initial rendering stutter by preloading saved plate designs and spreading background work across frames.
- Optimized parked vehicle restoration and reduced redundant memory queries and configuration writes.
- Updated to the VISE v1.2.1 SDK while retaining all 52 designs and existing controls.

[Full v0.5.3 notes](https://github.com/properrrr/VanIty/releases/tag/v0.5.3)

</details>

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

1. Close VODKA. Back up your saves and move any standalone `vi_platefix.asi` outside the game folder.
2. Install VISE if needed.
3. Download [VanIty-v0.6.1.zip](https://github.com/properrrr/VanIty/releases/download/v0.6.1/VanIty-v0.6.1.zip).
4. Extract into the VODKA root, merging the included `plugins` folder. Allow replacement of VanIty.asi and the supplied plate collection. Do not create a nested plugins folder.
5. Leave your existing `plugins/VanIty.ini` and VISE files in place. Back up any custom plate artwork or catalog before upgrading.
6. Launch, sit in the driver's seat, and press Home.

### Automatic repair settings

To disable repair, set `RepairBOBRU=0` under `[Options]` in `plugins/VanIty.ini` and restart the game. Set it to `1` to enable repair again. Disabling repair does not undo changes already saved.

If a car is already out, store it and retrieve it again. Until it receives a real registration, cars of the same model with the placeholder share one saved plate when driven. Check any suggestion before applying it to a repaired car.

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

VanIty saves regular visual overrides in the `[VisualPlates]` section of `plugins/VanIty.ini` and reads older saved profiles. Visual edits leave the underlying registration intact. Automatic repair can change a placeholder, which may affect other mods that identify cars by registration. Vehicles with the same model and native registration share an override. A randomized replacement vehicle may have a different registration.

Choose **Original (game)** to restore the native design. Enter the original registration shown in the editor to restore the native text as well.

## Troubleshooting

- Verify VISE loads the plugin and try Ctrl + Shift + V if Home is occupied.
- If the placeholder persists after retrieval, check `plugins/VanIty-Repair.log` and include it with your bug report.
- Use borderless or windowed mode if the editor is not visible.
- Include your VODKA, VISE and VanIty versions, the game build and `plugins/VanIty.log` in [bug reports](https://github.com/properrrr/VanIty/issues).

## Credits

Created by Proper. Automatic registration repair is adapted from [GTA VI Plate Fix by c4k3ss](https://github.com/c4k3ss/GTA-VI-Plate-Fix) under the Wavestar Noncommercial License 1.0. Centering and local texture reading are adapted from [DMVI by UnimpressivelyRural](https://github.com/UnimpressivelyRural/dmvi). Third-party notices are included in the release archives.

Plate imagery is credited in the downloadable README and [source reference index](assets/Texture-Provenance.csv); the artwork retains its respective rights. VISE SDK portions are licensed under the upstream [MIT license](VISE-LICENSE.txt).

Unofficial community-made mod; not affiliated with Rockstar Games or Take-Two Interactive. Intended for offline single-player use. Back up your saves. No original game assets are included.

# Building VanIty v0.4.2

Install Zig 0.15.2 and a POSIX shell (Linux or WSL). From the repository root run:

```sh
sh src/build.sh
```

Or use `ZIG=/path/to/zig sh src/build.sh` if Zig is not on PATH. On Windows use `src\build.cmd` with Zig on PATH.
The build produces `build/plugins/VanIty.asi`. The v0.4.2 player ZIP on GitHub Releases includes the compiled ASI and the full plate collection. To use the self-built ASI, close VODKA and replace the plugin in your existing installation; keep your saved INI and installed plate artwork/catalog.

The plugin targets Scarlett 1.0.2.1, VODKA 0.9.0 and VISE 0.9.7 on Windows x64. Do not remove the runtime target guards.

## Offline regression tests

```sh
for test in tests/*.cpp; do
  exe="/tmp/vanity-$(basename "$test" .cpp)"
  g++ -std=c++17 -O2 "$test" -o "$exe" || exit
  case "$test" in
    *full_catalog_test.cpp) "$exe" assets/catalog.ini || exit ;;
    *) "$exe" || exit ;;
  esac
done
```

These tests cover validation, gameplay input suppression, focus, plate profiles and catalog, navigation, native tint/relief guards, and bounded parked restoration. Live compatibility and FPS depend on the game setup.

VanIty by Proper. VISE SDK portions draw on [VISE](https://github.com/letilav0/VISE) and retain the upstream [MIT license](VISE-LICENSE.txt).

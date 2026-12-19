# Building VanIty v0.3.1

For the compiled plugin, download the attached ZIP from the [v0.3.1 release](https://github.com/properrrr/VanIty/releases/tag/v0.3.1). The source on the main branch includes the two help messages that were updated in the released binary after compilation. A fresh build may differ at the byte level.

## Windows x64 plugin

Use Zig 0.13.0 and a POSIX shell such as Bash on Linux or WSL. From the repository root, run the following command.

```sh
sh src/build.sh
```

If Zig is outside your PATH, run `ZIG=/path/to/zig sh src/build.sh`. The script cross-compiles the C++17 source and writes `build/plugins/VanIty.asi`.

Close the game and copy that ASI to the runner's `plugins` directory. Keep your saved `VanIty.ini`. The VISE loader is required at runtime. The trainer menu is optional.

This build targets Scarlett 1.0.2.1 and VISE ABI 1.7 on Windows x64. The plate functions depend on that game build. Keep the target checks enabled.

## Offline checks

With Python 3 and g++ installed, run these commands from the repository root.

```sh
python3 check.py
g++ -std=c++17 check.cpp -o check
./check
```

These checks cover text validation, padding, spacing and profile selection. Test the editor and plate restoration separately in the game.

## Credits

VanIty by Proper. The VISE ABI declarations and plate implementation draw on [VISE](https://github.com/letilav0/VISE), including its SDK and vise-menu runtime. See [VISE-LICENSE.txt](VISE-LICENSE.txt) for the upstream MIT license.

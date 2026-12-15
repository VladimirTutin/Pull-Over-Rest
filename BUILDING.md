# Building Pull Over & Rest

For installation and controls, see the [player guide](README.md).

## Project layout

| Folder | Contents |
| --- | --- |
| src | C++ plugin entry point and modules for parking, rest, audio, controls, UI and diagnostics |
| voice-runtime | Rust library for local dialogue and parking data decoding, with dependency licenses |
| Enhanced | Optional generator and archive offsets |
| tests | Unit tests, data comparisons and the ViceHook simulator |
| scripts | Build environment, individual checks and ZIP packaging |
| tools/diagnostics | Live status reader and diagnostic utilities |
| docs | Standard installation guide and parking overlay screenshots |

## Build and verify

On Windows, run `build.cmd` from the project root. Use an x64 MSVC toolchain with the Windows SDK, Rust with Cargo, a ViceHook SDK and a compatible game installation. The script defaults to the game folder immediately above this project. Override these environment variables as needed.

- `GAME_ROOT` points to the folder containing levels.rpf and game_scarlett_master.exe.
- `VICEHOOK_SDK` points to the folder containing ViceHook.def and inc. The default is Kerosene-local\sdk\vicehook under the game folder.
- The build uses an initialized x64 developer prompt or finds Visual Studio with `vswhere`. Set `VCVARS64` to the full path of `vcvars64.bat` to select an installation.
- Put Cargo on your `PATH`. For a portable Rust installation, an optional ignored file named `local/rust-root.local` can contain the parent folder of `cargo/bin` and `rustup` on one line.

Builds use build/ for intermediate files and simulation. After the tests pass, the script stages release/PullOverRest.asi. It leaves the installed plugin alone. Run `python scripts/packageParking.py` to create the Standard and Enhanced Generator ZIPs under packages/.

### Additional checks

Before packaging a release, set `POR_VERSION` in `src/version.h` and update the version in `README.md`, `docs/StandardReadme.txt` and `Enhanced/README.txt`. Rebuild the plugin. Packaging checks the version against the plugin and all three guides.

- `scripts\padTest.cmd` tests controller timing.
- `scripts\checkNativeX.cmd` exercises the native input path with the staged plugin.
- `scripts\parkingDataTest.cmd` checks the standard rows. Pass a PullOverRestPaint.bin path to test enhanced coverage.
- `scripts\voiceTest.cmd` accepts the folder of reference WAVs as its first argument. A local path can also be stored in local/fixtures/voice-reference.local.
- `scripts\buildDiagnostics.cmd` compiles the standalone diagnostic tools. It does not run them.

The build also runs historical map comparisons when rows.inc, painted.inc, parallel.inc, garage.inc and world.inc are in local/fixtures/. Those private snapshots are optional. Keep local/, build/, release/ and packages/ out of source control.

The standalone timer and sound tools require `VODKA_EXE` to be set to the full path of your `vodka.exe`. Pass the process ID as the only argument. They verify the executable path before reading the process.

### Developer shortcuts

F9 and its modifier combinations are disabled by default. To enable them locally, create an empty file named `PullOverRest.dev` beside the installed `PullOverRest.asi` and reload the plugin. Remove the file and reload to disable them. The startup log reports the setting. Ctrl+K diagnostics and Ctrl+Shift+K custom spots work in both modes.

# Building and testing K4 GAMES

The prebuilt installer is in the repository root and the release downloads. Playing needs no compiler. The ZIP contains the game, the shared Fn host, audio helpers, documentation, checksums and the offline installer. The Fn row uses the same API as [K4-FT8](https://github.com/worldwidedx/K4-FT8).

## Offline package tests

Run from the repository root on Linux or WSL with Python 3.10 or later, Bash and GNU coreutils. These tests use temporary directories, simulated radio responses and audio buffers. They do not mount devices or change the K4.

```bash
sha256sum -c K4-Games-Install.zip.sha256
python3 -B src/test_effects.py
python3 -B src/test_usb.py
```

The USB tests verify checksums, candidate disk selection, fresh and shared installation, simulated previous versions, cancellation on changed files and rollback after a simulated failure. They also exercise removal with a simulated service manager. Booting a physical USB and verifying the actual partition selection remain separate tests.

## Developer build

The original Linux ARM64 cross-build uses Python 3, QEMU user-mode x86-64 emulation, the x86-64 GCC 13 cross-toolchain, Qt 5.14.2 including its private headers and a local R40 runtime. The SDK and radio runtime must be supplied separately. See [the build script](src/build.py) for the library layout and [K4-FT8 build notes](https://github.com/worldwidedx/K4-FT8/blob/main/BUILDING.md) for background.

Set `SDK` to the directory containing `5.14.2/gcc_64`, `cross/usr` and `extra-libs`. Set `K4_RUNTIME` to the local R40 tree containing `lib`, `usr/lib`, `usr/sbin/kui` and the Qt resources. The test runner uses an offscreen Qt platform, mock MIDI and loopback ports 9200 and 9201. Keep those ports free.

```bash
export QT_QPA_PLATFORM=offscreen
python3 -B src/build.py --test
python3 -B src/test_kui.py
python3 -B src/package.py
python3 -B src/test_usb.py
```

The packager reads the game library from `src/dist` after a build. It reuses the pinned Fn host in the checked-in USB archive unless the same binary is supplied in `src/dist`. Keep the original ZIP available. Packaging without a build reuses both binaries. Rebuild after any game, audio or uninstall code change. The plugin embeds audio checksums and the uninstaller. Preserve the checked-in line endings for those files.

The shared host source and its offscreen fixture are included under `src`. The build produces both plugins. Set the optional integer `K4FnSlot` in a plugin’s Qt metadata to request a position from 1 through 7. Explicit positions are allocated before automatic positions. The first valid claimant in registration order wins. A duplicate or out-of-range request gets the next free position. An app that declines a display consumes no position. The registration file format and K4FnApp interface remain unchanged. A different host binary needs a separate compatibility review. The installation path retains the original Invaders ID for upgrades. No private runtime files or radio login credentials are distributed.

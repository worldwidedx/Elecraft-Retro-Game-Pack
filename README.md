# Elecraft Retro Game Pack

**Version 1.0.0 · Six arcade games for the Elecraft K4 on R40**

Turn the main VFO to steer through traffic, dodge rocks or line up a shot. The pack includes **K4 INVADERS!**, **K4 GALACTIC!**, **K4 TEMPEST!**, **K4 ASTEROIDS!**, **K4 NIGHT DRIVER** and **K4 MOON PATROL**. Each game has its own graphics, music and sound effects.

After installation, review the [operating precautions](#before-playing) and open **Fn → K4 GAMES** at the far right of the app row. Tap a game or use the VFO or arrow keys to highlight one and press Space to start.

This independent community project is unaffiliated with Elecraft.

[**Download the USB installer**](https://github.com/worldwidedx/Elecraft-Retro-Game-Pack/releases/download/v1.0.0/K4-Games-Install.zip) · [SHA-256 checksum](https://github.com/worldwidedx/Elecraft-Retro-Game-Pack/releases/download/v1.0.0/K4-Games-Install.zip.sha256) · [Installation](#installation) · [Controls](#controls) · [Removal](#remove-the-pack)

![The K4 GAMES chooser with six games and a music switch](screenshots/ready.png)

## Access and compatibility

**No K4 account, K4 root password, SSH, internet connection on the radio or separate game computer is required.** You need physical access, a USB keyboard, a display showing the boot menu, and permission to boot a SystemRescue USB and write the internal disk.

[SystemRescue](https://www.system-rescue.org/manual/Booting_SystemRescue/) automatically starts an administrator console. The installer requires those privileges. On the tested K4 the game runs inside the privileged KUI display process. Only install a package you trust. A plugin failure can interrupt radio controls. Keep the USB for recovery.

The installer checks the R40 KUI and KSRV files against supported hashes before installation. It adds files under `/opt` and, if needed, a shared Fn row with a KSRV startup configuration under `/etc/systemd/system`. K4 GAMES uses slot 7 on the shared app row, leaving the other six positions available for apps such as FT8 and PAT. The installer can update a compatible shared row while preserving other app registrations. No Elecraft program is bundled, patched or flashed.

## Before playing

**Stay in receive with TX TEST enabled, DVR idle and message slot 8 empty.** Isolate downstream amplifiers and keying equipment. Keep PTT untouched and close keyboard mappers. [Elecraft’s TS reference](https://ftp.elecraft.com/K4/Manuals%20Downloads/K4ProgrammersReferencerev.D5.html) explains that TX TEST suppresses RF but downstream equipment can still be keyed. Software checks cannot serve as a hardware interlock.

Use the keyboard first. Only use XMIT for game controls with an isolated station where unintended keying is harmless. XMIT resumes its radio function after exit. Check TX TEST before resuming normal operation. Start with low AF gain. The games use a temporary DVR 8 link to RAM for speaker audio. Leave the DVR untouched during play.

## Installation

1. Shut down the K4 normally. Prepare a writable [SystemRescue amd64 USB](https://www.system-rescue.org/Installing-SystemRescue-on-a-USB-memory-stick/) on a computer. Creating a bootable drive erases the selected drive. An existing writable SystemRescue drive can be reused.
2. Download **K4-Games-Install.zip** and the checksum above. On Windows, compare `Get-FileHash .\K4-Games-Install.zip -Algorithm SHA256` with the checksum. Extract the ZIP to the USB root so the top-level folder is **K4-Games**. GitHub’s source archives are for developers.
3. Connect the keyboard, display and USB to the K4. Choose the USB from the one-time boot menu and boot SystemRescue with default options.
4. At the rescue console run

   ```bash
   bash /run/archiso/bootmnt/K4-Games/Install-K4-Games
   ```

5. Select the K4 internal Linux root partition. Enter **q** if uncertain. After the read-only checks, type the exact confirmation shown. If the check fails, stop and review the message.
6. After successful completion, enter `reboot` and boot the internal disk. Follow [Before playing](#before-playing), then open **Fn → K4 GAMES**.

## If play is unavailable

If the chooser says **PLAY UNAVAILABLE**, check the displayed reason. When TX TEST is off, leave XMIT and PTT untouched. Exit with Esc or the touchscreen and follow [Before playing](#before-playing) before reopening the pack. For a temporary fault, tap **RETRY** or press **R** after correcting it. Retry checks the radio again without changing TX TEST.

![Chooser showing why play is unavailable](screenshots/blocked.png)

## Controls

Tap **Fn → K4 GAMES** at the far right of the app row. Touch a game to start, or select with the main VFO or arrow keys and press XMIT or Space. **GAMES** or Esc returns to the chooser and ends that run. **EXIT** or Esc from the chooser closes the pack. Best scores last until you close the pack.

| Game | Main VFO or left/right | Additional controls and objective |
| --- | --- | --- |
| K4 INVADERS! | Move | Defend your shields as the formation speeds up. |
| K4 GALACTIC! | Move | Shoot diving enemies for extra points. Gold-winged leaders grant seven seconds of twin shots. After waves 2, 6, 10 and every fourth wave thereafter, a Challenge Stage sends five flights of six targets. They cannot hurt you. Each hit earns 100 points, plus 3,000 for all 30. |
| K4 TEMPEST! | Rotate | Fire down 16 lanes. Gold targets change lanes. Stop each target before it reaches the rim. |
| K4 ASTEROIDS! | Turn | FILTER or up/down adjusts thrust. Zero thrust lets you coast. Break rocks into fragments and clear the field. |
| K4 NIGHT DRIVER | Steer | FILTER or up/down adjusts gas. XMIT or Space brakes. Avoid traffic and watch the progress bar. |
| K4 MOON PATROL | Change speed | Jump over gaps with RX ANT, Up, keypad 8 or JUMP. Fire ahead and overhead at once. |

Tap XMIT for one shot. Holding XMIT latches repeated fire or braking until another XMIT gesture. The panel does not report XMIT release. Hold Space, keypad 0 or the on-screen FIRE or BRAKE button for continuous action until release. P or PAUSE stops play. Press P, Space or RESUME to continue.

## Music

Tap MUSIC ON or MUSIC OFF in the chooser, or press M there. The setting lasts for this session and leaves sound effects enabled. The march in Invaders speeds up as the formation advances. Galactic has a separate Challenge Stage theme and two result fanfares. Tempest uses a syncopated pulse, Asteroids has a thrust-sensitive heartbeat, Night Driver uses a rolling bass pattern and Moon Patrol has a bouncing lead melody. Music is synthesized in RAM.

## Remove the pack

Tap UNINSTALL on the game chooser. CANCEL or Esc keeps all six games. Confirming removes the pack and restarts KSRV, interrupting displays and connected clients. Keep the radio idle and check TX TEST afterward. Other apps retain their shared Fn row. The last app removes an unused row.

For USB recovery, boot the same SystemRescue drive and run

```bash
bash /run/archiso/bootmnt/K4-Games/Install-K4-Games --uninstall
```

## Screenshots

| Galactic challenge | Night Driver | Moon Patrol |
| --- | --- | --- |
| ![Perfect round](screenshots/bonus-results.png) | ![Road](screenshots/game4.png) | ![Rover](screenshots/game5.png) |
| Invaders | Tempest | Asteroids |
| ![Invaders](screenshots/playing.png) | ![Tunnel](screenshots/game2.png) | ![Rocks](screenshots/game3.png) |

## Verification

The game plugin loaded on an R40 K4 via a maintenance installation. The screenshots and control tests use an offscreen R40 interface. The USB installer has passed simulated installation, rollback and removal tests. A full physical SystemRescue boot and install has not been verified. Other firmware and hardware combinations remain untested.

[Build and test notes](BUILDING.md) · [USB quick reference](src/USB.txt)

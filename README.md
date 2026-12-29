# Sesame Robot Remote for Cardputer

A Wi-Fi controller for the **M5Stack Cardputer ADV** that discovers and
controls a Sesame quadruped robot. It is packaged as an application-only
ESP32-S3 image for installation through M5Apps.

This controller targets the [original Sesame robot project](https://github.com/dorianborian/sesame-robot).

## Firmware screens

| Pose control | Choreography launch |
| --- | --- |
| <img src="docs/media/screens/home-online@3x.png" width="360" alt="Sesame Remote pose picker with the robot online"> | <img src="docs/media/screens/launch-wave@3x.png" width="360" alt="Wave choreography launch animation"> |
| **Hold to move** | **Wi-Fi selection** |
| <img src="docs/media/screens/move-forward@3x.png" width="360" alt="Forward movement held until key release"> | <img src="docs/media/screens/wifi-list@3x.png" width="360" alt="Nearby Wi-Fi network picker"> |

These are deterministic 240×135 captures from the shipping `src/main.cpp`
drawing code through M5GFX's desktop backend—not browser recreations. See the
[capture notes](docs/media/screens/README.md).

## Hardware test

<a href="docs/media/video/cardputer-control-sesame.mp4">
  <img src="docs/media/video/cardputer-control-sesame-poster.jpg" width="360" alt="Cardputer ADV controlling the physical Sesame robot">
</a>

[Watch the 70-second Cardputer + Sesame hardware test](docs/media/video/cardputer-control-sesame.mp4)
— real Wi-Fi control, pose selection, and movement on the physical robot. The
recording predates the compact `ROBOT ON` status-label adjustment shown in the
current firmware screenshots.

## Project site

The static project site lives in [`docs/`](docs/) and is ready for GitHub
Pages. A workflow in [`.github/workflows/pages.yml`](.github/workflows/pages.yml)
publishes it automatically after a push to `main` once GitHub Pages is set to
use GitHub Actions.

## Experience

- Tries the robot's default access point first:
  `Sesame-Controller` / `12345678`.
- Searches for `sesame-robot.local` through mDNS after every Wi-Fi join.
- Falls back to the AP gateway (`192.168.4.1`) only on the default Sesame
  network, because the current robot firmware advertises mDNS only after it
  has joined a station network.
- Provides an on-device 2.4 GHz network scanner and password entry screen.
- Shows a neon launch animation before sending each selected pose.
- Moves while a WASD or arrow key is held. Releasing the key ends that walk.
  Space and the Go button send a global stop.
- Keeps entered Wi-Fi credentials in RAM only. It never initializes or erases
  the shared M5Apps NVS partition.

## Controls

| Key | Action |
| --- | --- |
| `;` / `.` | Previous / next pose |
| `,` / `/` | Jump one page backward / forward |
| Enter | Animate, then run the selected pose |
| `W A S D` or arrow keys | Move forward/left/back/right until released |
| Space or Go | Emergency stop |
| `N` | Scan and join another Wi-Fi network |
| `R` | Rediscover `sesame-robot.local` |
| Backtick | Back/cancel |
| Side Home button | Return to the M5Apps launcher |

The pose menu includes Rest, Stand, Wave, Dance, Cute, Bow, Shake, Shrug,
Point, Swim, Pushup, Crab, Worm, Freaky and Dead.

## Build

Install PlatformIO, then run:

```sh
pio run -e cardputer-adv-sesame
python3 tools/build_release.py
```

To regenerate the checked-in firmware screenshots (SDL2 required), run:

```sh
python3 sim/render_docs.py
```

The pinned stack matches the local Cardputer ADV references: PlatformIO
`espressif32@7.0.1`, M5Unified `0.2.17`, M5GFX `0.2.22`, and M5Cardputer
`1.1.1`.

The release command creates an allowlisted package under `dist/`. The BIN is
an application image, not a whole-device image. Use **M5Apps → Installer →
SD**; never flash it at address `0x000000`. See [installation](docs/INSTALL.md).

The initial v0.1.0 build was installed and byte-verified in a dedicated
`SesameRemote` slot on the connected development Cardputer. The slot was
created in the free flash left after BrokenSignal was deleted; existing apps
were preserved. Exact offsets, checksums, and recovery details are in
[the device installation record](docs/DEVICE_INSTALL.md).

## Robot compatibility

The controller expects the current Sesame firmware endpoints:

- `GET /api/status`
- `POST /api/command` with `{"command":"wave"}`

With [Sesame firmware #102](https://github.com/dorianborian/sesame-robot/pull/102),
a direction command returns an `X-Motion-Id` header. The remote sends
`GET /cmd?hold=<id>` about every 300 ms while the key is down and
`GET /cmd?release=<id>` on release. If a refresh fails or another controller
stops the walk, release the key and press it again to move. The robot returns
to standing after 1.2 seconds without a valid refresh.

Older firmware omits the header. The remote then sends a single direction
command followed by `stop` on release. This mode relies on the stop reaching
the robot.

For LAN mDNS discovery, the robot and Cardputer must be on the same 2.4 GHz
network and the robot must have joined that network. Direct AP control works
without a router through the guarded gateway fallback.

Run the offline movement checks with PlatformIO and SDL2 installed.

```sh
pio run -e native-sim
.pio/build/native-sim/program --test-motion
```

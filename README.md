# MakeWay · GTA VI Highway Traffic

[**Download v1.0.1 (ZIP)**](https://github.com/banane-dev/GTA6-MakeWay-Highway-Traffic/releases/download/v1.0.1/MakeWay-1.0.1-VODKA.zip) · [ASI only](https://github.com/banane-dev/GTA6-MakeWay-Highway-Traffic/releases/download/v1.0.1/MakeWay.asi) · [Release notes](https://github.com/banane-dev/GTA6-MakeWay-Highway-Traffic/releases/tag/v1.0.1)

[Install v1.0.1](#install) · [In-game screenshot](#in-game-screenshot) · [Illustrated guide](assets/MakeWay-Guide.jpg) · [Deutsch](docs/Deutsch.md) · [Français](docs/Francais.md)

![Motorcyclist next to a white car on the highway](assets/MakeWay-Cover.jpg)

**Hold the horn to ask for room.** MakeWay lets you ask drivers ahead to move over on highways in GTA 6 Story Mode. Drive a car or ride a motorcycle and use the horn you already have. Its sound stays the same. There’s no extra key, menu, siren or flashing light.

## On the road

| What you do | What happens |
| --- | --- |
| Hold the horn on a highway | While your horn sounds, MakeWay asks the game to give your vehicle priority. This also works in slow traffic. |
| Use nitrous on the same button | Boost alone sends no request. The mod checks for your own vehicle’s active driver horn on every update. |
| Let go or stop sounding the horn | The request ends on the next update. Drivers who have started changing lanes may finish. |
| Honk on a city street | You get the usual horn. Speed and the number of lanes don’t turn a street into a highway. |

**The game decides who yields.** MakeWay uses the game’s traffic response without steering individual vehicles. A gap can be small or never open at all. Both ends of the road segment must be marked as highway, and your position, heading and elevation must match it. Mixed exits, missing road data and streets underneath a freeway can keep the request off.

Leaving the highway or the driver’s seat, changing vehicles or losing gameplay focus ends the current request. MakeWay leaves an active siren or existing priority alone.

## In-game screenshot

![A motorcycle beside a white car near the median on a palm-lined highway](assets/screenshots/MakeWay-Motorcycle-Highway.jpg)

*A highway ride in GTA VI Story Mode. MakeWay adds no HUD indicator. Watch the traffic ahead for a response.*

## Install

**GTA VI Story Mode 1.0.2.1** on Windows x64 (build 1794606036). Single-player only. Use one ViceHook provider.

1. Close the game and extract the ZIP.
2. Copy `MakeWay.asi` and `MakeWay.ini` together into **one** folder.
   - **VISE with its ViceHook bridge** — use `plugins` beside the runner EXE. This includes VODKA Continued with VISE. LarpMoreBetter usually uses `bin\plugins`.
   - **Standalone ViceHook** on VODKA, larp or another compatible runner — enable native mods and use the active `mods` folder containing `ViceHook.dll`.
3. Keep your existing INI when updating. Restart the game and load Story Mode. Hold the horn in moving highway traffic where drivers have room to change lanes.

**Load error 1114 or 126?** Check that the selected loader provides ViceHook and that there is only one copy of this ASI. Check `Vise.log` for VISE or `ViceHook.log` for standalone ViceHook after restarting.

**Updating?** Replace just `MakeWay.asi` to keep your settings. The standalone ASI is identical to the one in the ZIP. With no INI it uses the defaults in memory. To change them, copy [MakeWay.ini](src/MakeWay.ini) from the ZIP or source. The plugin won’t create the file for you.

## Settings

Edit `MakeWay.ini` with the game closed. Changes apply on the next launch.

```ini
[MakeWay]
Enabled=1
TrafficPriority=1
Diagnostics=0
```

- **Enabled** turns the mod on. Set it to `0` to disable MakeWay.
- **TrafficPriority** enables yielding requests. Set it to `0` for the regular horn everywhere.
- Set **Diagnostics** to `1` to log inactive horns and more frequent explanations for skipped road segments.

## Check the installation

Open `Vise.log` or `ViceHook.log` after loading Story Mode.

| Log entry | Meaning |
| --- | --- |
| `MakeWay 1.0.1: ready` | MakeWay loaded and passed its startup checks. |
| `driver horn inactive` | The driver’s horn could not be confirmed. This is expected during boost alone. |
| `ordinary road or exit` | The segment does not qualify. Try the main carriageway away from a junction. |
| `highway priority on, AI flag confirmed` | The game accepted the request. Watch the cars ahead to judge their response. |
| `priority off` | The log shows when and why the request ended. |

If nothing changes, check the game build, both switches in the INI and the location of the files. Restart the game after replacing the ASI. When reporting an issue, include the vehicle, road type, whether you heard the horn, and only the relevant MakeWay lines with personal paths removed.

**Uninstall** by closing the game and removing only `MakeWay.asi` and `MakeWay.ini`.

## Build and verification

Run [build.cmd](build.cmd) with Visual Studio 2022 C++ Build Tools, MSVC x64 and the Windows SDK installed. It builds the ASI, runs the offline tests and copies the two install files to `dist\mods`. The test DLL in `build\mock` is for the simulator only.

The offline suite covers cars, motorcycles, boost, delayed horn playback, road classification, overpasses, long holds, release and reload cleanup. A separate [read-only compatibility check](tests/compatibility.py) requires Python, `pefile`, a local ViceHook DLL, the matching ViceHook native table and a local game image.

## Credits

By **banane-dev**. Thanks to [ViceHook](https://github.com/0x000NULL/vicehook), [GTA VI NativeDB](https://github.com/modpapi/scripthook-vi), [Kerosene](https://github.com/ACDevkit/Kerosene), [KronosQC](https://github.com/KronosQC21/Kronos-True-Traffic/tree/5362a570db547a2e644d40d7018a71974dd0e308), [heavy-chassis](https://github.com/letilav0/VISE/issues/279) and the [GTA VI controls reference](https://six.mics.dev/extras/controls). See [NOTICES.txt](NOTICES.txt) for third-party credits and licenses.

The cover and guide use gameplay screenshots and AI-generated icons. The package contains no game files, launcher or loader.

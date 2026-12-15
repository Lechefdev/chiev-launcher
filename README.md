# Chiev Launcher

**Website:** [chiev.chiefos.fun](https://chiev.chiefos.fun): browse and share mods, download the launcher and the mod menu.

A free, open-source launcher for GTA VI PC builds (larp and the builds based on it). One window for your hosts, your mods and your saves.

> The Chiev VI **mod menu** is a separate project: [Lechefdev/chiev-vi](https://github.com/Lechefdev/chiev-vi). The launcher works without it, and the menu works without the launcher.

## What it does

- **Hosts:** VODKA, vodka-rdna (Radeon), larp-amd and larp (LarpCity) in one sidebar. Any other larp-based build can be picked by hand under **Another larp-based host**. A host that isn't on your PC gets a **Download** button: the launcher takes the latest release from that host's own GitHub, picks the build for your graphics card (NVIDIA or AMD), checks it against the SHA-256 GitHub publishes, and unpacks it.
- **STORY and SIXM tabs:** STORY plays your story profile with SixM off; SIXM plays a multiplayer profile with SixM on and saves of its own. If SixM isn't in the host yet, the tab offers to get it.
- **Play:** profiles with resolution, display mode, upscaler, texture budget (a safe value for your card's memory) and console options.
- **Version:** every build of a host on your PC (all your larp folders side by side, downloaded ones too), newest first: pick the one PLAY starts. **Check for updates** asks each host's GitHub, only when you press it (or at start, if you switch that on in Settings); a new version gets a dot in the sidebar and a **Get** item.
- **Save:** pick which save folder the builds play with (LarpCity, LarpCity Neo, Darner...), so one save works on larp, VODKA and the rest. Nothing is copied.
- **My mods:** every mod the host loads, grouped (mod menus, character and fun, loaders, other), each with an on/off switch. Only one mod menu can be on at a time: they share keys like F4 and draw over the game.
- **Store:** mods listed on [PortWatch](https://portwatch-vi.xyz/mods), with their own preview pictures. **Install** takes the file from the mod's latest GitHub release, checks its SHA-256 and puts it where the host loads it. Mods that come with their own installer are unpacked and their installer is started.
- **VODKA's own setup:** VODKA 0.6 and newer install into `%LOCALAPPDATA%\VODKA`. The launcher finds it there, and if Chiev VI is installed in your game but not in that VODKA (or its core there is older), it puts the core in at start and at PLAY, so F4 works.
- **Microsoft's D3D12 runtime:** some hosts (VODKA 0.6) name in their program the D3D12Core.dll they run on, in a `D3D12` folder their zip doesn't include (their own launcher fetches it). Without it the game stops at start. When you download such a host, or press PLAY with one, the launcher gets that file from Microsoft's package on nuget.org and checks it against the SHA-256 the host's authors pin.
- **Your mods in a new version:** after a new host version is downloaded, the launcher asks whether to install your mods in it. Yes copies the mods and VISE plugins of the version you played until now into the new one (Chiev VI's own files come from Install; switched-off mods stay off; the old version keeps its copy). Store mods copied this way are removed from both by REMOVE.
- **New version alerts:** when the launcher opens, and every 6 hours while it's open, it asks GitHub whether a new Chiev Launcher, a new Chiev VI menu or a new version of your hosts is out, and asks you: Yes updates (checked against GitHub's SHA-256), No doesn't ask again for that version. Switch it off in Settings ("Tell me about new versions"); then it only goes online when you press a button. If GitHub's API refuses (rate limit or outage), it asks [chiev.chiefos.fun](https://chiev.chiefos.fun)'s copy of the same release info instead (same SHA-256 digests; the files still come from GitHub). **Install launcher updates by itself** (Settings) installs a new launcher without asking, never while the game runs.
- **Change keys:** Settings > Change keys edits the host's own key file (VODKA's `bindings.ini`, larp's `controls.ini`): pick an action, press the new key or mouse button. A backup is made the first time you save.
- **Prepare shaders:** builds the host's shaders before you play (hosts that have `prepare-shaders`), with progress and a STOP button, so the game doesn't stutter building them later.
- **HDR10:** per profile, with text brightness (paper white) and peak nits.
- **Crash help:** when the game closes with an error, the Play log says what the exit code or the host's last lines mean and what to try.
- **First start:** a three-step welcome (game folder, a host for your graphics card, the mod menu) when no host is on the PC yet.
- **Remove mods:** **Remove** on an installed Store mod takes off every file its install put down; in **My Mods**, right-click a mod to remove it. Files go to the Recycle Bin, so you can get them back. Chiev VI itself is removed with Uninstall on the Install page.
- **Saves:** finds the save folders of every build on your PC (larp, Neo, Darner, VIctory, portable builds) and sends saves from one build to another. Everything is backed up first, and any backup can be put back.
- **Chiev VI menu (optional):** the Install page takes the menu from [chiev-vi's latest release](https://github.com/Lechefdev/chiev-vi/releases/latest), checks it, and puts it in your game.

No game files, pictures or footage are in this repository or its releases. You need your own copy of the game.

## Languages

The launcher speaks English, French, Spanish, Brazilian Portuguese, German, Turkish, Simplified Chinese and Arabic (read right to left). It starts in your Windows display language when it has it, otherwise in English; pick another in **Settings > Language** (saved as `language` in `[launcher]` of `%LOCALAPPDATA%\Chiev VI\launcher.ini`). The window changes language at once, no restart.

The translations are in [`lang/translations.txt`](lang/translations.txt), one line per text (English, then the seven others, split by `|`), and are built into the exe: nothing is fetched online. A text with no translation shows in English. After changing the sources or that file, `python lang/check_lang.py` lists texts with no line, lines no longer used and lines with a wrong number of columns or `%1` markers.

## Privacy

No tracking and no telemetry. The launcher goes online to ask GitHub for new versions when it opens and every 6 hours (switch that off in Settings), and when you press Download, Install, Update or Check for updates: only to GitHub, nuget.org for Microsoft's D3D12 runtime, and the mods' own pages for the Store's pictures.

## Download

Get `Chiev-Launcher.exe` from [Releases](https://github.com/Lechefdev/chiev-launcher/releases/latest). Windows 10 or 11, nothing to install.

## Build

Visual Studio 2022 Build Tools (C++ and CMake):

```
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

`build\Release\Chiev-Launcher.exe` is the whole program.

Headless test: `Chiev-Launcher.exe --action menu --log menu.log` fetches the Chiev VI menu and says what it holds.

## Licence

GPL-3.0-or-later. See [LICENSE](LICENSE) and [NOTICE](NOTICE) for credits.

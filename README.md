<!-- Linux-only fork: https://github.com/RedMoonpooop/vlc-redesign-juxtopposed -->
<p align="center">
  <img src="docs/images/cone-player-icon.png" width="96" height="96" alt="Cone Player">
</p>

<h1 align="center">Cone Player — Linux</h1>

<p align="center"><strong>Juxtopposed's VLC redesign, built on a real VLC 4 fork. Not a skin. Linux-only build of this fork.</strong></p>

<p align="center">
  <a href="https://github.com/RedMoonpooop/vlc-redesign-juxtopposed/releases"><img src="https://img.shields.io/badge/Linux-only-D37918" alt="Linux only"></a>
  <a href="COPYING"><img src="https://img.shields.io/badge/license-GPL--2.0--or--later-blue" alt="License: GPL-2.0 or later"></a>
  <a href="https://creativecommons.org/licenses/by/4.0/"><img src="https://img.shields.io/badge/design-CC%20BY%204.0-lightgrey" alt="Design: CC BY 4.0"></a>
</p>

<p align="center"><img src="docs/images/hero.png" alt="Cone Player playing Sintel"></p>

| | |
|---|---|
| <img src="docs/images/cone-player.png" alt="The player with subtitles"><br>**Player.** Thin floating bars that get out of the way, and subtitles that stay readable. | <img src="docs/images/cone-settings-sidebar.png" alt="The settings sidebar"><br>**Settings sidebar.** Video, audio, subtitles and playback, next to the picture. |
| <img src="docs/images/cone-library.png" alt="The library and mini player"><br>**Library.** Home, videos, music and playlists, with a mini player. | <img src="docs/images/cone-settings.png" alt="Settings"><br>**Settings.** Plain categories instead of VLC's preference tree. |

## Why Cone Player

- **A real VLC 4 fork.** VLC's own engine, codecs and formats, with a new interface. Not a skin or a theme.
- **Her whole design, checked.** Every screen and control is built from Juxtopposed's Figma file and video, and compared with them side by side.
- **Fixes bugs in VLC 4 itself**, such as the time jumping ahead after a pause at a changed speed, a start-up freeze with some MKV files and a crash when picking the Spectrometer visualizer.
- **Installs next to your VLC** instead of replacing it: its own settings, its own file associations, and your VLC stays as it is.

## Themes and accent colors

Dark and light themes and nine accent colors: the default orange and eight more, or **Custom** for any color by its hex code. Pick them in the first start or in Settings > General; the whole player changes at once.

<p align="center"><img src="docs/images/cone-accents.png" alt="Cone Player in its nine accent colors"></p>

## Download (Linux)

Get it from the [releases page](https://github.com/RedMoonpooop/vlc-redesign-juxtopposed/releases). It needs 64-bit x86 and glibc 2.35 or newer: Ubuntu 22.04, Linux Mint 21, Debian 12, Fedora 36 or newer. It installs next to VLC and never replaces it: it has its own name, menu entry and settings (`~/.config/Cone`).

| Download | How |
|---|---|
| **AppImage** `Cone-*-x86_64.AppImage` | `chmod +x` it and start it. AppImageLauncher or Gear Lever can add it to the menu with its icon. |
| **Debian / Ubuntu package** `cone-player_*_amd64.deb` | `sudo apt install ./cone-player_*_amd64.deb`. Installs into `/opt/cone-player` with the command `cone-player`, a menu entry and "Open with" for videos, music and subtitles. Remove it with `sudo apt remove cone-player`. |
| **Tarball** `Cone-*-linux-x86_64.tar.xz` | Unpack it and start `./cone`, or run `./install.sh` to install it for your user without sudo (`~/.local`, menu entry, icons, "Open with"). Remove it with `~/.local/share/cone-player/uninstall.sh`. |

None of them makes Cone your default player: pick it in "Open with", or set it as the default in your desktop's settings. A file you open while Cone Player runs plays in its window. A folder named `portable` next to the AppImage or `./cone` keeps settings and the library there.

Each Linux build is checked on GitHub: it plays H.264 and HEVC with subtitles, seeks, opens Settings and the menu, hides the pointer while playing, opens a file in the running window, quits, installs and uninstalls. Real sound and GPU video on real hardware still need testing by people: please [report](https://github.com/RedMoonpooop/vlc-redesign-juxtopposed/issues) what you find.

## Features

**New in Cone** (Cone Player's own extras, not part of Juxtopposed's design)
- **Netflix-style next episode.** When the credits start, an Up Next card offers the next episode. Cone finds the credits by matching the credits music across the episodes of a show, and you can set a Fixed time per show in the sidebar instead. Episodes named like S01E02 play in a row; files that are only numbered wait for you.
- **Subtitle auto-sync.** One button lines the subtitles up with the speech, with Undo.
- **Track memory.** Pick your audio and subtitle language once, and the rest of the show follows.
- **Custom accent color.** Any color by its hex code, with a live preview on the whole player.

**Player**
- **Floating bars.** The top bar and the control bar float over the video and hide when the mouse rests, and so does the pointer while the video plays. Ctrl+\ hides them on demand.
- **Seek bar.** Thumbnails while you hover, the mouse wheel to jump 10 seconds per notch, an optional audio waveform, and the subtitle timeline for timing subtitles by eye.
- **Cone volume.** A volume slider shaped like the cone, up to 200 %.
- **Queue, bookmarks and chapters** in one sidebar. Ctrl+B adds a bookmark at once.
- **On-screen messages** in a Cone-style box that names the key you pressed, so a stray key is easy to spot.

**Subtitles**
- **Tracks popup** for audio and subtitle tracks, embedded and external.
- **Add Subtitles** for a whole folder at once, matched to each episode, from your computer or from OpenSubtitles.
- **Sync sliders** for subtitle delay and speed, and subtitles that move above the control bar while it shows.

**Library**
- **Home, Videos, Music, Playlists, Network and Recent**, with real thumbnails and watched state.
- **Mini player** with the queue attached. Drag files from the library into the queue.
- **Network streams.** Paste an IPTV m3u link and it becomes a playlist.
- **Pins** in the library sidebar for quick access.

**Settings**
- **Settings sidebar** with Playback, Video, Audio and Subtitles tabs, including speed, sleep timer, equalizer and audio visualizers.
- **Per-show presets.** One preset per show keeps its subtitle, audio, video and playback settings.
- **A new Settings window** with plain categories, search and short explanations behind the info icons.
- **Dark and light themes** and 9 accent colors plus a custom one, picked during the first start and changed live.

**Customize**
- **Customize Player.** Drag buttons into, out of and around the bars.
- **Profiles** keep a layout together with its settings. Switch between them from the main menu.

<details>
<summary>Keyboard shortcuts</summary>

VLC's default shortcuts all work. The most used ones, and the ones Cone Player adds:

| Key | Action |
|---|---|
| Space | Play / pause |
| F, Esc | Fullscreen, leave fullscreen |
| Shift / Alt / Ctrl + Left or Right | Jump back or ahead (very short, short, medium) |
| Ctrl+Up, Ctrl+Down, M | Volume up, down, mute |
| N, P, S | Next, previous, stop |
| +, -, = | Faster, slower, normal speed |
| V, B | Next subtitle track, next audio track |
| G, H | Subtitle delay down, up |
| J, K | Audio delay down, up |
| E | Next frame |
| Ctrl+B | Add a bookmark (Cone Player) |
| Ctrl+\ | Hide or show the bars (Cone Player) |
| Ctrl+O, Ctrl+N | Open a file, open a network stream |
| Ctrl+P | Settings |
| Ctrl+Q | Quit |

Every shortcut can be changed in the Keyboard Shortcuts window (main menu).

</details>

<details>
<summary>FAQ</summary>

**Why "Cone Player" and not VLC?** "VLC" and the traffic cone icon are VideoLAN's trademarks, so this app has its own name and icon. Underneath it's VLC.

**Does it change how media plays?** No. Playback and codecs are VLC's own. The work is in VLC's interface, plus a few small, separate fixes in VLC's core.

**Does it replace my VLC?** No. Both run side by side, each with its own settings. Cone Player never takes a file type away from VLC: you choose in "Open with".

**How do I remove it?** `sudo apt remove cone-player` for the .deb, or run `~/.local/share/cone-player/uninstall.sh` for the tarball install. For the AppImage, just delete the file.

**How do I build it?** Fork this repository, enable Actions and run the **build-linux** workflow. It builds in an Ubuntu 22.04 image with Qt 6.8.3 and produces the AppImage, the tarball and the .deb.

</details>

<details>
<summary>Known issues</summary>

- On a few HEVC files with many B-frames, switching the audio track can still stall the video, and quitting can then take 5 seconds before Cone Player ends itself. Settings and the resume position are kept.
- YouTube links (with your own yt-dlp) play without sound: YouTube sends the sound of its HD videos as a separate stream, and the VLC 4 engine can't play the two together yet.
- Auto-sync moves the whole subtitle track by one amount, so it can't fix subtitles that drift apart after an ad break or a cut scene, and it works with text subtitles only.
- Finding the credits needs a folder of 3 or more episodes on your computer.
- Clean show names drop a year at the end of a name: a folder "Class.of.2009" shows as "Class of".
- The Subtitle Duration Factor slider is still hidden: in this VLC 4 engine it made ASS / SSA subtitles disappear.
- New Cone Player texts are in English in every language for now.
- The Linux version is a beta, with its own release.

</details>

<details>
<summary>Juxtopposed's Figma design</summary>

Cone Player is built from Juxtopposed's [VLC Redesign Figma file](https://www.figma.com/community/file/1691465999134370980/vlc-redesign) and her [video](https://youtu.be/ERFeOgqk324): every size, color and spacing comes from her frames. Two of them:

| | |
|---|---|
| **Settings**<br><img src="docs/images/figma-settings.png" alt="Settings in the Figma design"> | **Keyboard Shortcuts**<br><img src="docs/images/figma-shortcuts.png" alt="Keyboard Shortcuts in the Figma design"> |

</details>

## Coming next

- **Linux**: tests on real hardware (sound, GPU video) before the beta label goes.

Found a bug? Open an [issue](https://github.com/RedMoonpooop/vlc-redesign-juxtopposed/issues).

## Credits

- **Design:** ["VLC Redesign" by Juxtopposed](https://www.figma.com/community/file/1691465999134370980/vlc-redesign) ([video](https://youtu.be/ERFeOgqk324)), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Changes were made to fit it to VLC.
- **Based on [VLC media player](https://www.videolan.org/vlc/)** by VideoLAN and its contributors. Cone Player is GPLv2 or later like VLC (libVLC LGPLv2.1 or later), and all its source is here. See [CREDITS.md](CREDITS.md) and the upstream [VLC README](https://code.videolan.org/videolan/vlc/-/blob/master/README.md) for the full project notes.
- **Fonts:** Inter and DM Mono, SIL Open Font License.
- **Films in the screenshots** (Blender Foundation open movies, [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/)):
  - *Sintel*, © copyright Blender Foundation | [durian.blender.org](https://durian.blender.org/)
  - *Big Buck Bunny*, © copyright 2008, Blender Foundation | [www.bigbuckbunny.org](https://peach.blender.org/)
  - *Tears of Steel*, (CC) Blender Foundation | [mango.blender.org](https://mango.blender.org/)
- **Original project by [StickyGonzales](https://github.com/StickyGonzales)** with [Claude](https://claude.ai/code); this fork carries the Linux builds only.

Cone Player is an independent project, not affiliated with or endorsed by VideoLAN or Juxtopposed. VLC, VLC media player and VideoLAN are trademarks of the VideoLAN non-profit. Details in [CREDITS.md](CREDITS.md).


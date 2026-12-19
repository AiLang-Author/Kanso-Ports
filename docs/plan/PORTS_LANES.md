# Ports lanes

The 156 green rows are the finished part of the easy native list in `PORTS_STATUS.md`. That list is 164 ports: Haiku applications whose recipes need nothing beyond the system image. It is the desk log for that slice. It is not the catalog.

Upstream HaikuPorts `afd0bcc` has **3949 recipes** in **3560 ports**. A port is one program directory. Version recipes in that directory count once.

This fork, `88a75025b`, still has **2148 recipes** in **1971 ports**. The other **1589** ports stay upstream-only. Earlier commits removed libraries Ubuntu already ships, Linux terminal programs, GTK apps with nothing to adapt, binary-only drops, and drivers Linux already supplies. They stay in this triage so the full tree is visible. They are not copied back into the fork.

Every port is one row in `ports-lanes.tsv`.

Ardour is not one of those rows. Its native UI is one program of work, written in `docs/plan/ardour-beapi-ui.md`: the whole GTK editor, including the menus, the piano roll, automation curves, and every dialog. No phase of that program is a release cut.

## Order of work

1. **haiku-addon.** Close this lane first. The core add-ons already live in the OS tree. The extras HaikuPorts split into the ports tree land in `src/kanso/add-ons` too.
2. **native-app.** The big pile. Adapt each one onto the Kanso kits.
3. **hosted-app**, including the libretro cores. Those are Linux programs on SDL. Keep that UI and build them on the Linux stack.
4. **data.** No source port. The files package as they are.
5. Libraries, language modules, dev tools, commands, and platform ports stay as triaged. They are not the app port.

## What each lane is for

| Lane | What it is | What we do with it |
|---|---|---|
| native-app | A Haiku or Be application | Adapt the sources onto the Kanso kits. Largest remaining pile. |
| haiku-addon | Translator, screensaver, decorator, input method, or Tracker add-on | Core OS feature. Close this lane into the OS tree before the native apps. |
| hosted-app | Qt, KDE, GTK, SDL, a browser, a mail client, a game, or a libretro core | Keep that UI and build it on the Linux stack. Wine, Iceweasel, and the libretro cores are this lane. Libretro is SDL. |
| command | A terminal program | Build it as a Linux command. |
| library | A shared library or framework | Use the distro copy when Ubuntu already ships it. Build a recipe when an app needs one the image lacks. |
| language-module | A Python, Perl, Lua, or other language package | Install it when an app needs it. |
| dev-tool | A compiler, debugger, VCS, or build tool | Use the image toolchain. |
| data | Fonts, dictionaries, themes, or game data | No port. Package the files. |
| platform | Boot, filesystems, firmware, printers, or drivers | Linux already supplies these. |
| meta | `meta_portsfile` | A build switch, not a program. See below. |

## Counts

Libretro's 76 cores are in hosted-app. There is no separate emulator lane.

| Lane | In this fork | Upstream only | Total |
|---|---:|---:|---:|
| native-app | 257 | 6 | 263 |
| haiku-addon | 36 | 14 | 50 |
| hosted-app | 622 | 355 | 977 |
| command | 23 | 277 | 300 |
| library | 397 | 684 | 1081 |
| language-module | 340 | 17 | 357 |
| dev-tool | 126 | 169 | 295 |
| data | 155 | 6 | 161 |
| platform | 14 | 61 | 75 |
| meta | 1 | 0 | 1 |
| **Total** | **1971** | **1589** | **3560** |

## Add-ons

Haiku keeps the real add-ons in the OS tree (`src/add-ons`: translators, decorators, screensavers, Tracker add-ons, input methods) and then scattered more of the same kind through HaikuPorts. The first-party translators already build from `src/kanso/add-ons/translators` (BMP, GIF, HVIF, ICO, JPEG, PCX, PNG, PPM, PSD, RTF, SGI, STXT, TGA, TIFF, WebP). Decorators, screensavers, and the first-party Tracker add-ons are in `src/haiku-upstream/src/add-ons`.

The 36 add-on ports still in this fork are the extras. They close into `src/kanso/add-ons`, not onto the desk-app list. Format translators and the IFF catalog belong with the translators. Input methods belong with the input server. Tracker add-ons belong with Tracker. FlatStyle belongs with the decorators.

These rows were filed as add-ons and are whole applications, so they stay in the ports tree: Lava, the VNC server, Barrier, Synergy, and Tagaini Jisho. The upstream-only screensaver packs stay dropped.

## Data and the meta package

Data ports are fonts, dictionaries, themes, and game files. Nothing in them is adapted to the kits.

`meta_portsfile` is one recipe, `meta-ports/meta_portsfile`. It has no source and installs nothing. HaikuPorter sets `BUILD_REQUIRES` to `$portsfileAsRequires`, which means "build every port named in a ports file." It is a switch for a bulk build, which is why it looked like a 3561st program.

## Native apps not on the desk

Of the 257 native apps still in the fork, **147** already have a row on the desk list. **110** do not. Sixteen other desk rows are a command, an add-on, a library, or a small dev tool that was syntax-checked with the easy set. KansoDepot is the 164th desk row and now lives in the OS tree, so it has no recipe row here.

The upstream-only native apps are `benormal`, `drive_encryption`, `helpviewer`, `lnlauncher`, `quickres`, and `sync_modular`. LnLauncher and QuickRes were dropped on purpose.

These 110 are the rest of the kit-style pile. Eight are held: WindowTailor, Kottan, USBDeskbar, NetWorker, midisynth, HyperStudio, Sawteeth, and Sum-It. `internalmidi` and `mev` are already on the desk list as not started. The six yellow rows stay yellow.

### app-text

- `aobook` — Aozora Bunko text viewer.

### games-misc

- `aceofwands` — A tarot card reading application.

### haiku-apps

- `3dmov` — Play movies on 3D objects.
- `album` — An image viewer/organiser designed for BeOS-compatible systems.
- `aplayer` — A player for Amiga modules and other formats.
- `archiver` — An archiving/compression application for Haiku.
- `armyknife` — The all-in-one metadata editor for audio and MPEG files.
- `artpaint` — A native painting and image editing program.
- `beaccessible` — An Access-like front-end to SQLite.
- `beam` — A full-featured e-mail client.
- `becasso` — A paint and imaging software.
- `beezer` — Archive manager similar to WinZip.
- `beget` — A GUI frontend to the command-line downloader wget.
- `behappy` — An HTML documentation viewer.
- `beindexed` — Search through your files with ease!
- `bemobile` — Manage contacts and messages stored on a mobile phone.
- `bepdf` — The PDF viewer for Haiku.
- `bephotomagic` — Paint & image manipuator for Haiku.
- `bepodder` — A media aggregator (and more).
- `bescreencapture` — A screen recorder utility.
- `beton` — A native music player and tag editor.
- `bghostview` — A port of KGhostview for X11/KDE.
- `blogpositive` — An application for easy blogging.
- `burnitnow` — An application to burn audio and data discs.
- `calendar` — A native calendar application.
- `capitalbe` — A finance manager.
- `caya` — A multi-protocol IM client.
- `chat_o_matic` — A multi-protocol IM client.
- `cherry_blossom` — A media player for the Haiku Operating System.
- `clipdinger` — A tool to manage a history of the system clipboard.
- `clockwerk` — A multimedia compositing tool.
- `cmake_haiku` — A native GUI for CMake.
- `converttolf` — A small tool to turn CRLF into LF without fuss!
- `djvuviewer` — A viewer for DjVu files.
- `documentviewer` — A viewer supporting PDF and DJVU files.
- `drumcircle` — Simple sequencer with Hippie AI.
- `einsteinium` — Monitor applications and system services.
- `fairtrade` — A simple to use point of sale system and product management.
- `fakbetur` — An accounting application for Haiku.
- `feedgator` — Feed the Gator.
- `ffmpeggui` — A graphical front-end for ffmpeg.
- `filer` — An automated file management and sorting system.
- `genio` — The Haiku IDE.
- `haikuplot` — An interface to the commandline program gnuplot.
- `haikutodo` — Manage your task list and sync it with online services.
- `haikutwitter` — Native Twitter client for Haiku.
- `haikuutils` — A tool collection to manage and explore the lower levels of Haiku.
- `haipo` — A gettext Portable Object editor for translators.
- `haiqr` — QR generator for Haiku.
- `hare` — Haiku Audio Ripper Encoder.
- `heidi` — Native IDE for Haiku.
- `helios` — CD Burning App for Haiku.
- `hyperstudio` — Multitrack audio recording and editing suite. Held.
- `ideam` — An integrated development environment (IDE).
- `koder` — A code editor.
- `kottan` — A viewer and editor for flattened BMessages. Held.
- `kovel` — A 3D voxel editor for Linux, Haiku and Windows.
- `launchpad` — A simple BeOS application/file/folder launcher.
- `maps` — A map application.
- `masterpiece` — New way to create opendocument compatible books/documents.
- `medo` — A media editor exclusively built for Haiku.
- `midisynth` — A simple software MIDI keyboard. Held.
- `moe` — A cute mascot on the active window.
- `networker` — A native REST API client. Held.
- `paladin` — An open source integrated development environment (IDE).
- `pe` — A programmer's editor.
- `pecobeat` — A MIDI drum computer.
- `photograbber` — A tool to download/delete pictures from digital cameras.
- `pogger` — Simple Atom/RSS feed aggregator.
- `ponyexpress` — A cloud file syncing application.
- `projectconceptor` — A basic graph application.
- `puremail` — Native Haiku IMAP/SMTP mail client with calendar and address book.
- `purewriter` — Fast LibreOffice and MS Word compatible word processor.
- `recibe` — A cooking recipe manager.
- `renga` — XMPP client for Haiku.
- `sanity` — A GUI frontend for SANE.
- `sawteeth` — A Soft-synthesizer with tracker. Held.
- `scriptureguide` — Bible study tool that supports a wide variety of Bibles.
- `seeker` — A file management program similar to Windows Explorer.
- `sequitur` — An advanced MIDI sequencer.
- `simplyvorbis` — A program to rip CDs into digital music files.
- `stlover` — A powerful tool for viewing and manipulating 3D STL models.
- `streamradio` — Find and listen to internet radio stations.
- `sum_it` — A native spreadsheet application. Held.
- `svgear` — An advanced SVG viewer and vector graphics tool suite.
- `textworker` — A small utility for text transformations and cleanup.
- `torrentor` — A torrent client.
- `ubertuber` — A tool to play back online videos in MediaPlayer.
- `ultradv` — A video editor for Haiku.
- `usbdeskbar` — A little tool that notifies when a USB devices is connected or disconnected. Held.
- `waveview` — A simple audio wave viewer.
- `whisper` — VoIP for Haiku.
- `windowtailor` — An application to adjust the properties of open windows. Held.
- `wonderbrush` — A native editor for vector/bitmap graphics.
- `xrs` — A simple rhythm station for creating music loops.
- `yab_buildfactory` — A buildfactory for yab programs.
- `yab_ide` — An integrated development environment for yab.
- `yab_localizer` — A localizer tool for yab programs.

### haiku-games

- `besol` — Easily create and play games of solitaire.
- `criticalmass` — A game of chain reactions taking place in a nuclear reactor.
- `guitarmaster` — A game of musical skill and fast fingers.
- `nogravity` — A space shooter in 3D 'a la Wing Commander'.
- `puri` — A 2D and 3D chess game.
- `w6` — A strategy game simulating a world wide war.

### haiku-misc

- `quicktour` — A quick tour of Haiku, aimed at new users.
- `yoshi` — Yab over the Shell Interface.

### mail-client

- `scooby` — Full featured e-mail client.

### media-sound

- `cantus` — A simple synced-lyrics music player.

### net-misc

- `berdp` — A native GUI for RDesktop.

### www-servers

- `robinhood` — A Haiku-native HTTP/1.1 server.

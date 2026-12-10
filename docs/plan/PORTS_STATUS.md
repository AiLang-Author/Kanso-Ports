# RenkuPorts status

Living list for the easy Haiku-native ports. 161 ports.
The opening set had no package requirements beyond the system image, plus `makefile_engine`, and no patches.
The later rows are other apps with no package requirements beyond the system image.
The VFS work is handed off and is not tracked here.

Checked 2026-12-09 against the kit headers with host g++.
Green means every translation unit compiles. The application
programs are not linked into an image. Input-server add-ons
from these ports are modules. Image staging copies them to
`/usr/lib/renku/add-ons/input_server/`.

| Status | Meaning |
|---|---|
| green | Sources are in `src/kanso/apps` and the translation units compile. |
| yellow | In the tree, with a gap that is not a compile error of the app itself. |
| red | Compile failed. The breakage cell is the first error. |
| not started | Not attempted. |

Counts: 130 green, 6 yellow, 15 red, 10 not started.

Triage of the 15 red rows. Leave a group alone until the missing piece exists.

- Game kit, parked: babybe, bemines, bespider, bshisen, lightsoff, minesweeper, organizer, scoundrel, timebomb, wakeup.
- Decorators, parked: hakidecors. The decorator add-on uses private app_server types.
- Tried again and still red: eventual, querywatcher, stylededitplus, taskmanager. The note on the row is the first error.

The not-started rows are media and network clients and the large applications.

A dropped port is deleted from this repository, recipe and sources. Screensavers and LnLauncher are deleted. A port that is only a window on a Linux program keeps the Haiku window and calls that program. VWGet calls wget. Melt calls xorriso. Weather calls curl. HaikuWebSearch calls xdg-open.


Depot: the green and yellow apps are the catalog. No package is published yet. The `package` tool that writes an hpkg is not ported.


| Port | Status | Category | Prominence | What it is | Notes |
|---|---|---|---:|---|---|
| 2048 | green | haiku-games | 100 | The tile-matching game 2048 | High-score path uses `find_directory` instead of `/boot`. The old `sprintf` wrote a buffer over itself. Sources are in `src/kanso/apps/haiku2048`. |
| 2dphysicsdemo | green | sci-physics | 1000 | 2D Physics demo | No source change. Sources are in `src/kanso/apps/2dphysicsdemo`, output name `2dPhysicsDemo`. |
| 2pow | green | haiku-games | 300 | 2048 game clone for Haiku | `private/interface/AboutWindow.h` is the public `<AboutWindow.h>`. Sources are in `src/kanso/apps/2pow`. |
| 8dock | green | haiku-apps | 100 | App and file launcher | Same `dev_t` / `ino_t` widening as Remember, in `EntryMoved`. Sources are in `src/kanso/apps/8dock`, output name `8Dock`. |
| a_book | green | haiku-apps | 100 | A small calendar application with reminders | `KernelKit.h` in this directory includes `OS.h` and `image.h`. The output name is `A-Book`. Sources are in `src/kanso/apps/a_book`. |
| aesaddon | green | haiku-apps | 1000 | Tracker add-on to encrypt files using AES cipher | No source change. The makefile names the binary `AESAddOn-D`. Sources are in `src/kanso/apps/aesaddon`. |
| alivejournal | green | haiku-apps | 100 | A client for the LiveJournal online journalling community | `<NetworkKit.h>` is `<NetEndpoint.h>`. Sources are in `src/kanso/apps/alivejournal`, output name `AliveJournal`. |
| animator | green | haiku-apps | 1000 | A small stop-motion tool | `list` and its iterator are `std::list`. Sources are in `src/kanso/apps/animator`. |
| app2png | green | dev-util | 1000 | Turn legacy BeOS application icons into PNGs | No source change. Sources are in `src/kanso/apps/app2png`, output name `app2png`. |
| attrify | green | haiku-apps | 1000 | A powerful attribute editor for Haiku | `kernel/fs_attr.h` is `<fs_attr.h>`. Sources are in `src/kanso/apps/attrify`, output name `Attrify`. |
| auralillusion | green | media-sound | 1000 | An audio sample editor | `LOAD.h` includes `FilePanel.h`. The two `MessageReceived` handlers call `BWindow`. Sources are in `src/kanso/apps/auralillusion`, output name `Ai4`. |
| backup | green | haiku-apps | 1000 | A backup application for Haiku | No source change. Sources are in `src/kanso/apps/backup`. |
| bafx | green | haiku-apps | 1000 | A file manager for Haiku | `kernel/fs_attr.h` is the flat `<fs_attr.h>`. `struct tm` needs `<ctime>`. A missing file reports `B_ENTRY_NOT_FOUND`. Sources are in `src/kanso/apps/bafx`. |
| bamkeys | green | haiku-apps | 1000 | Spatially map your display to navigate windows with the keyboard | The preflet and the input-server filter compile. `add-ons/input_server/InputServerFilter.h` is `<InputServerFilter.h>`. `shared/Prefs.cpp` replaces the gcc2 `libPrefs.a`. Also provides an add-on. Sources are in `src/kanso/apps/bamkeys`. |
| batchrename | green | haiku-apps | 1000 | An application and Tracker add-on to rename multiple files at once | The source group list owns its items, `BObjectList<Group, true>`. The rename-group list does not. `localtime_r` needs `<ctime>`. Sources are in `src/kanso/apps/batchrename`, output name `batchrename`. |
| bdirectconnect | green | haiku-apps | 1000 | A P2P file sharing client for the Direct Connect Protocol | `private/interface/ColumnListView.h` and `ColumnTypes.h` are the public headers. `BONE_BUILD` selects the POSIX sockets. Sources are in `src/kanso/apps/bdirectconnect`, output name `BDirectConnect`. |
| bebattle | green | haiku-games | 1000 | A fun strategy board game | No source change. Sources are in `src/kanso/apps/bebattle`. |
| bebuilder | green | haiku-apps | 1000 | GUI designer for BeOS | Local `StringList.h` is included by path so it is not the kit header. A NUL byte is written with `Write("", 1)`. Debug output prints `ostrstream::str()`. Sources are in `src/kanso/apps/bebuilder`, output name `BeBuilder`. |
| becheckers | green | haiku-games | 1000 | A simple checkers game for two players | No source change. Sources are in `src/kanso/apps/becheckers`, output name `BeCheckers`. |
| befar | green | haiku-apps | 1000 | A two-panel filemanager | `<Be.h>` is the public file, entry, directory, and string headers. `<NetworkKit.h>` is `<NetAddress.h>` and `<NetEndpoint.h>`. Digit grouping writes through `LockBuffer`. Node-monitor `device` and `node` are read as `int32` and `int64`. `B_NOT_ALLOWED` is the same value as `B_ERROR`. The CD engine is not in the makefile. Sources are in `src/kanso/apps/befar`, output name `BeFAR`. |
| belife | green | haiku-apps | 1000 | Conway's Game of Life | `map.h` is `<map>`. The debug print uses `std::cout`. Sources are in `src/kanso/apps/belife`. |
| benettris | green | haiku-games | 1000 | Tetris client and server | Default arguments stay on the declarations. `accept` takes `socklen_t`. The receiver thread is `thread_func`. The player-number case is a signed byte. Sources are in `src/kanso/apps/benettris`, output name `BeNetTris`. |
| beohms | green | haiku-apps | 1000 | Ohm's Law calculator | `main()` had no return type. It is `int main` now. Sources are in `src/kanso/apps/beohms`. |
| beostilink | green | haiku-apps | 1000 | A port of GTKTILink for BeOS | Default arguments stay on the `MsgBox` declaration. Sources are in `src/kanso/apps/beostilink`. |
| bephonebook | green | haiku-apps | 1000 | A phone book manager | `be/kernel/fs_attr.h` is `<fs_attr.h>`. Column types stored in a `BList` are read back through `intptr_t`. Sources are in `src/kanso/apps/bephonebook`. |
| betex | green | haiku-apps | 1000 | A TeX source text graphical editor | The old `be/` includes are the public headers. The window runs `latex` and `pdflatex`. Sources are in `src/kanso/apps/betex`. |
| bevexed | green | haiku-games | 300 | A maddeningly-addictive puzzle game | `BObjectList` takes ownership as a template argument, `BObjectList<BString, true>`, not as a second constructor argument. Sources are in `src/kanso/apps/bevexed`. |
| bong | green | haiku-games | 1000 | BeOS version of Pong | `KernelKit.h` in this directory includes `OS.h` and `image.h`. The old `device/` and `media/` prefixes are the public headers. `BJoystick` reads evdev. Sources are in `src/kanso/apps/bong`. |
| bookmarkconverter | green | haiku-apps | 1000 | A tool to convert browser bookmarks | No source change. Sources are in `src/kanso/apps/bookmarkconverter`, output name `bookmarkconverter`. |
| brie | green | haiku-apps | 1000 | An IDE for rapid development of apps | `URLView.cpp` includes `Clipboard.h`. Sources are in `src/kanso/apps/brie`, output name `BRIE`. |
| bsap | green | haiku-apps | 1000 | A desktop app to use various dictionaries | `strstr` results stay `const char*`. Clipboard text length is `ssize_t`. `bydpdict.cpp`, `engine_sq2.cpp`, and `main.cpp` are not in the makefile. Sources are in `src/kanso/apps/bsap`, output name `BSAP`. |
| bsnow | green | haiku-apps | 1000 | An app to make it snow | No source change. Sources are in `src/kanso/apps/bsnow`. |
| butterfly | green | haiku-apps | 1000 | A picture browser based on the translators | `B_BACKGROUND_ERASE_TEXT` is `B_BACKGROUND_TEXT_OUTLINE`. `oldPrefsView.cpp` is not in the makefile. Sources are in `src/kanso/apps/butterfly`. |
| catkeyseditor | green | haiku-apps | 300 | A tool to translate catkeys used to localize Haiku apps | The editor compiles. `CatKeyStore` and the translation widgets live in `shared/`. The Pootle client is a second program and is not in this build. Sources are in `src/kanso/apps/catkeyseditor`, output name `CatKeysEditor`. |
| cdplayer | green | haiku-apps | 1000 | A 'remote control' for the CD-ROM drive | Plays `/dev/sr*` through the Linux CDROM ioctls. Sources are in `src/kanso/apps/cdplayer`. |
| clipup | green | haiku-apps | 1000 | A tool to manage multiple clipboards | The application, both filters, and the device compile. `string` and `vector` are `std::string` and `std::vector`. The watcher thread returns `int32`. Sources are in `src/kanso/apps/clipup`. |
| colors | green | haiku-apps | 1000 | A color picker like that in Adobe Photoshop | The cursor hotspot is `0xFF`. An `unsigned char` cannot hold `-1`. Sources are in `src/kanso/apps/colors`. |
| commandtimer | green | haiku-apps | 1000 | Execute or repeat commands after a countdown | No source change. Sources are in `src/kanso/apps/commandtimer`. |
| connect4 | green | haiku-games | 1000 | The well known board game Connect Four | No source change. Sources are in `src/kanso/apps/connect4`. |
| conway | green | haiku-apps | 1000 | A simple implementation of Conway's Game of Life | `time()` needs `<ctime>`, and `nothrow` is `std::nothrow`. Sources are in `src/kanso/apps/conway`. |
| copynametoclipboard | green | haiku-apps | 1000 | A Tracker add-on to get the path to a file quick and easy | No source change. Sources are in `src/kanso/apps/copynametoclipboard`. |
| debugmonitor | green | haiku-apps | 1000 | A tiny but useful software for debugging | Scribble is a separate sample and DebugClient is a static library. Neither is in the build. Sources are in `src/kanso/apps/debugmonitor`. |
| deeperpeople | green | haiku-apps | 1000 | A contacts application | Default arguments stay on the declarations. Node-monitor `device`, `node`, and `directory` are read as `int32` and `int64`. Sources are in `src/kanso/apps/deeperpeople`. |
| deskbareyes | green | haiku-apps | 1000 | Deskbar is watching you! | No source change. Sources are in `src/kanso/apps/deskbareyes`, output name `DeskbarEyes`. |
| desknotes | green | haiku-apps | 1000 | A tool to put simple sticky notes on the Desktop | No source change. Sources are in `src/kanso/apps/desknotes`. |
| dockbert | green | haiku-apps | 1000 | A dock-like Deskbar alternative | `locale/Locale.h` is `<Locale.h>`. Node-monitor `device` and `node` are read as `int32` and `int64`. Team ids stored in a `BList` are read back through `intptr_t`. Sources are in `src/kanso/apps/dockbert`, output name `Dockbert`. |
| emailviews | green | haiku-apps | 1000 | Native query-based email client | `mail/` and `private/` prefixes are the public headers. Node-monitor `device` and `node` are read as `int32` and `int64`. Sources are in `src/kanso/apps/emailviews`, output name `EmailViews`. |
| filecropper | green | haiku-apps | 1000 | A tool to truncate files of any kind | No source change. Sources are in `src/kanso/apps/filecropper`, output name `FileCropper`. |
| filwip | green | haiku-apps | 1000 | A tool to clean temporary and unwanted files | Node-monitor `device`, `node`, and directory ids are read as `int32` and `int64`. `RLIMIT_NOVMON` has no Linux equivalent, so that call returns without setting a limit. Sources are in `src/kanso/apps/filwip`. |
| finance | green | haiku-apps | 1000 | Manage all your finances with this easy-to-use app! | No source change. Sources are in `src/kanso/apps/finance`, output name `Finance`. |
| flyingtroll | green | haiku-apps | 300 | A simple app for browsing local documentation | No source change. Sources are in `src/kanso/apps/flyingtroll`. |
| foldershaper | green | haiku-apps | 1000 | A tool to retro-fit looks and layout of existing folders | No source change. Sources are in `src/kanso/apps/foldershaper`. |
| fontboy | green | haiku-apps | 1000 | A small application to show your installed fonts | The app's `ColorItem.h` and `ColorPreview.h` are included by path, so they are not the kit headers of the same name. `os/support/ByteOrder.h` is `<ByteOrder.h>`, and `htonl` needs `<arpa/inet.h>`. `TestFFont.cpp` and the SplitPane demo are separate programs and are not in the Makefile. Sources are in `src/kanso/apps/fontboy`, output name `FontBoy`. |
| fortuna | green | haiku-apps | 1000 | A small GUI for showing the well known fortunes | No source change. Sources are in `src/kanso/apps/fortuna`, output name `Fortuna`. |
| friss | green | haiku-apps | 1000 | RSS and ATOM feeds reader | Old `be/` and `storage/` prefixes are the public headers. The unused synchronous listener and `DataReceived` are gone. Feeds load through `BUrlProtocolRoster::MakeRequest`, and the body is a `BMallocIO`. `BUrl` takes the encode flag. `BObjectList` takes the block size only. `time` needs `<ctime>`. `___parse_rdf.cpp` is not in the Jamfile and is excluded. `UrlProtocolRoster.h`, `UrlRequest.h`, and `UrlProtocolListener.h` are on lane/url and are not on the PORTS tree yet. Sources are in `src/kanso/apps/friss`, output name `friss`. |
| ftppositive | green | haiku-apps | 1000 | A simple graphical FTP client | Linux sockets replace `sin_len` and `SO_NONBLOCK`. The EUC-JP and Shift-JIS encoder add-ons compile and are not in the application. Also provides an add-on. Sources are in `src/kanso/apps/ftppositive`. |
| functionplotter | green | haiku-apps | 1000 | Plots an abitrary number of functions in parameter form | `be/support/List.h` is `<List.h>`. `cout` is `std::cout`. Sources are in `src/kanso/apps/functionplotter`. |
| genesis_commander | green | haiku-apps | 1000 | A traditional two pane filemanager | Node-monitor `device` and `node` are read as `int32` and `int64`. Sources are in `src/kanso/apps/genesis_commander`, output name `GenesisCommander`. |
| globe | green | haiku-apps | 100 | A web editor | The app's `ToolBar.h` is included by path, so it is not the kit `BToolBar`. Sources are in `src/kanso/apps/globe`, output name `Globe`. |
| gloom3d | green | haiku-games | 1000 | Port of the Boom3D Quake-like engine to Haiku | No source change. The frame is a `BDirectWindow`. The makefile names the game kit, and no game-kit header is included. Sources are in `src/kanso/apps/gloom3d`, output name `Gloom3D`. |
| goingdown | green | haiku-apps | 1000 | A Gopher Client for Haiku | No source change. Sources are in `src/kanso/apps/goingdown`, output name `GoingDown`. |
| haikuwebsearch | green | haiku-apps | 1000 | A search application | The search button runs `xdg-open` on the query URL. Sources are in `src/kanso/apps/haikuwebsearch`. |
| hdialog | green | haiku-apps | 1000 | Create GUI dialogs from shell scripts | No source change. Sources are in `src/kanso/apps/hdialog`, output name `hdialog`. |
| hexvexed | green | haiku-games | 1000 | A tile puzzle game for Haiku | No source change. Sources are in `src/kanso/apps/hexvexed`. |
| iff_catalog | green | haiku-misc | 1000 | Catalog add-on for IFF locale files | No source change. The makefile output name is `IFF`. Also provides an add-on. Sources are in `src/kanso/apps/iff_catalog`. |
| imagetoicon | green | haiku-misc | 1000 | Tracker add-on which creates BeOS style bitmap icons from images | No source change. Also provides an add-on. Sources are in `src/kanso/apps/imagetoicon`, output name `ImageToIcon`. |
| jammin | green | haiku-apps | 1000 | The Jamfile Administrator | `iostream.h` is `<iostream>`. Default arguments stay on the declarations. Sources are in `src/kanso/apps/jammin`. |
| joystickutilizer | green | haiku-apps | 1000 | Converts joystick signals to keyboard events | The application and the input device compile. `BJoystick` reads evdev and names the sticks `joystick1` onward. Also provides an add-on. Sources are in `src/kanso/apps/joystickutilizer`. |
| kansodepot | green | haiku-apps | 1000 | Package manager, renamed from HaikuDepot | The visible name is KansoDepot. Requests still go to `https://depot.haiku-os.org`. Install and uninstall return `B_NOT_SUPPORTED` and say "not yet". Dump-export models are generated from the depot JSON schemas. The solver windows are the package server's ProblemWindow and ResultWindow. A bearer token is stored as the authentication password. Sources are in `src/kanso/apps/kansodepot`, output name `KansoDepot`. |
| keycursor | green | haiku-apps | 1000 | Control your mouse with the keyboard | The preflet and the add-on compile. The preflet is built with `I_AM_THE_PREFLET`. The old `add-ons/input_server` headers are the public input-server headers. Also provides an add-on. Sources are in `src/kanso/apps/keycursor`. |
| keymapswitcher | green | haiku-apps | 1000 | An easy to use Keymap Switcher | The preference and the filter compile. Sources are in `src/kanso/apps/keymapswitcher`. |
| lockworkstation | green | haiku-apps | 1000 | Lock your Haiku workstation | The application and the preflet compile. `KernelKit.h` in this directory includes `OS.h` and `image.h`. The preflet output name is `LockWorkstationPreflet`. Sources are in `src/kanso/apps/lockworkstation`. |
| matching-columns | green | haiku-games | 1000 | A matching game | High-score names are copied with `memcpy`, because a `char` array cannot be assigned. The `Display` default argument stays on the declaration. Sources are in `src/kanso/apps/matching-columns`, output name `matching-columns`. |
| melt | green | haiku-apps | 1000 | A CD burning application | Haiku window over `xorriso`. An ISO path is written with `-as mkisofs`. A `/dev` path is burned. The upstream app is not imported. Sources are in `src/kanso/apps/melt`. |
| memochip | green | haiku-apps | 1000 | A simple desktop memo tool | `__declspec(dllexport)` was removed from `MCMiniIcon`. Sources are in `src/kanso/apps/memochip`. |
| microbe | green | haiku-apps | 1000 | Source code editor | The makefile builds the editor. The Python and LLVM plugins are not in it. Sources are in `src/kanso/apps/microbe`, output name `Microbe`. |
| minimizeall | green | haiku-apps | 1000 | Minimize all your apps with the press of a button! | No source change. Also provides an add-on. Sources are in `src/kanso/apps/minimizeall`, output name `MinimizeAll`. |
| mrpeeps | green | haiku-apps | 1000 | A simple, powerful contact manager | `LocaleRoster.h` is included by path so it is not the kit header. `B_NOT_ALLOWED` is `B_ERROR`, so the debug printer keeps the `B_ERROR` case. `time` and `localtime` need `<ctime>`. Sources are in `src/kanso/apps/mrpeeps`, output name `MrPeeps`. |
| netpulse | green | haiku-apps | 1000 | A replicant showing the network status | No source change. Sources are in `src/kanso/apps/netpulse`. |
| nightandday | green | haiku-apps | 1000 | Automatic desktop color changer | `time` and `localtime` need `<ctime>`. Sources are in `src/kanso/apps/nightandday`, output name `NightAndDay`. |
| niue | green | haiku-apps | 1000 | An easy to use but powerful development environment | Old `be/` prefixes are the public headers. `fstream.h` is `<fstream>`. Cursor bytes are `unsigned char`. `WIFCORED` is `WCOREDUMP`. Draw and scroll types are `int32` and `uint32`. Sources are in `src/kanso/apps/niue`, output name `Niue`. |
| openoriginpackage | green | haiku-apps | 1000 | A Tracker add-on to find the package a file originates from | No source change. The binary name is `Open Origin Package`. Sources are in `src/kanso/apps/openoriginpackage`. |
| pad | green | app-text | 1000 | A freeware notepad program, similar to Apple's Notepad app | The headers lived beside `code/`, so both directories are flattened into the app directory. Sources are in `src/kanso/apps/pad`. |
| peek | green | haiku-apps | 1000 | Free image browser and viewer | `time` needs `<ctime>`. The mouse actions are `long` and are passed to `Set` as `int32`. `B_BACKGROUND_ERASE_TEXT` is `B_BACKGROUND_TEXT_OUTLINE`. `FindData` writes the byte count as `ssize_t`. `ViewImage.cpp` is not in the Makefile. Sources are in `src/kanso/apps/peek`, output name `Peek`. |
| peggy | green | haiku-games | 1000 | A board game inspired by Mastermind(tm) | No source change. Sources are in `src/kanso/apps/peggy`, output name `Peggy`. |
| phantomlimb | green | haiku-apps | 1000 | Generate tones and test your discrimination of frequency deltas | `kernel/OS.h` is `<OS.h>`. `media/SoundPlayer.h` is `<SoundPlayer.h>`. `PI` is the build define. `LRUEntry.cpp` is not in the build. Sources are in `src/kanso/apps/phantomlimb`, output name `PhantomLimb`. |
| ponpokodiff | green | haiku-apps | 1000 | A tool to compare text files | Node-monitor `device` and `node` are read as `int32` and `int64`. `DiffData.h` includes `Path.h`. `TextFileFilter.cpp` includes `string.h`. `DirectoryData.cpp` is not in the upstream Makefile and is excluded. Sources are in `src/kanso/apps/ponpokodiff`. |
| ppviewer | green | haiku-apps | 1000 | Decrypts your PowerPacker encrypted files | `ppcrack.c` is a separate program and is not in the build. Sources are in `src/kanso/apps/ppviewer`, output name `ppviewer`. |
| qscope | green | haiku-apps | 1000 | A triggered oscilloscope application | `<MediaKit.h>` is `<MediaDefs.h>`. The subscriber, the DAC stream, and the ADC stream are in the sources. `FindMessage` uses the index overload. Sources are in `src/kanso/apps/qscope`, output name `QScope`. |
| quicklaunch | green | haiku-apps | 100 | A tool to quickly start any installed application | No source change. The Deskbar replicant is compiled into the executable, which is what the upstream Makefile does. Sources are in `src/kanso/apps/quicklaunch`. |
| randomizer | green | haiku-apps | 1000 | A random character sequence generator | No source change. Sources are in `src/kanso/apps/randomizer`. |
| rawaes | green | haiku-apps | 1000 | Command-line encryption utility | The `be/` include prefix is dropped. `using namespace std` made Gladman's `byte` collide with `std::byte`, so the file names `std::cout` and `std::endl`. Sources are in `src/kanso/apps/rawaes`, output name `rawaes`. |
| remember | green | haiku-apps | 300 | A small app to remember scheduled events | The column blob is `unsigned char` so values over 127 are not a narrowing conversion. Node-monitor `device` and `directory` are read as `int32` and `int64`, then stored in `dev_t` and `ino_t`. Sources are in `src/kanso/apps/remember`. |
| remotecontrol | green | haiku-apps | 1000 | Remote control your Haiku machines with ease! | The client, the server, the input filter, and the input device compile. Also provides an add-on. Sources are in `src/kanso/apps/remotecontrol`. |
| rename | green | haiku-apps | 1000 | A Tracker add-on to rename multiple files at once | The `be/` include prefix is dropped. The binary name is `ReName`. Sources are in `src/kanso/apps/rename`. |
| resourceedit | green | haiku-apps | 1000 | Graphical RSRC resource editor | The separator row uses `~0u` so the size is a `uint32`. `AboutWindow.cpp` is a vendored copy of the kit class and is not in the build. Sources are in `src/kanso/apps/resourceedit`. |
| romannumbers | green | haiku-apps | 1000 | A long-range bidirectional roman-to-decimal numbers converter | `time` needs `<ctime>`. Sources are in `src/kanso/apps/romannumbers`, output name `RomanNumbers`. |
| runprogram | green | haiku-apps | 1000 | A simple program for running a quick terminal command | `BObjectList` takes ownership as a template argument, `BObjectList<entry_ref, true>`. Sources are in `src/kanso/apps/runprogram`. |
| screenkeyboard | green | haiku-misc | 1000 | An onscreen virtual keyboard | The input device add-on compiles. The makefile output name is `screen_keyboard`. Sources are in `src/kanso/apps/screenkeyboard`. |
| serviceswatcher | green | haiku-apps | 1000 | Monitor the status of the system servers, Deskbar and Tracker | The `DrawItem` default argument stays on the declaration. Sources are in `src/kanso/apps/serviceswatcher`. |
| simplebackup | green | haiku-apps | 1000 | Graphical interface to run the zip command | `time()` needs `<ctime>`. Default arguments stay on the declarations. `CURRENT_S` is the select-directory message. `BackupQueue.cpp` is a second program, `SimpleBackupQueue`. Sources are in `src/kanso/apps/simplebackup`. |
| slayer | green | haiku-apps | 1000 | A tool to manage teams and threads | `private/shared/StringForSize.h` is `<StringForSize.h>`. `KernelKit.h` in this directory includes `OS.h` and `image.h`. Sources are in `src/kanso/apps/slayer`. |
| snapshot | green | haiku-apps | 1000 | Tracker add-on to take snapshots of files or folders | No source change. Sources are in `src/kanso/apps/snapshot`. |
| superfreecell | green | haiku-games | 1000 | A freecell clone | `time` needs `<ctime>`. Sources are in `src/kanso/apps/superfreecell`, output name `SuperFreeCell`. |
| superprefs | green | haiku-apps | 1000 | Control Panel with Categorization and Search for Haiku | `private/interface/AboutWindow.h` is the public `<AboutWindow.h>`. Sources are in `src/kanso/apps/superprefs`. |
| systeminfo | green | haiku-apps | 1000 | A system monitor for Haiku | `ColourPrefs.cpp` needs `DigitalView.h`, which is not in the archive, and is excluded. Sources are in `src/kanso/apps/systeminfo`, output name `SystemInfo`. |
| takenotes | green | haiku-apps | 1000 | A note taking application | `kernel/fs_index.h` is `<fs_index.h>`. `SettingsWindow.cpp` is not in the Makefile, and `SettingsWindow.h` is not in the archive. Sources are in `src/kanso/apps/takenotes`, output name `TakeNotes`. |
| taresizer | green | haiku-apps | 1000 | A tool to quickly manipulate images | No source change. Sources are in `src/kanso/apps/taresizer`. |
| thememanager | green | haiku-apps | 1000 | A tool to manage Haiku themes | The kit already defines `make_color`, so the R5 copy is gone. `be_apps/Tracker/Background.h` is `<Background.h>`. `be_apps/Deskbar/Deskbar.h` is `<Deskbar.h>`. `B_BACKGROUND_ERASE_TEXT` is `B_BACKGROUND_TEXT_OUTLINE`. `PulseAddon.cpp` is not in the makefile. Sources are in `src/kanso/apps/thememanager`, output name `ThemeManager`. |
| timecop | green | haiku-apps | 1000 | A tool to collect statistics about your computer usage | The makefile builds the application and the daemon. `BalkenWindow.cpp` is not in the makefile and is excluded. Sources are in `src/kanso/apps/timecop`, output name `TimeCop`. |
| timetracker | green | haiku-apps | 1000 | Keeps track of the time you spend on your various projects | `KernelKit.h` in this directory includes `OS.h` and `image.h`. Sources are in `src/kanso/apps/timetracker`. |
| tipster | green | haiku-apps | 100 | An application to display Haiku usage tips | Same AboutWindow include as 2Pow. Sources are in `src/kanso/apps/tipster`. |
| tolmach | green | haiku-apps | 1000 | A dictionary for Haiku | The unused `KernelExport.h` include is gone. Encode tables are in `tables.h`. Sources are in `src/kanso/apps/tolmach`. |
| toner | green | haiku-apps | 1000 | A tone generator | No source change. `TonePlayer` is a `BSoundPlayer`. Sources are in `src/kanso/apps/toner`. |
| trackrunner | green | haiku-apps | 1000 | A Tracker addon which runs commands and scripts on selected files | `private/shared/ToolBar.h` is `<ToolBar.h>`. `private/shared/CommandPipe.h` is `<CommandPipe.h>`. `private/tracker/IconMenuItem.h` is `<IconMenuItem.h>`. `BUrl` takes the encode flag. Also provides an add-on. Sources are in `src/kanso/apps/trackrunner`, output name `TrackRunner`. |
| transplus | green | haiku-apps | 1000 | Extension to the data-stream translation kit | `__declspec(dllexport)` was removed from `TranslatorWP`. `TransWP.cp` is built as `TransWP.cpp`. The output name is `libtransplus`. Sources are in `src/kanso/apps/transplus`. |
| trax | green | haiku-apps | 1000 | Find files by name and location | FastTraX and TraX, plus each Tracker add-on. GNU regex names need `_GNU_SOURCE`. Creation time is the `statx` birth time, and a filesystem that does not report one does not match. `B_NOT_ALLOWED` is the same value as `B_ERROR`. Sources are in `src/kanso/apps/trax`, output names `FastTraX` and `TraX`. |
| unicode_input_method | green | haiku-misc | 1000 | Unicode input method for Haiku | The input method compiles. Sources are in `src/kanso/apps/unicode_input_method`. |
| universalscroller | green | haiku-misc | 1000 | Enhanced input methods for BeOS and Haiku | The preferences application and the filter compile. `be/support/TypeConstants.h` is `<TypeConstants.h>`. Sources are in `src/kanso/apps/universalscroller`. |
| vcardpeople | green | haiku-misc | 1000 | Utilities to convert between VCard and BeOS 'Person' files | Two programs, `people2vcard` and `vcard2people`. Sources are in `src/kanso/apps/vcardpeople`. |
| virtualbelive | green | haiku-apps | 1000 | A basic video editing software | `<MediaKit.h>` is the public media headers. `media/`, `support/`, and `kernel/OS.h` are those headers. `list.h` is `<List.h>`. `AddOn` takes `int32*`. `VideoProducer.cpp`, `TrackView.cpp`, and `NodeParameterHandler.cpp` are not in the makefile. Sources are in `src/kanso/apps/virtualbelive`, output name `VirtualBeLive`. |
| vision | green | haiku-apps | 1000 | A fast and full-featured native IRC client | The old `app/`, `interface/`, and `storage/` prefixes are the public headers. Linux `fd_set` is a typedef, so the `struct` keyword is gone. `VERSION_STRING` is `0.10.6`. The Lua test scripts are not in the makefile. Sources are in `src/kanso/apps/vision`, output name `Vision`. |
| vncviewer | green | haiku-apps | 1000 | VNC Viewer for BeOS and Haiku | Little-endian x86 uses the Intel pixel swap. `FindInt32` takes `int32*`. Non-blocking reads use `O_NONBLOCK`. The zlib client is not in the makefile. Sources are in `src/kanso/apps/vncviewer`, output name `VNCViewer`. |
| vwget | green | haiku-apps | 300 | A visual version for GNU's wget | Haiku window over `wget`. The upstream app is not imported. Sources are in `src/kanso/apps/vwget`, output name `VWGet`. |
| weather | green | haiku-apps | 1000 | A simple weather application | Haiku window over `curl` and Open-Meteo. The upstream app is not imported. The URL kit request classes are not in the tree. Sources are in `src/kanso/apps/weather`. |
| webwatch | green | haiku-apps | 1000 | A time utility that runs inside the Deskbar | No source change. Sources are in `src/kanso/apps/webwatch`. |
| whereismymouse | green | haiku-apps | 1000 | Find your mouse pointer with animated concentric circles | No source change. Sources are in `src/kanso/apps/whereismymouse`. |
| wordclock | green | haiku-apps | 1000 | An imprecise clock | No source change. Sources are in `src/kanso/apps/wordclock`. |
| workspacenumber | green | haiku-apps | 1000 | A Deskbar replicant to display the current workspace number | `BPrivate::perceptual_brightness` is not in the headers, so the view keeps a local helper. Sources are in `src/kanso/apps/workspacenumber`. |
| zookeeper | green | haiku-apps | 1000 | Execute commands on multiple files | No source change. Sources are in `src/kanso/apps/zookeeper`. |
| bdhcalc | yellow | haiku-apps | 1000 | Fully functional 64bit calculator | Translates. The icon is a binary `Ressources/bdh.rsrc`, not an rdef, so nothing attaches it. Sources are in `src/kanso/apps/bdhcalc`. |
| binaryclock | yellow | haiku-apps | 1000 | A binary clock application and screensaver | The application compiles. The `SetTwentyFour` default argument stays on the declaration. The screensaver includes `ScreenSaver.h` and is not in the build. Also provides an add-on. Sources are in `src/kanso/apps/binaryclock`. |
| lingua | yellow | haiku-apps | 1000 | A multiple language translation utility | The application compiles. `NetworkKit.h` is `NetEndpoint.h` and `NetBuffer.h`. The resources are a binary `Lingua.rsrc`, not an rdef. Sources are in `src/kanso/apps/lingua`. |
| pecorename | yellow | haiku-apps | 1000 | A powerful renaming utility | The application compiles. The Tracker add-on is not in the build. Also provides an add-on. Sources are in `src/kanso/apps/pecorename`. |
| replicat | yellow | haiku-misc | 1000 | Neko the Replicat | `__declspec(dllexport)` was removed from `VuKitten`. The kitten pictures are a binary `replicat.rsrc`, not an rdef, so nothing attaches them. Sources are in `src/kanso/apps/replicat`. |
| shredder | yellow | haiku-apps | 300 | Safely delete files | The application compiles. The Tracker add-on in `Shredder-S` is not in the build. Sources are in `src/kanso/apps/shredder`. |
| babybe | red | haiku-apps | 1000 | Simple game for small children | `SimpleGameSound.h`. The game kit is not ported. |
| bemines | red | haiku-games | 1000 | More than a near-exact clone of the classic Windows game | `FileGameSound.h`. The game kit is not ported. `BObjectList` is also still constructed with the old `(count, owning)` arguments. |
| bespider | red | haiku-games | 300 | A spider solitaire clone for Haiku | `FileGameSound.h`. The game kit is not ported. |
| bshisen | red | haiku-apps | 1000 | BeOS tile matching game | `SimpleGameSound.h` and `FileGameSound.h`. The game kit is not ported. `map` does not name a type. |
| eventual | red | haiku-apps | 1000 | A time management system | `ostream.h` is not in the tree. The archive builds four programs. |
| hakidecors | red | haiku-misc | 1000 | Haki Decorators Pack for Haiku | `HakiDecorator.h` includes `DecorManager.h`, which is not in the tree. |
| lightsoff | red | haiku-games | 1000 | A puzzle game based on the original handheld game Lights Out | `FileGameSound.h`. The game kit is not ported. |
| minesweeper | red | haiku-games | 1000 | A Windows Minesweeper clone | `SimpleGameSound.h`. The game kit is not ported. |
| organizer | red | haiku-apps | 1000 | An organizer to keep track on your appointments, notes and stuff | `main.cpp` pulls in `game/DirectWindow.h`, which is not in the tree. |
| querywatcher | red | haiku-apps | 1000 | An application that monitors Tracker queries | `be/kernel/fs_info.h` is not on the include path. `Preference.h` and `CLVListItem.h` are missing too. |
| scoundrel | red | games-board | 1000 | A rogue-like card game | `FileGameSound.h` and `SimpleGameSound.h`. The game kit is not ported. `BObjectList` is also still constructed with the old `(count, owning)` arguments. |
| stylededitplus | red | haiku-apps | 1000 | An improved version of StyledEdit | `main.cpp` includes `App.h`, which is not in the archive. |
| taskmanager | red | haiku-apps | 1000 | Cool NT-like system and process monitor | `NetPositive.h` is not in the tree. |
| timebomb | red | haiku-apps | 1000 | A loud digital alarm clock | `SimpleGameSound.h`. The game kit is not ported. `cd.h` also includes `scsi.h`, which is not in the tree. |
| wakeup | red | haiku-apps | 1000 | An application that plays a sound after a given time | `FileGameSound.h`. The game kit is not ported. |
| amc | not started | media-sound | 1000 | A'dam Music Composer |  |
| beae | not started | haiku-apps | 300 | A well featured audio editor |  |
| bic | not started | haiku-apps | 1000 | WYSIWYG GUI designer |  |
| internalmidi | not started | haiku-apps | 1000 | A MIDI node creator |  |
| mev | not started | haiku-apps | 1000 | A MIDI/music sequencer |  |
| midikeyboard | not started | haiku-apps | 1000 | An on-screen MIDI Keyboard |  |
| nanodot | not started | haiku-apps | 1000 | A minimal pattern-based MIDI sequencer |  |
| q | not started | haiku-apps | 1000 | An interactive 'analogue' synth sequencer |  |
| samedi | not started | haiku-apps | 1000 | Play back audio samples via MIDI |  |
| sidplayer | not started | haiku-apps | 1000 | A replayer program for C64 music (SID tunes) for Haiku and Unix |  |

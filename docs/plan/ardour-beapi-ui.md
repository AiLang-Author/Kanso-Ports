# ARDOUR-UI-001: Native BeAPI UI for Ardour 9.11 on Kanso

| | |
|---|---|
| Author | placeholder |
| Date | 2026-12-19 |
| Status | Draft |
| Program | One program of work. Phased pull requests are an implementation order. No phase is a release cut. |
| Tree | Ardour 9.11 at `/data/sandboxes/ardour/work/src/ardour-9.11`. New UI under `src/kanso/`. Kanso repo `/users/admin/Projects/Kanso-Operating-System`. |

## Document placement

This is the landed copy, in the Kanso-Ports repository at `docs/plan/ardour-beapi-ui.md`. The UI code it describes will live in the OS tree under `src/kanso/apps/ardour`. Review passed on 2026-12-19. Do not install the UI into `/usr`.

## Overview

Ardour 9.11 on Kanso runs the GTK2 editor (`gtk2_ardour`, 299,951 lines) on an in-process X11 shim. Each X toplevel is a `BWindow`. Popup clients (Add Existing Media, Add Track, Name Session) have gone black: the decorator draws a tab, the client framebuffer stays RGB 0,0,0, and clicks hit invisible controls. That path is not the delivery vehicle for Ardour's own windows. This document does not design another general shim patch. It does specify one narrow `Shim.cpp` change so a plugin child drawable paints into the host frame's bitmap. Menus, the arrange, the mixer, and the dialogs stay `BView`s.

The replacement is a native Kanso UI: `BApplication`, `BWindow`, `BView`, `BMenuBar`, `BPopUpMenu`, `BListView`, and custom `BView` drawing. It calls the existing `libardour`, `libtemporal`, and `libevoral` engine. `Session`, `Route`, `Playlist`, `Region`, the audio backend, and the session file format stay as they are. `libs/tk` (bundled GDK/GTK), `libs/gtkmm2ext`, `libs/widgets`, `libs/canvas`, and the X11 shim stop being the toolkit for Ardour's own windows.

The port is the whole UI. A previous estimate that a native UI for new/open/save, transport, audio tracks, arrange, mixer, import, and WAV export might be 10–20k lines, and that the menu, the piano roll, automation curves, and the secondary dialogs were "a different project," is withdrawn. Those surfaces are required. The port is not done, and must not be described as done, until the full menu tree, the piano roll, automation curves, and every secondary dialog exist. An honest size for that UI is about 120–180 thousand lines of new C++17, not 15 thousand. Most of that is drawing, hit testing, and dialog wiring. The leaf of each command is a call that the GTK editor already makes.

Foreign plugin editors stay. The host frame is a root-parented X window that the shim turns into its own titled `BWindow`, kept equal to the host view's screen rectangle. The editor the plugin then creates is a child of that window. A narrow `Shim.cpp` change blits that child into the frame's bitmap. Custom editors are in scope. They are not a reason to keep GTK for Ardour's menus, canvas, or dialogs, and they are not a reason to put Ardour's own windows back on the shim. Control surfaces (`libs/surfaces`, 102,194 lines) stay as protocol code. The GTK GUI objects inside those modules are removed before cutover. The on-screen Preferences pages that configure them are native, and they are in scope, because Preferences is part of the dialog set.

## Background and motivation

### What was measured

Recount on 2026-12-19 of `.cc`, `.c`, `.h`, `.hh`, and `.cpp` under `/data/sandboxes/ardour/work/src/ardour-9.11`:

| Tree | Lines | Role |
|---|---:|---|
| `gtk2_ardour` | 299,951 | The UI being replaced. 376 top-level `.cc` files. |
| `libs/tk` | 837,511 | Bundled ydk/ytk/ytkmm and the SUIL copy that lives in that tree. Leaves the link for Ardour's own widgets. The prefix `libsuil` stays for LV2 embedding. See plugin embed. |
| `libs/ardour` | 236,163 | Stays. One added setter, `LV2Plugin::set_host_ui_container`, is the libardour exception named in Goals. |
| `libs/pbd` + `evoral` + `temporal` + `backends` + `audiographer` | 96,250 (33,980 + 14,917 + 13,342 + 25,910 + 8,101) | Stays. |
| `libs/canvas` | 17,632 | Cairo scene graph. Not ported. Replaced by `BView` drawing. |
| `libs/gtkmm2ext` + `libs/widgets` | 29,421 (14,904 + 14,517) | Fader, meter, knob, GTK actions, colors. Not ported. Replaced by native controls and by reimplemented UI-config and key-binding files. |
| `libs/surfaces` | 102,194 | Protocols stay. Every installed `surfaces/*.so` drops `libgtkmm2ext`, `libytkmm`, `libcanvas`, and `libwidgets`, and the translation units that remain drop toolkit includes, before cutover. Preference pages are native. |
| `libs/waveview` | canvas item + `Gdk::Pixbuf` | Not ported. Peaks come from `AudioSource::read_peaks`. |

The brief's 837,253 and 17,605 differ from this recount by a fraction of a percent (this recount included `.cpp`). The conclusion does not move.

`gtk2_ardour/ardour.menus.in` is 1,033 lines: 654 `<menuitem>` tags and 71 `<menu>` tags. `Popup` is a separate attribute (24 hits) and is not part of the 71. The menubar's top level is Session, Transport, Edit, Region (`RegionMenu`), Track (`TrackMenu`), View, Window (`WindowMenu`), and Help. Context popups after the menubar are the editor, mixer, recorder, preferences, and trigger tab buttons; `RulerMenuPopup`; `ProcessorMenu`; `ShuttleUnitPopup`; `RegionListMenu`; `MarkerShowMenu`; `RangeShowMenu`; and `PopupRegionMenu` (79 menuitems, 10 submenus).

Every dialog file named in the inventory exists. Line counts below are `wc -l` on the `.cc`. Where the brief said "approximate," the table is the recount. `processor_box.cc` is 5,037 lines, not ~5,700. The piano-roll widget the brief asked for is `pianoroll.cc` (3,382), not only `pianoroll_window.cc` (101). Note drawing for both the inline MIDI track and the detached roll goes through `midi_view.cc` (6,024).

### Why the GTK-on-shim path stops

The running binary is `/data/sandboxes/ardour/prefix/lib/ardour9/ardour-9.11.0`, launched by `/tmp/run-ardour.sh`. The shim is `src/kanso/libs/kanso_x11/src/Shim.cpp`. Known failures, recorded so the new UI does not repeat them:

- Region menus and several dialogs paint RGB 0,0,0. `B_NO_BORDER_WINDOW_LOOK` (19) stays black. Switching a live window to `B_BORDERED_WINDOW_LOOK` (20) adds a gray border and does not recover the client bitmap.
- `B_FLOATING_APP_WINDOW_FEEL` (4) left clients black. It is not the menu feel.
- `BWindow::Show` / `Hide` are a counter, not a flag. The constructor sets `fShowLevel = 1` (`src/kanso/kits/interface/Window.cpp` around the constructor). `Show` decrements. `Hide` increments. `IsHidden()` is `fShowLevel > 0`. A second `Show` without a matching `Hide` leaves the counter negative, and one later `Hide` does not hide the window.
- The decorator tab sits outside the client frame. `MoveOnScreen` accounts for the tab against the screen frame and does not account for the deskbar. Placement has to call `get_deskbar_frame` and keep the tab on screen and above the deskbar. The shim already does this for titled windows; native code must do it itself.
- The GTK file chooser (`sfdb_ui.cc`, `SoundFileOmega`) shows the raw POSIX tree and bypasses the Kanso document VFS. The user loads audio from Music through that bypass.
- `ARDOUR_ALSA_DEVICE=null` is set because `/dev/snd/*` is root-only and this user cannot open HDMI `hw:1,11`. PipeWire, `media_server`, and the app server run as root. This design does not chmod devices and does not restart those processes.
- The routing grid (port matrix) has painted as scrambled pixels through Cairo-on-GDK-pixmap-on-shim. A native `BView` grid replaces that paint path. It does not get another Cairo pass.
- A child X window does not paint on the shim as it stands. `XCreateWindow` builds a `ChromeWindow` only when the parent is the root (`parent == 0` or `parent == 1`), through `kanso_x11_create`. Any other parent is a `Slot` with `window = NULL`. `write_drawable` returns `BadDrawable` when `slot->window` is null. `kanso_x11_put_image` and `kanso_x11_fill` call `lock_window` on that null pointer and return `BadWindow`. `read_drawable` returns false on the same null. A grandchild's parent slot also has a null `window`, so a one-level parent check still fails. `XReparentWindow` updates the parent id and does not move a bitmap into a `BView`. Plugin editors parent a child to the host frame, and that child parents more windows, so this program changes the non-root `XCreateWindow` branch and those four functions. Each walks `slot->parent` until a slot whose `window` is a `ChromeWindow`, adding each visited slot's origin, and paints or reads that bitmap. It does not turn Ardour's own windows into shim clients.

### Current audio and filesystem constraints

These are constraints on the new UI, not work items to "fix" inside it:

- Audio stays ALSA `pcm.!default` through PipeWire at 48 kHz, quantum 256. A period is 5.333 ms. Do not send Ardour through the media-kit ring. Do not shrink MediaPlayer's 16-slot ring.
- `ulimit -r` is 0. The UI must not assume `SCHED_FIFO`.
- Sessions live on `/data` or `/var` until document-store write and fsync are proven. The library prefix stays `/data/sandboxes/ardour/prefix`.
- The build already used `--no-phone-home`. The native UI does not add a phone-home call.

## Goals and non-goals

### Goals

1. **All or nothing.** The native UI is not done until every item below exists and calls the engine. A pull request may land one slice. A slice is not a stopping point, not a "day-one audio subset," and not a release. Shipping, or describing as shipped, a program that can open a session, arm a track, and export a WAV, while the piano roll, automation curves, the rest of the menu, or any inventoried dialog is missing, is a failure of this program.
2. **Full menu tree.** Every item the stock Linux 9.11 GTK UI shows is a native `BMenuItem` or `BMenu`. Hundreds of items collapse onto a smaller set of engine calls. The item still exists, with the same action name the GTK UI uses, so key bindings and the checklist can name it. Mixbus-only, Apple-only, Vapor-only, and `#if 0` items are not in this binary's GTK menu. They are not added, except `speaker_dialog.cc`: the GTK menu wraps `toggle-speaker-config` in `#if 0`, and the dialog is required anyway. The native Window menu shows it.
3. **Piano roll.** MIDI region canvas, per-note editing, the detached `pianoroll_window`, the event list (`midi_list_editor`), the note / velocity / channel / quantize / transform / transpose / patch-change / chord / scale dialogs, step entry (`step_entry.cc`, `step_editor.cc`), and the virtual keyboard.
4. **Automation curves.** Editor-canvas automation (`show-touched-automation` and per-lane lanes), control points, `control_point_dialog`, gain envelopes on audio regions, and fade curves. A mouse drag commits the same engine calls the GTK editor commits.
5. **Every secondary dialog** in the inventory below, including the ones an earlier cut marked "no": color, meters, big clock, video, Lua, speaker layout, DSP load, RTA, library download, and the Windows VST embed class. Lua scripting UI is part of Ardour's UI. Video timeline and video dialogs are part of Ardour's UI.
6. **Windows the menu opens that are not in the dialog file list** are in scope for the same reason: Recorder, Trigger (cue), the cue editor, meter bridge, locations, audio and MIDI connection managers, bundle manager, plugin manager, MIDI tracer, rhythm ferret, the log window behind `toggle-log-window`, the monitor section, foldback, the VCA pane, editor lists, the summary, and group tabs. A menu item that opens nothing is not done.
7. **Engine stays, with two bounded libardour exceptions and one shim exception.** The UI is a client of libardour. It does not fork Session, the graph, or the file format, and it does not add a `BWindow` parameter. The libardour exceptions are `LV2Plugin::set_host_ui_container` (default `LV2_UI__GtkUI`; this host sets `LV2_UI__X11UI`) and dropping GTK from the surface modules. The shim exception is the plugin child blit: the non-root branch of `XCreateWindow`, plus `write_drawable`, `kanso_x11_put_image`, `kanso_x11_fill`, and `read_drawable`. Each of those four walks `slot->parent` until a `ChromeWindow`, adding origins, so a nested drawable paints into the host frame's bitmap. None of the three is a session, graph, file-format, or protocol rewrite, and none of them makes the shim the toolkit for Ardour's own windows.
8. **Toolkit leaves.** Ardour's own windows do not include a GTK, ytk, ydk, gtkmm2ext, widgets, or ArdourCanvas header, and do not link those libraries. The surface modules under `prefix/lib/ardour9/surfaces/` are rebuilt so they do not `NEEDED` those libraries either. The cutover check is `ldd` of the main executable and of every `surfaces/*.so`.
9. **Foreign plugin UIs embed in a root-parented host frame, and their child drawable paints.** The frame is its own titled `BWindow` (look 1, feel 0). LV2 via SUIL with container `LV2_UI__X11UI`, VST3 `IPlugView::attached` with `kPlatformTypeX11EmbedWindowID`, and VST2 `effEditOpen` (`Display*` is `value`, `Window` is `ptr`) all receive that frame. The editor the plugin creates is a non-root child. The shim blit paints it into the frame's bitmap. Custom editors are required. The generic parameter GUI is the fallback when open fails, not when the plugin creates a child. LADSPA has no editor. The same frame is what a later CLAP UI would be given.
10. **Native menus are real menus.** `BMenuBar` and `BPopUpMenu`. Not X override-redirect windows. Not a `BWindow` with menu feel pretending to be a GTK menu.
11. **Drawing is `BView`.** Regions, notes, automation points, waveforms, meters, and the port matrix are drawn by views. No Cairo-on-GTK scene graph.
12. **Thread split holds.** The audio callback never waits on the GUI. The GUI calls the same `request_*` APIs, and the same non-realtime edit APIs, that the GTK UI calls from its thread. The X event drain runs on the GUI looper.
13. **The GTK binary keeps running** until the native UI can construct a session, save it, roll transport, and the checklist at the end of Goals is true. Then the launcher switches. Rollback is that switch, not a session-file migration.

### Non-goals

These are the only non-goals:

- Rewriting `libardour`, `libpbd`, `libevoral`, `libtemporal`, the backends, or audiographer, beyond the two libardour exceptions in goal 7. Those exceptions do not change session XML, the graph, or a protocol's wire format.
- Replacing PipeWire or ALSA, or moving Ardour onto the media-kit ring.
- A new session file format, or a new undo model. Undo stays `PBD::HistoryOwner` on `Session`.
- Vendoring the proprietary VST2 SDK. The existing `libs/fst` host stays. The UI passes it a parent window.
- Keeping the X11 shim as the toolkit for Ardour's own windows. The one `Shim.cpp` edit in scope is the plugin child blit named in goal 7. It paints into the host frame's `ChromeWindow` bitmap. It does not become the arrange, the menus, or the dialogs.
- A document-VFS rewrite. The file panel has to reach user audio. The VFS design is not this document.
- chmod of `/dev/snd/*`, or a restart of PipeWire, `media_server`, or the app server.
- Installing into `/usr`, or modifying `src/haiku-upstream` or `src/linux-upstream`.
- Mixbus / LiveTrax product UI. This build is Ardour.
- Narrowing the cutover `ldd` check to the main executable's direct `NEEDED` list. That check hides the surface-module `dlopen`.

Control-surface protocols are in scope as protocols. They are not rewritten. Their GTK GUI objects are removed, and their preference pages are a goal.

## Feature checklist

An implementer ticks these. The program is done when every box is ticked on the native binary, `ldd` of that binary shows no `libytk`, `libydk`, `libgtkmm2ext`, `libcanvas`, or `libwidgets`, and the same is true of every `prefix/lib/ardour9/surfaces/*.so`. `libsuil` may appear on the main binary. Until then the status of the program is "not done," including after any prefix of the PR plan.

### Menus

- [ ] Session, including New, Open, Recent, Close, Save, Rename, Snapshot (stay and switch), Save As, Add Track/Bus, Add Existing Media, Open/Close Video, Export (Quick, Audio, Stem, Video), Import/Export Strips, Save Template, Session Properties, Loudness Assistant, Monitor, Metadata, Cleanup, Archive, Lock, Quit.
- [ ] Transport, including roll, the Play submenu, record, rewind/forward, varispeed transitions, loop/punch/session range from the edit range, Move Playhead, Move Active Mark, Markers, Cues, time-master, punch in/out, auto-input, follow edits, auto-play, auto-return, click, follow playhead, external sync, MIDI panic.
- [ ] Edit, including undo/redo, selection undo, cut/copy/paste, cut/copy/paste/delete section, Select, delete, crop, split, Separate, Consolidate, Align, Fade, Analyze, capture tag/remove, edit point, marker click, snap and Grid (including tuplets), Tempo, mouse mode, `show-touched-automation`, Lua scripts, Preferences.
- [ ] Region (`RegionMenu` and `PopupRegionMenu`): insert, play, tag, group, loop, rename, loudness, spectrum, Edit, Layering, MIDI, Gain, Position, Markers, Trim, Ranges, Fades, Duplicate, export, bounce, remove.
- [ ] Track: add, find strip, duplicate, rec/solo/mute, playlists, insert/remove time, remove gaps, height, active, remove.
- [ ] View: maximal editor/mixer, layer display, automation show, clocks, rulers (including the video ruler), zoom, zoom focus, scroll, video monitor, saved views 1–12, editor lists, summary (`editor_summary.cc`), group tabs (`group_tabs.cc`, editor / mixer / recorder), marker lines, trigger lists, mixer list, VCA pane (`vca_master_strip.cc`), monitor section (`monitor_section.cc`), foldback strip (`foldback_strip.cc`).
- [ ] Window: Audio/MIDI setup (`engine_dialog.cc`), attach/detach Editor, Mixer, Recorder, Trigger, Preferences, meter bridge, RTA, locations, big clock, big transport, virtual keyboard, library downloader, video monitor, audio connection manager, MIDI connection manager, inspector, bundle manager, plugin manager, I/O plugins, Lua, templates, transport masters, key bindings, plugin DSP load, DSP stats, speaker configuration, MIDI tracer, log.
- [ ] Help: about, chat, tutorial, reference, forums, how to report, tracker, website, website-dev.
- [ ] Context popups: ruler, processor (including pin management, sends, disk I/O position), shuttle units, region list, marker show, range show, tabbable show/hide/attach/detach.

### Piano roll

- [ ] Inline MIDI region notes (`midi_view.cc` behavior) and the detached roll (`pianoroll.cc`, `pianoroll_window.cc`, `pianoroll_midi_view.cc`).
- [ ] Per-note move, resize, velocity, channel, add, delete. Commits `MidiModel::NoteDiffCommand` via `apply_diff_command_as_commit` on the `Session` (`PBD::HistoryOwner`).
- [ ] Event list (`midi_list_editor.cc`).
- [ ] Dialogs: `edit_note_dialog`, `midi_velocity_dialog`, `midi_channel_dialog`, `note_select_dialog`, `quantize_dialog`, `transform_dialog`, `transpose_dialog`, `patch_change_dialog`, `chord_dialog`, `scale_dialog`.
- [ ] Step entry (`step_entry.cc`, `step_editor.cc`) and the virtual keyboard (`virtual_keyboard_window.cc`).
- [ ] Piano keyboard header (`piano_roll_header.cc` / `prh.cc` behavior) as a `BView`, not a canvas rectangle.
- [ ] Cue editor (`cue_editor.cc`, 2,126), a second editing context for the trigger page. Its own PR. It is not folded into `trigger_page.cc`, `cuebox_ui.cc`, or `slot_properties_box.cc`.

### Automation

- [ ] Per-parameter lanes (`automation_time_axis.cc` behavior) and `show-touched-automation`.
- [ ] Control points: add, move, delete. `Evoral::ControlList::editor_add`, `modify`, `erase`. Undo through `MementoCommand<AutomationList>` added with `Session::add_command`, then `Session::commit_reversible_command`.
- [ ] `control_point_dialog.cc` and the numeric text edit (`automation_text_entry.cc` behavior).
- [ ] Audio-region gain envelope (`AudioRegion::envelope`) and fade-in / fade-out curves (`fade_in`, `fade_out`), including `FadeInDrag` and `FadeOutDrag` behavior.
- [ ] Touch, latch, write, play, off via `AutomationList::set_automation_state` and `AutomationControl::start_touch` / `stop_touch`.

### Dialogs and other windows

Tick by group. Line counts are the 2026-12-19 `.cc` recount.

**Session and files** (13,408 lines): `session_dialog.cc` 1763, `engine_dialog.cc` 3370, `sfdb_ui.cc` 2284, `editor_audio_import.cc` 1181, `add_route_dialog.cc` 1176, `template_dialog.cc` 1118, `session_metadata_dialog.cc` 992, `session_option_editor.cc` 549, `session_archive_dialog.cc` 254, `missing_file_dialog.cc` 199, `save_as_dialog.cc` 176, `interthread_progress_window.cc` 118, `ambiguous_file_dialog.cc` 78, `save_template_dialog.cc` 78, `missing_filesource_dialog.cc` 72. `engine_dialog.cc` has its own PR. `sfdb_ui.cc` and `editor_audio_import.cc` have their own PR. The thin `BFilePanel` import path is an earlier PR and is not this group.

**Route and mixer** (2,597): `strip_import_dialog.cc` 799, `speaker_dialog.cc` 586, `route_group_dialog.cc` 265, `duplicate_routes_dialog.cc` 231, `route_comment_editor.cc` 146, `stereo_panner_editor.cc` 139, `strip_export_dialog.cc` 137, `trigger_jump_dialog.cc` 135, `mono_panner_editor.cc` 122, `panner_editor.cc` 37.

**Region and time** (6,718): `region_editor.cc` 1357, `loudness_dialog.cc` 894, `tempo_dialog.cc` 875, `transport_masters_dialog.cc` 803, `time_fx_dialog.cc` 420, `analysis_window.cc` 412, `audio_region_editor.cc` 378, `strip_silence_dialog.cc` 379, `region_layering_order_editor.cc` 252, `normalize_dialog.cc` 211, `insert_remove_time_dialog.cc` 197, `varispeed_dialog.cc` 176, `bbt_marker_dialog.cc` 125, `control_point_dialog.cc` 101, `ruler_dialog.cc` 79, `region_editor_window.cc` 59.

**Export** (3,260): `export_format_dialog.cc` 1356, `editor_export_audio.cc` 766, `export_dialog.cc` 659, `simple_export_dialog.cc` 405, `midi_export_dialog.cc` 74.

**MIDI dialogs** (3,340, plus the roll files above): `midi_list_editor.cc` 832, `virtual_keyboard_window.cc` 623, `patch_change_dialog.cc` 391, `transform_dialog.cc` 378, `scale_dialog.cc` 348, `edit_note_dialog.cc` 244, `quantize_dialog.cc` 199, `chord_dialog.cc` 120, `transpose_dialog.cc` 64, `midi_velocity_dialog.cc` 52, `note_select_dialog.cc` 48, `midi_channel_dialog.cc` 41. Step entry is `step_entry.cc` 1083 and `step_editor.cc` 469.

**Plugin UI:** `processor_box.cc` 5037 (the strip list, not a dialog), `plugin_selector.cc` 1283 (the chooser `mixer_ui.cc` constructs; its own PR), `plugin_pin_dialog.cc` 2254, `generic_pluginui.cc` 1435, `plugin_ui.cc` 1113, `io_plugin_window.cc` 628, `lv2_plugin_ui.cc` 647, `linux_vst_gui_support.cc` 807, `plugin_scan_dialog.cc` 325, `vst_plugin_ui.cc` 283, `plugin_dspload_window.cc` 250 plus `plugin_dspload_ui.cc` 277, `plugin_setup_dialog.cc` 243, `lxvst_plugin_ui.cc` 209, `plugin_window_proxy.cc` 187, `vst3_x11_plugin_ui.cc` 176, `vst3_plugin_ui.cc` 176, `windows_vst_plugin_ui.cc` 177, `new_plugin_preset_dialog.cc` 94, `missing_plugin_dialog.cc` 76. Mac/HWND VST files (`vst3_hwnd_plugin_ui.cc`, `mac_vst_plugin_ui.mm`, `vst3_nsview_plugin_ui.mm`) are other platforms. They are not the Kanso path. The Windows VST class is still ported; on this host its Win32 half does not run. `plugin_window_proxy.cc` becomes a `WindowRegistry` `BWindow`. The native type does not subclass `Gtkmm2ext::WindowProxy` and does not include `window_manager.h`.

**Preferences and color:** `rc_option_editor.cc` 5554, `option_editor.cc` 1244, `keyeditor.cc` 664, `ardour_color_dialog.cc` 129, and the 13 `gtk2_ardour/themes/*.colors` palettes as name-to-RGB maps, not as a GTK theme engine. Pages in `rc_option_editor.cc`: General, Appearance (and Appearance/Recorder, Editor, Waveform, Mixer, Application Bar, Size and Scale, Colors, Quirks, Translation, Regions), Editor (Snap, Modifiers), MIDI (MIDI Port Config), Transport (Chase, Generate), Plugins (GUI, VST, Audio Unit), Monitoring, Signal Flow, Metronome, Control Surfaces, Performance, Video, Triggering. The Control Surfaces page is native. It calls protocol setters and never `get_gui()`.

**Video** (5,717 lines of `.cc`): `video_timeline.cc` 947, `export_video_dialog.cc` 830, `add_video_dialog.cc` 726, `transcode_video_dialog.cc` 587, `video_monitor.cc` 585, `ardour_ui_video.cc` 419, `utils_videotl.cc` 330, `video_image_frame.cc` 297, `video_server_dialog.cc` 247, `editor_videotimeline.cc` 115, and `transcode_ffmpeg.cc` 634. The first ten sum to 5,083. With `transcode_ffmpeg.cc` the video PR is 5,717.

**Lua:** `luainstance.cc` 2471, `luadialog.cc` 941, `luawindow.cc` 736, `lua_script_manager.cc` 450. Scripts under `share/scripts/` stay where they are.

**Editor surfaces the View menu opens:** `editor_summary.cc` 1058, `group_tabs.cc` 986, `monitor_section.cc` 1372, `foldback_strip.cc` 1139, `vca_master_strip.cc` 631, plus the editor lists (region list, route list, source list). Each of those has its own PR.

**Other windows the menu opens:** `recorder_ui.cc` 1885, `location_ui.cc` 1249, `port_matrix.cc` 1273 plus `global_port_matrix.cc`, `meter_strip.cc` 1022, `trigger_page.cc` 1005, `plugin_manager_ui.cc` 933, `rta_window.cc` 874, `trigger_ui.cc` 841, `meterbridge.cc` 779, `slot_properties_box.cc` 730, `cuebox_ui.cc` 495, `cue_editor.cc` 2126, `bundle_manager.cc` 469, `rhythm_ferret.cc` 459, `midi_tracer.cc` 630, `library_download_dialog.cc` 346, `pitch_color_dialog.cc` 120, `big_clock_window.cc` 95, `dsp_stats_window.cc` 62, `big_transport_window.cc` 54. The log window behind `toggle-log-window` is included. This recount did not find a file named `log_window.cc`. The GTK action is `Gtkmm2ext::UI::toggle_errors` / `show_errors` / `display_message` in `libs/gtkmm2ext/gtk_ui.cc`. The native window is a `PBD::Receiver` (`libs/pbd/pbd/receiver.h`) whose `receive(Transmitter::Channel, const char*)` appends to a `BView` text buffer. It does not call `Gtkmm2ext::UI::instance()`.

**Bases:** `ardour_dialog.cc` 193, `ardour_window.cc` 161, `ardour_ui_dialogs.cc` 1135, `window_manager.cc` 271. Native equivalents are `BWindow` subclasses and one window registry. `PluginWindowProxy` and `ProcessorWindowProxy` inherit `WM::ProxyBase`, which is `Gtkmm2ext::WindowProxy` (`gtk2_ardour/window_manager.h`, `libs/gtkmm2ext/gtkmm2ext/window_proxy.h`). The registry does not subclass that type.

## Proposed design

### Where the code lives

New sources go in `src/kanso/apps/ardour/`, C++17. The build is CMake, the same shape as `src/kanso/apps/midiplayer/CMakeLists.txt`. `src/kanso/apps/ardour/CMakeLists.txt` calls `kanso_port_program(...)` and then `target_link_libraries`. There is no makefile step.

The link line points at the sandbox prefix `/data/sandboxes/ardour/prefix`: `libardour.so.3`, `libpbd`, `libtemporal`, `libevoral`, `libaudiographer`, prefix `libsuil`, and the ALSA backend. The directory does not copy those libraries into `src/kanso`. It does not modify `src/haiku-upstream` or `src/linux-upstream`. It does not modify libardour to mention `BWindow`. The one libardour addition is `LV2Plugin::set_host_ui_container`, a URI string. The surface-module rebuild edits `libs/surfaces/*/wscript` in the Ardour 9.11 tree the prefix is built from, then reinstalls the prefix. That edit drops the toolkit use-lines and the toolkit includes in the units that remain. It does not touch `src/haiku-upstream` or `src/linux-upstream`. The plugin child blit is the one edit in `src/kanso/libs/kanso_x11/src/Shim.cpp`: the non-root branch of `XCreateWindow`, `write_drawable`, `kanso_x11_put_image`, `kanso_x11_fill`, and `read_drawable`. That file is in the Kanso tree and is not one of those upstream trees.

An `.rdef` next to the sources sets `resource app_signature "application/x-vnd.kanso-ardour"`. That is the signature `Shim.cpp` uses when `XOpenDisplay` constructs a `BApplication`. `MidiPlayer.rdef` uses `application/x-vnd.Kanso-MidiPlayer`; the Ardour rdef does not copy that string. `/tmp/run-ardour.sh` does not set the signature. `ArdourApp` constructs `BApplication("application/x-vnd.kanso-ardour")` itself, so the signature sticks after the shim stops owning the process.

The UI is GPL-2.0-or-later, matching the headers in `gtk2_ardour` and `libs/ardour`. It is a derived work of Ardour's UI behavior. It is not relicensed and not absorbed into a non-GPL app.

The GTK editor in the Ardour tree keeps building until the cutover PR. Native code is not a patch series against `gtk2_ardour/*.cc`. Reimplementing a behavior means a new file that calls the same engine method. Where a GTK file is mostly engine calls (much of `editor_ops.cc`, 9,699 lines), the native files are command groups, not a transcription of Gtk:: signals. Those groups land as their own PRs before the menu-completion check.

### Process startup

`gtk2_ardour/main.cc` calls `ARDOUR::init(try_optimization, localedir, true)` (`libs/ardour/ardour/ardour.h`: `bool init(bool try_optimization, const char* localedir, bool with_gui = false)`). The native process uses the same entry. `ArdourApp` exists before any of it, and before `XOpenDisplay`.

1. `ArdourApp` constructs `BApplication("application/x-vnd.kanso-ardour")`. `XOpenDisplay` runs only after that object exists. If `be_app` is still null, `XOpenDisplay` (`Shim.cpp`) constructs a second `BApplication` with that signature and spawns `kanso_x11_pump_app`. With `be_app` already set, it reuses the application and starts no pump thread. PR 1 does not call `XOpenDisplay`. The plugin PR does, after the app exists, and the GUI thread drains the X queue itself.
2. `ARDOUR::init(..., true)`. `with_gui == true` sets `running_from_gui` (`globals.cc`). Init then runs `PBD::init`, `Temporal::init`, `SessionEvent::init_event_pool`, property quarks, and the `RCConfiguration` load. It calls `ControlProtocolManager::discover_control_protocols()` and `AudioEngine::create()`. The UI does not call `AudioEngine::create` itself. Passing `true` is the GUI path: `init_post_engine` skips `PluginManager::refresh` when `running_from_gui` is set, and the comment there says GUIs invoke refresh themselves.
3. `ARDOUR::init` calls `ControlProtocolManager::discover_control_protocols()` before `AudioEngine::start` and before `init_post_engine`. Discover scans `surfaces/*.so` and `dlopen`s every module on the protocol search path (`Glib::Module` in `control_protocol_manager.cc`). An empty `Config->control_protocol_state()` skips only the later `set_state`. It does not skip discover. The dev process stays free of ytk only when that search path already holds the rebuilt modules, or the GTK-linked `.so` files are absent from the path, before `init` runs. The UI then sets the backend with `AudioEngine::set_backend` and calls `AudioEngine::start`. `start` calls `ARDOUR::init_post_engine(start_cnt)` before the Running signal, then increments the start count. A latency cycle does not count as that first start. On the first start (`start_cnt == 0`), `init_post_engine` reads `control_protocol_state()` and, when that node is non-null, calls `ControlProtocolManager::instance().set_state(*node, 0)`. By cutover the modules discover already mapped do not pull ytk, ydk, gtkmm2ext, canvas, or widgets.
4. The UI calls `LV2Plugin::set_host_ui_container(LV2_UI__X11UI)` and then `PluginManager::instance().refresh(true)` for the cache. The scan dialog calls `refresh(false)` when the user asks to discover, which is what `plugin_scan_dialog.cc` does. The container is set before either refresh.
5. The session dialog constructs `Session` only after steps 2 and 3. PR 4 is that sequence plus new, open, and save.
6. Quit calls `ARDOUR::cleanup()` (`globals.cc`): protocols come down, then `AudioEngine::destroy`, PluginManager, Config, and `PBD::cleanup`.

The native app does not call `UIConfiguration::instance().pre_gui_init()`. That object is gtkmm2ext. The reimplemented UI config loads its own files after init, on the GUI thread.

### Window and view architecture

```mermaid
flowchart TB
  subgraph gui [BApplication thread]
    App[ArdourApp]
    Drain[XNextEvent then dispatch]
    Reg[WindowRegistry]
    Menu[BMenuBar and BPopUpMenu]
    Editor[EditorWindow]
    Arrange[ArrangeView]
    Mixer[MixerWindow]
    Roll[PianoRollWindow]
    Dlg[Dialog windows]
    Host[PluginHostView]
    Plug[Root parented X window]
    App --> Drain
    App --> Reg
    App --> Menu
    Reg --> Editor
    Reg --> Mixer
    Reg --> Roll
    Reg --> Dlg
    Editor --> Arrange
    Editor --> Host
    Host -->|screen rect via XMoveResizeWindow| Plug
  end

  subgraph engine [unchanged libraries]
    Session[ARDOUR::Session]
    Routes[Route and Track]
    PL[Playlist and Region]
    Auto[AutomationList]
    Midi[MidiModel]
    Eng[AudioEngine and ALSA backend]
    Session --> Routes
    Session --> Eng
    Routes --> PL
    Routes --> Auto
    PL --> Midi
  end

  Menu -->|command table| Session
  Arrange -->|edits on GUI thread| PL
  Arrange -->|curve edits| Auto
  Roll -->|NoteDiffCommand| Midi
  Mixer -->|gain mute solo processors| Routes
  Plug -->|SUIL X11UI, IPlugView, effEditOpen| Eng
```

`ArdourApp` is a `BApplication`. `BApplication::Run` is the GUI thread. There is no GTK main loop in this process. The X drain in the diagram is the `BMessageRunner` described under plugin embed. While the host holds the queue it is the `XNextEvent` caller, and it runs `dispatch_x_events` on this looper. A plugin thread that has taken the same `Display` is the caller instead, and the runner stops. The audio callback never reads the queue.

`WindowRegistry` replaces `window_manager.cc` and the attach/detach actions in the Window menu. It does not subclass `Gtkmm2ext::WindowProxy` and it does not include `window_manager.h` or `window_proxy.h` (those headers include `ydkmm` and `ytkmm`). Each top-level surface is a `BWindow`:

| Window | Look | Feel | Notes |
|---|---|---|---|
| Editor, Mixer, Recorder, Trigger, Preferences, dialogs, plugin editors that are our windows, the root-parented plugin `ChromeWindow`, big clock, big transport | `B_TITLED_WINDOW_LOOK` (1) | `B_NORMAL_WINDOW_FEEL` (0) | `B_TITLED_WINDOW` is the same pair. Tab and 5 px border are drawn by the decorator outside the client frame. The plugin `ChromeWindow` is born with this pair because `kanso_x11_create` uses it for a non-menu root window. The host does not call `SetLook` on it. |
| Modal questions (missing file, destructive cleanup) | `B_MODAL_WINDOW_LOOK` (3) | `B_MODAL_APP_WINDOW_FEEL` (1) | App-modal to this team, not floating-all. |
| Menus | not a hand-built window | not `kMenuWindowFeel` by hand | `BMenuBar` / `BPopUpMenu` only. The kit creates the menu window with `B_BORDERED_WINDOW_LOOK` (20) and `kMenuWindowFeel` (1025) from `src/kanso/libs/include/kanso/interface/WindowPrivate.h`. |

Do not construct a menu as a `BWindow` with `B_NO_BORDER_WINDOW_LOOK` or `B_FLOATING_APP_WINDOW_FEEL`. Those are the looks that went black under the shim.

`Show` is called once when the window should appear. `Hide` is called once to dismiss it. Code that maps "visible" onto a boolean and calls `Show` on every expose will desynchronize `fShowLevel`. The plugin `ChromeWindow` is shown by one `XMapWindow`. The host does not also call `BWindow::Show` on it, because the host does not hold that pointer. `kanso_x11_map` calls `Show` only while `IsHidden()` is true.

Placement: after construction, inset the frame so the decorator tab is below the top of the screen and above `get_deskbar_frame`. Do not rely on `MoveOnScreen` alone. The same rule applies to every titled window the registry owns, including dialogs. Menu windows are left to the kit. The plugin `ChromeWindow` is placed by `XMoveResizeWindow` to the host view's screen rectangle. `fit_on_screen`, already called from `kanso_x11_map` and from `XMoveResizeWindow` for non-menu windows, may inset that rectangle so the tab stays on screen. The host leaves the inset. It does not patch `fit_on_screen`.

`ArdourDialog` today is a `Gtk::Dialog` subclass (`ardour_dialog.cc`). The native base is a `BWindow` with a button row (`BButton` OK / Cancel) and a `B_QUIT_ON_WINDOW_CLOSE` or an explicit `QuitRequested` that matches the GTK dialog's close behavior. Progress dialogs (`interthread_progress_window.cc`) are the same base, updated by `BMessage` from the butler thread, never by drawing from that thread. That message uses the event loop from PR 2, which is why the registry PR depends on it.

Editor layout, top to bottom, inside one titled window until the user detaches a page:

1. `BMenuBar` built from the menu table.
2. Transport bar: clocks, roll, stop, record, loop, punch, position. Clocks are `BView`s that format `timepos_t` the way `audio_clock.cc` does (timecode, BBT, min:sec, samples). They are not GTK labels.
3. Rulers: min:sec, timecode, samples, BBT, meter, tempo, range, arrangement, marker, video. Each ruler is a `BView` strip. Tempo and meter markers edit a writable `TempoMap` copy. See the arrange section.
4. `ArrangeView`, the scrollable lane stack.
5. Optional bottom lists (region list, properties) that the View menu toggles. Those lists, the summary, and the group tabs are their own PRs.

Mixer, Recorder, Trigger, the cue editor, and Preferences are separate registry entries. Window-menu attach puts the view back inside the editor window. Detach gives it its own titled window. That is the behavior of `editorTabbableButtonMenu` and the matching mixer, recorder, preferences, and trigger popups.

### Arrange canvas

`libs/canvas` is not linked. `ArrangeView` is a `BView` that owns lane views. A lane is a track header plus a timeline body. The header is the editor-side face of a `Route`: name, mute, solo, record (`Track::rec_enable_control`), height. The body draws regions.

There is no canvas item tree. Hit testing is a walk of the visible lanes and the regions in those lanes, in the same z-order the GTK editor uses (`layer-display-stacked` / `layer-display-overlaid` from the View menu). A drag is a state object, the same set `editor_drag.h` already names, implemented against view coordinates instead of `ArdourCanvas::Item`:

- `RegionMoveDrag` ends in `Region::set_position`.
- `TrimDrag` ends in `Region::trim_front` or `Region::set_length`.
- `FadeInDrag` / `FadeOutDrag` end in the `AudioRegion` fade `AutomationList` (`set_fade_in_length`, `set_fade_in_shape`, and point edits on `fade_in()` / `fade_out()`).
- `TempoMarkerDrag` / `MeterMarkerDrag` edit a writable copy, then publish it. The header on `Temporal::TempoMap` says modifying methods must be called with RCU semantics: `write_copy()`, modify, then `update`. The GTK editor does this in `editor_tempodisplay.cc` (`begin_tempo_map_edit` / `commit_tempo_mapping` / `abort`). Native code does the same:

```cpp
Temporal::TempoMap::WritableSharedPtr wmap = Temporal::TempoMap::write_copy();
Temporal::TempoMap::set(wmap);
// public mutators on wmap: set_tempo, set_meter, remove_tempo, remove_meter,
// move_tempo, move_meter, replace_tempo, change_tempo
Temporal::TempoMap::update(wmap);   // commit
// Temporal::TempoMap::abort_update() on cancel
```

  `add_tempo`, `add_meter`, and `remove_point` are private (`tempo.h`, the `private:` block after `set_scope_owner`). Native code does not call them. Adding a tempo or a meter at a position uses the public `set_tempo` / `set_meter` overloads, which return the new point. Moving uses `move_tempo` / `move_meter`. Removing uses `remove_tempo` / `remove_meter`.
- `ControlPointDrag` ends in `AutomationLine::end_drag` semantics: `Evoral::ControlList::modify`, then `Session::add_command(new MementoCommand<AutomationList>...)` and `Session::commit_reversible_command()`. The GTK `ControlPointDrag::finished` in `editor_drag.cc` calls `end_drag` and then `editing_context.commit_reversible_command()`. `EditingContext` is a `gtk2_ardour` class. `editing_context.h` includes `canvas/ruler.h` and `widgets/ardour_button.h`. Native code does not include it. `Session` is the `PBD::HistoryOwner` (`libs/ardour/ardour/session.h`, `libs/pbd/pbd/history_owner.h`).

Every drag that changes session state brackets the engine call:

```cpp
session.begin_reversible_command(name);
session.add_command(cmd);
session.commit_reversible_command();
// session.abort_reversible_command() on cancel
```

`Editor::commit_reversible_command` in `editor_ops.cc` adds a `MementoCommand<SelectionMemento>` and then calls `_session->commit_reversible_command()`. `SelectionMemento` (`gtk2_ardour/selection_memento.h`) extends `PBD::StatefulDestructible`. It is UI state. It is not in the session file. The native UI keeps its own selection memento with that role and adds it through `Session::add_command` before the commit. It does not include the GTK header.

Playhead, edit point, loop range, and punch range are drawn in the arrange view from `Session` transport position and `Locations`. The playhead is invalidated on a coalesced GUI timer (target 30 Hz, never from the audio callback). One `BMessage` is enough if a previous invalidate is still pending.

Waveforms: `AudioSource::read_peaks` (`libs/ardour/ardour/audiosource.h`) fills a `PeakData` buffer. A tile cache in the GUI process turns that into a bitmap the lane blits. `ArdourWaveView::WaveView` is not used; it is an `ArdourCanvas::Item` that draws through a `Gdk::Pixbuf`. Cache budget is 64 MB of tiles for the process. That number is a cap, not a measurement. Tiles drop in least-recently-used order when the cap is hit. Peak reads run on the GUI thread or a GUI-owned worker, never on the audio callback and never while holding the window lock across a disk read of an unbounded file. A worker posts a `BMessage` when a tile is ready.

Zoom and scroll are view state. They call no engine method except when a command says "zoom to session," which reads the session extent.

### Automation

The engine objects, confirmed in this tree:

- `ARDOUR::AutomationList` (`libs/ardour/ardour/automation_list.h`) is a stateful `Evoral::ControlList` plus `AutoState` (off, play, write, touch, latch). `automation_playback()` and `automation_write()` are what the process callback already consults. The UI does not reimplement playback.
- `ARDOUR::AutomationControl` (`automation_control.h`) is the `PBD::Controllable` a fader, a plugin parameter, or a lane edits. `alist()` returns the list. `set_value` goes through the controllable write path. `start_touch` / `stop_touch` bracket a touch pass. `set_automation_state` changes the mode the lane header shows.
- Point data lives on `Evoral::ControlList`: `editor_add`, `editor_add_ordered`, `modify`, `erase`, `move_ranges` (`libs/evoral/evoral/ControlList.h`).
- An audio region's gain envelope is `AudioRegion::envelope()`, an `AutomationList`. Fades are `fade_in()`, `fade_out()`, and the inverse lists. `envelope_active`, `fade_in_active`, and `fade_out_active` are the toggles behind Region > Gain and Region > Fades. `AudioRegion::set_scale_amplitude` is the constant region gain, separate from the envelope.

Draw: a lane or a region gain line is a polyline through the visible points, plus hit targets of a few pixels (the GTK control-point box). Drag calls `modify` on the GUI thread inside `Session::begin_reversible_command`, the way `AutomationLine` does today (`alist->modify` in `automation_line.cc`, then `MementoCommand<AutomationList>` and `session()->set_dirty()`). Delete calls `erase`. A click on empty lane space calls `editor_add`. Double-click or the numeric entry opens the native `control_point_dialog` and commits with `modify` at the same time and a new value (`AutomationLine::value_edited`). The memento is `Session::add_command`, then `Session::commit_reversible_command`. `list_changed` in the GTK file posts through `Gtkmm2ext::UI::instance()->call_slot`. The native lane posts through the `PBD::EventLoop` subclass. It does not call that singleton.

`show-touched-automation` (Edit menu) reveals the lane for the parameter that was just touched, including a plugin parameter. That action is not optional and not "later."

Automation state changes from the lane header call `AutomationList::set_automation_state`. They do not write points by hand to imitate touch. The engine already records touch.

### Piano roll

`MidiModel` (`libs/ardour/ardour/midi_model.h`) is the document. A note edit builds a `NoteDiffCommand` (`new_note_diff_command`), then `add`, `remove`, or `change` (time, length, note number, velocity, channel), then `apply_diff_command_as_commit` on the `Session`, which is the `PBD::HistoryOwner` that overload takes. Patch changes use `PatchChangeDiffCommand`. SysEx uses `SysExDiffCommand`. The roll does not write MIDI bytes into the source on its own. `sync_to_source` stays inside the model.

Two views share one edit core:

- The inline region on the arrange, which is what `midi_region_view.cc` (684) plus `midi_view.cc` (6,024) do today.
- The detached window: `pianoroll.cc` (3,382) hosts `pianoroll_midi_view.cc` (927) and `pianoroll_window.cc` (101).

The native split is `NoteCanvas` (draw and hit test) used by both the inline lane and `PianoRollWindow`. The keyboard header is a `BView` of 128 keys (or the visible pitch range), fed by the same vertical zoom. Velocity is a lane under the notes, the role of `velocity_display.cc` and `pianoroll_velocity.cc`. Per-note automation (controller lanes under a MIDI region) uses the same point editor as track automation, fed by the MIDI automation list (`midi_automation_line.cc`).

The event list is a `BColumnListView` over the same model, not a second model. Edits in the list and edits on the canvas produce the same diff commands.

Step entry and the virtual keyboard insert notes through that diff path at the playhead or the insert point. They are windows in the registry, toggled from the Window menu (`toggle-virtual-keyboard`) and from the MIDI track.

`cue_editor.cc` (2,126) is a second editing context for cue slots. It gets its own window and its own PR. It calls the same note and automation commands. It is not a few extra widgets on `trigger_page.cc`.

Dialogs listed in the MIDI checklist are `BWindow`s. They do not invent a second note model. Quantize, transform, transpose, and legatize call the same operators the GTK dialogs call on the model (`midi_operator.h` and the dialog `.cc` files). The native dialog is a form. The operator stays in libardour.

Fidelity bar: a note that the GTK editor can select, move by one pixel at the current zoom, resize, change velocity, and undo, the native roll can do. A simpler "block piano" that cannot is not this roll. `midi_view.cc` is 6,024 lines because the hit testing, the overlapping-note rules, and the drag modes are the product. Budget 14–22k lines for the native roll and its windows, not a few hundred.

### Mixer and processor list

A mixer strip is a `BView` column. It is the same `Route` the arrange header shows.

- Mute, solo, gain: `Stripable::mute_control`, `solo_control`, `gain_control` (`stripable.h`, implemented on `Route`). `set_value` on the controllable. Grouped writes pass the group disposition the GTK strip passes.
- Record: `Track::rec_enable_control`.
- Meter: read the peak the route already publishes. Draw a `BView` bar. Do not run a second analysis tap for the ordinary strip meter. The RTA and the loudness dialog are separate windows and do their own analysis, as they do now (`rta_window.cc`, `loudness_dialog.cc`).
- Processor list: `Route::foreach_processor`. Reorder calls `Route::reorder_processors`. Insert calls `Route::add_processor` (by placement or by index). Remove calls `Route::remove_processor`. The context menu is `ProcessorMenu` in `ardour.menus.in`: presets, edit, edit generic, controls, rename, manage pins, send options, new plugin, new insert, new send, new aux, new listen, clear, cut/copy/paste, activate, disk I/O position (`disk-io-prefader`, `disk-io-postfader`, `disk-io-custom`).

`processor_box.cc` is 5,037 lines. A large part of that is drag-and-drop, the plugin chooser, and the menu. The native list is a `BListView` plus explicit drop handling. The engine calls stay one line each. The chooser is `plugin_selector.cc` (1,283), the object `mixer_ui.cc` constructs. It has its own PR. It is not a sentence inside the mixer PR. Budget the list and the chooser together with the mixer at 14–22k, not as a thin wrapper around 5,037 lines of GTK.

Plugin select, pin dialog (`plugin_pin_dialog.cc`, 2,254), scan dialog, setup dialog, missing-plugin dialog, preset dialog, DSP-load window, and I/O plugins are in the plugin checklist. They are not dropped to make the mixer PR look finished. Monitor section, foldback, and VCA strips are their own PRs. They are not implied by the mixer strip.

### Transport

Transport controls call `Session` on the GUI thread:

```cpp
// libs/ardour/ardour/session.h
void request_roll (TransportRequestSource origin = TRS_UI);
void request_stop (bool abort = false, bool clear_state = false,
                   TransportRequestSource origin = TRS_UI);
void request_locate (samplepos_t sample, bool force = false,
                     LocateTransportDisposition ltd = RollIfAppropriate,
                     TransportRequestSource origin = TRS_UI);
void request_play_loop (bool yn, bool leave_rolling = false);
void request_play_range (std::list<TimelineRange>*, bool leave_rolling = false);
void request_transport_speed (double speed, TransportRequestSource origin = TRS_UI);
void maybe_enable_record (bool rt_context = false);
void goto_start (bool and_roll = false);
void goto_end ();
void midi_panic ();
```

`request_*` queues a session event. The GUI does not call the realtime process function and does not wait for the next period.

Punch, auto-input, auto-return, auto-play, and external sync are `SessionConfiguration` variables in `libs/ardour/ardour/session_configuration_vars.inc.h`: `punch_in`, `punch_out`, `auto_input`, `auto_return`, `auto_play`, `external_sync`. The Transport menu toggles the accessors the config generator emits. Follow-playhead and stationary playhead are editor view state, not the audio callback.

Marks are `Locations` (`libs/ardour/ardour/location.h`): `add_range`, the location list, and the marker actions in `MarkerMenu`. Loop and punch ranges are locations. The ruler and the transport use the same list.

Clocks read the transport sample on the GUI timer. They do not register a callback inside the process graph.

### Session lifecycle

Startup is the subsection above. Constructing and opening a session, after `ARDOUR::init` and `AudioEngine::start`, is the `Session` constructor, which is what the brief calls `new Session`:

```cpp
Session (AudioEngine&,
         const std::string& fullpath,
         const std::string& snapshot_name,
         BusProfile const * bus_profile = 0,
         std::string mix_template = "",
         bool unnamed = false,
         samplecnt_t samplerate = 0);
```

Save and file operations, all on the GUI thread, all existing:

| Menu item | Call |
|---|---|
| Save | `Session::save_state` |
| Save As | `Session::save_as` |
| Rename | `Session::rename` |
| Snapshot | `Session::save_state` with a snapshot name, stay or switch as the GTK actions do |
| Archive | `Session::archive_session` |
| Save Template | `Session::save_template` |
| Cleanup unused | `Session::cleanup_sources` |
| Flush wastebasket | `Session::cleanup_trash_sources` |
| Cleanup peaks | `Session::cleanup_peakfiles` |
| Metadata | `SessionMetadata` through `session_metadata_dialog` |
| Session properties | `SessionConfiguration` through `session_option_editor` |

New-session and open-session dialogs collect the path, the template, and the bus profile, then construct `Session`. They write under `/data` or `/var`, not under the document store. Recent sessions are the existing recent-session list in the user config under the sandbox `HOME` (`/data/sandboxes/ardour/home`), not a new database. Quit calls `ARDOUR::cleanup()`.

`engine_dialog.cc` (3,370 lines) is the Audio/MIDI setup window, and it has its own PR. It lists `AudioEngine::available_backends`, calls `set_backend`, `start`, `stop`, and reads `running()` and `setup_required()` (`libs/ardour/ardour/audioengine.h`). Device, sample rate, buffer size, periods, MIDI option, systemic latency, and latency measurement are `AudioBackend` methods (`audio_backend.h`: `set_device_name`, `available_buffer_sizes`, `set_buffer_size`, `enumerate_midi_options`, `set_midi_option`, `set_systemic_input_latency`, `set_systemic_output_latency`, `can_measure_systemic_latency`). The native dialog is that form. It records, in the dialog itself, that the current sandbox launch sets `ARDOUR_ALSA_DEVICE=null` because `/dev/snd/*` is root-only. The dialog does not chmod the device node and does not restart PipeWire. When a device node is opened, it is the ALSA backend that opens it, as it does today. `AudioEngine::start` from this dialog is the same call that runs `init_post_engine`.

### Import, export, and the file panel

The early import PR calls `Session::import_files(ImportStatus&)` for a copy and `SourceFactory::createExternal` (`libs/ardour/ardour/source_factory.h`) for an embed. The native chooser is `BFilePanel` (`src/kanso/libs/include/kanso/storage/FilePanel.h`). That PR is the thin path. It is not `sfdb_ui.cc`.

`sfdb_ui.cc` (2,284, `SoundFileOmega`: audition, import options, the browser the GTK chooser is) and `editor_audio_import.cc` (1,181) are a later PR. That PR is the rest of the import dialog: audition, file-type options, and the import-status form. It still ends in `import_files` and `createExternal`. It still uses `BFilePanel` for the directory the user picks.

The VFS fact, and the limit of this document: the GTK chooser shows the raw POSIX tree (it bypasses the document VFS) and the user already loads audio from Music that way. The native panel must open the user's Music directory. Set the panel directory to that path. Session save panels start in `/data` or `/var`. This document does not redesign the document VFS, does not move session files into the document store, and does not change how `BFilePanel` is implemented inside the kit. If Music is not visible to `BFilePanel` without a VFS change, that is a blocker to report, not a silent POSIX `opendir` of `/users/admin/Music` added beside the panel, and not a VFS project hidden in this UI.

Export uses `ExportHandler::do_export` and the existing format and preset files under `share/export/`. The dialogs are `export_dialog.cc`, `export_format_dialog.cc`, `simple_export_dialog.cc`, `midi_export_dialog.cc`, and `editor_export_audio.cc`. Stem export, quick export, and region export are menu items on top of the same handler. The early export PR binds a WAV through `do_export`. The export-dialog PR owns the format dialog and the rest of `editor_export_audio.cc`. Export writes next to the session on `/data` or `/var`, or to a path the user picks with `BFilePanel` in save mode. It does not invent a container format.

### Plugin embed

Plugins stay in the session. Dropping a plugin format, or dropping custom editors, to shrink the UI is out of scope. LADSPA has no custom editor. The generic GUI is a `BView` column built from the plugin's parameter descriptors: the role of `generic_pluginui.cc` (1,435). That GUI is the fallback when open fails. It is not the stand-in for an editor that opened and then created a child.

`PluginHostView` is a `BView` inside a titled editor window the registry owns (look 1, feel 0). The host frame is a separate X window. The host creates it with `XCreateWindow` and a root parent (`0` or `1`). That call reaches `kanso_x11_create` with `editor=0`. The host does not set `CWOverrideRedirect`, so the slot kind is `kSession`, birth look is `B_TITLED_WINDOW_LOOK` (1), and birth feel is `B_NORMAL_WINDOW_FEEL` (0). The host calls `XMapWindow` once. `kanso_x11_map` calls `Show` only while `IsHidden()` is true, and for a non-menu window it also calls `fit_on_screen`.

The host keeps that frame equal to the host view's screen rectangle. On the view's `FrameMoved` and `FrameResized`, and on the parent window's `FrameMoved`, it converts the view rectangle with `ConvertToScreen` and calls `XMoveResizeWindow`. `XMoveResizeWindow` also calls `fit_on_screen` for a non-menu window, which may inset the frame so the decorator tab stays on the screen and clear of the deskbar. The host requests the view's rectangle and accepts that inset. The frame paints because `slot->window` is a `ChromeWindow`. The host does not hold that pointer, so it does not call `BWindow::Show` or `SetLook` on it.

The frame is the parent passed to SUIL, to `IPlugView::attached`, and to `effEditOpen`. Stock editors then call `XCreateWindow` with that parent. The parent id is neither 0 nor 1, so today's non-root branch stores a `Slot` with `window = NULL` and `parent` set (`Shim.cpp` around 2041). `write_drawable` (around 2773) returns `BadDrawable` when `slot->window` is null. `kanso_x11_put_image` (around 2989) calls `lock_window` (around 1236), which returns false for null, and then returns `BadWindow`. `kanso_x11_fill` (around 2498) does the same and returns `BadWindow`. `read_drawable` (around 2734) returns false. A child of that child has a parent slot whose `window` is also null, so a check that stops at the immediate parent still fails both the grandchild and a nested fill. The unchanged shim paints the empty frame. It does not paint the editor. A successful `suil_instance_new`, `attached` of `kResultOk`, or `effEditOpen` that then creates this tree is the custom editor, and the nested windows have to appear.

The shim change is in scope. It sits next to the two libardour exceptions and it is the only edit to `src/kanso/libs/kanso_x11/src/Shim.cpp`:

- The non-root branch of `XCreateWindow` still does not build a second `BWindow`. It keeps the child `Slot`, with `window` null, `parent` set, and `x` and `y` set to the position passed in, so a walk can find the host frame.
- `write_drawable`, `kanso_x11_put_image`, `kanso_x11_fill`, and `read_drawable` share one walk. A pixmap still uses the pixmap bits and does not walk. A slot whose own `window` is a `ChromeWindow` uses that window and adds nothing. Otherwise the function starts at the drawable's slot and, while `window` is null, adds that slot's `x` and `y` and steps to `slot->parent`. It stops at the first slot whose `window` is a `ChromeWindow` and blits or reads that bitmap at the summed point. A grandchild therefore adds its own origin and its parent's origin. A chain that never reaches a `ChromeWindow` still fails (`BadDrawable` from `write_drawable`, `BadWindow` from `kanso_x11_put_image` and `kanso_x11_fill`, false from `read_drawable`). `ChromeView::Blit` and `ChromeView::Fill` both `Invalidate`, so a paint that reaches the host view shows.

`XFillRectangle` (around 2542) calls `kanso_x11_fill`, and `XCreateSimpleWindow` calls `kanso_x11_fill` when `background != 0` (around 2097). Both use the walk, so a nested rectangle and a nested window's background fill land in the host bitmap. `XCopyArea` reads with `read_drawable` and writes with `write_drawable` (around 2814 and 2837). A child source and a child destination use the same walk. The existing skip of a full black fill at (0, 0) stays on a slot whose own `window` is the `ChromeWindow`. A null-window slot does not take that skip. Its fill is painted at the walked origin.

`XReparentWindow` and `fit_on_screen` are not part of the change. Ardour's menus, arrange, mixer, piano roll, and dialogs stay `BView`s. This blit is how a plugin child, and that child's children, become visible. It is not a second UI toolkit.

There is one `Display` and one queue. `XOpenDisplay` runs only after `ArdourApp` exists. A second call returns `as_display(gDisplay)` (`Shim.cpp` around 1292), so a plugin that opens "its own" display receives this same queue. `BApplication::Run` does not read the queue. The shim's pump thread starts only when `XOpenDisplay` itself creates the `BApplication`, which this order does not do. `XPending` returns `impl->queue.size()`. `XNextEvent` waits on `impl->cv` while the queue is empty and then pops one event.

`linux_vst_gui_support.cc` mixes editor creation and queue reads in `gui_event_loop` (around 318). This host does not start that function's `XNextEvent`. `vstfx_init` (around 513) still calls `XOpenDisplay(NULL)`, which returns the display the host already opened, and it does not `pthread_create` the `LXVSTEventLoop` thread (around 530). That thread is what calls `XPending` and `XNextEvent` (around 341–351) and then `dispatch_x_events` for every `VSTState` in the list. Starting it beside the runner is two readers of one queue. `vstfx_init`'s own comment says X cannot handle multi-threaded access through the same `Display*`.

Exactly one caller of `XNextEvent` exists at a time. While the host holds the queue, the sequence is:

1. The GUI thread calls `vstfx_create_editor` (around 610). That call does not use `XNextEvent`. It creates the host frame with `XCreateSimpleWindow` on `DefaultRootWindow`, size 1×1, border 0, and background 0. It selects `SubstructureNotifyMask | ButtonPressMask | ButtonReleaseMask | ButtonMotionMask | ExposureMask` and stores the window as `vstfx->linux_window` and `vstfx->xid`. The comment above the client message says the plugin may be on another display, so the create is followed by a message the host reads back: when that message pops, the window is safe to pass to `effEditOpen`. The message is a `ClientMessage`, atom `XInternAtom(LXVST_XDisplay, "LaunchEditor", false)`, `format` 32, `window` the host frame, `data.l[0] == 0x0FEEDBAC`, sent with `XSendEvent` and `NoEventMask`.

2. The GUI-thread `BMessageRunner` is the caller. About every 10 ms it calls `XPending`. When the count is greater than zero it calls `XNextEvent` in a loop bounded by that count, and it does not call `XNextEvent` at count zero. For each event it does what `gui_event_loop` does at around 355–360: walk `vstfx_first`, lock `vstfx->lock`, and call `dispatch_x_events` (around 178). It also delivers the event to `event.xany.window`:
   - `ConfigureNotify` whose `xconfigure.event` equals `vstfx->linux_window` compares `xconfigure.width` and `height` with `vstfx->width` and `vstfx->height`. On a change it stores the new size and calls `VSTPlugin::VSTSizeWindow`. If `linux_plugin_ui_window` is set, it `XMoveWindow`s that child to (0, 0). That is the Loomer case written in the same branch.
   - `ReparentNotify` whose `xreparent.parent` equals `vstfx->linux_window` stores `xreparent.window` as `linux_plugin_ui_window`. It then calls `getXWindowProperty` on that child for the atom `_XEventProc`. A result of 0 sets `eventProc` to null. Any other result is stored as `eventProc`. The 32-bit and 64-bit branches in the file differ only in the property width (`int` versus `long`).
   - `ClientMessage` whose window is `linux_window`, whose `XGetAtomName` is `"LaunchEditor"`, and whose `data.l[0] == 0x0FEEDBAC`, calls `vstfx_launch_editor`. The runner consumes this message. `gui_event_loop` is not waiting on it.
   - `ButtonPress`, `ButtonRelease`, `MotionNotify`, `KeyPress`, `KeyRelease`, and `Expose` go to the window the event names. `Expose` is what asks the child to repaint through the walk above.
   - After the switch, a non-null `eventProc` receives the event: `vstfx->eventProc((void*)event)`, which is the call at the bottom of `dispatch_x_events` (around 306–310). A null `eventProc` returns there. The comment immediately above that call names the other case: some VSTs built with toolkits, JUCE among them, manage their own UI in the plugin, on their own thread, once the parent window exists.

3. `vstfx_launch_editor` (around 689) runs from that `LaunchEditor` message, before `effEditOpen`. If `been_activated` is already set it returns. Otherwise it takes `vstfx->linux_window` and calls `dispatcher(effect, effEditOpen, 0, (long)LXVST_XDisplay, (void*)parent_window, 0)`, sleeps 100 ms (`Glib::usleep(100000)`), calls `effEditGetRect`, and `XResizeWindow`s the host frame. `Display*` is `value`. `Window` is `ptr`. The helper posts `LaunchEditor` for the host to read. The plugin thread is not the reader of that message.

4. The scheduled half of `gui_event_loop` stays, and it does not read the queue. On the GUI thread, about every 40 ms (`LXVST_sched_timer_interval`), the host does what that loop does after the `XNextEvent` loop: create the editor when `linux_window == 0` by calling `vstfx_create_editor`, `effEditClose` and `XDestroyWindow` when `destroy` is set, the queued `dispatcher_wantcall`, `effEditIdle` once `been_activated` is set, and opcode 53 when `wantIdle` is set. VST3 idle and SUIL idle run on that same GUI thread and do not call `XPending` or `XNextEvent`.

A plugin thread that calls `XNextEvent` after its own `XOpenDisplay` is a reader of this queue, because the shim returns the existing `Display`. While that thread is the caller, the case the helper comment names for JUCE, the runner does not call `XNextEvent` for that editor. The queue is one, so the runner stops calling `XNextEvent` entirely for as long as that thread is the caller. Another open editor is not given a second `XNextEvent`. It uses the generic GUI until the plugin thread is no longer the reader. The handoff is after step 3, so `LaunchEditor` has already been consumed and `effEditOpen` has already run. If the host cannot tell that a plugin took the queue, that editor uses the generic GUI. The runner and the plugin thread are not left both popping. LV2 and VST3 use this same rule on the same `Display`: the runner is the caller and delivers the event to `event.xany.window`, unless that UI's thread has taken the queue, in which case the runner stops or the editor is the generic GUI. The audio callback and the process thread never touch the queue.

When the VST2 helper is reused, the window `vstfx_create_editor` creates on `DefaultRootWindow` is this host frame: one root-parented titled `BWindow`, not a second frame beside one the host also created. The host keeps it on the `PluginHostView` rectangle with `XMoveResizeWindow`. The plugin's child of that window, and that child's children, are the drawables the walk paints.

What the 9.11 tree actually does, and what the native host passes:

- **LV2.** `libs/ardour/lv2_plugin.cc` keeps an X11 UI when `lilv_ui_is_a(ui, _world.ui_X11UI)` and `lilv_ui_is_supported(..., suil_ui_supported, _world.ui_GtkUI, ...)` both succeed. The fallback loop calls `lilv_ui_is_supported` with the same GtkUI container. The comment in that file says "Always prefer X11 UIs," and the container argument is still GtkUI, so an X11 UI that SUIL would host natively can fail the check, and a Gtk-only UI can be selected and then fail to instantiate into X11. This program adds one libardour function:

```cpp
// libs/ardour/ardour/lv2_plugin.h
static void set_host_ui_container(const char* uri); // default LV2_UI__GtkUI
```

  Both `lilv_ui_is_supported` call sites use that container instead of `_world.ui_GtkUI`. The GTK binary never calls the setter, so its check stays GtkUI. The native UI calls `set_host_ui_container(LV2_UI__X11UI)` before `PluginManager::refresh` and before any plugin is instantiated. `suil_instance_new` in the native host (the role of `lv2_plugin_ui.cc`, which today passes container `NS_UI "GtkUI"` and a `GtkWidget*`) uses container `http://lv2plug.in/ns/extensions/ui#X11UI` and the host frame as the parent. The UI's child drawable is painted by the blit. Prefix `libsuil` is the library that stays. Bundled `libytk` is not linked into the editor. If SUIL cannot instantiate that UI, the generic parameter view opens and the plugin still processes audio. The `HAVE_SUIL` path is the one this host builds. The no-SUIL loop that looks only for a GtkUI is not the Kanso path.
- **VST3.** `VST3X11PluginUI::view_realized` in `vst3_x11_plugin_ui.cc` calls `IPlugView::attached(window, kPlatformTypeX11EmbedWindowID)`. The native host passes the host frame. The child `attached` then creates is painted by the blit. `vst3_hwnd_plugin_ui.cc` and the NSView file are not the Kanso path.
- **VST2.** `linux_vst_gui_support.cc` calls the existing dispatcher:

```cpp
vstfx->plugin->dispatcher(vstfx->plugin, effEditOpen, 0,
                          (long)LXVST_XDisplay, (void*)(parent_window), 0);
```

  The `AEffect` order is effect, opcode, index, value, ptr, opt. `Display*` is `value` (the `long`). `Window` is `ptr`. The native host passes the display from `XOpenDisplay` and the host frame as `Window`. The child that editor creates, and that child's children, are painted by the walk above. `libs/fst` stays. `effEditOpen` runs only after the runner has consumed `LaunchEditor`, as step 3 of the sequence above. `gui_event_loop` is not started. The proprietary VST2 SDK is not vendored. `windows_vst_plugin_ui.cc` is ported: under `GDK_WINDOWING_WIN32` it passes an HWND to `fst_run_editor`; on this Linux host the file's non-Win32 branch passes `NULL` and is not the live embed. The class exists so the Windows embed is not deleted from the product. It does not grow a Win32 emulator.
- **CLAP.** A search of this 9.11 tree finds no `clap_window` and no CLAP sources. No CLAP host is invented in libardour by this document. The root `Window` above is the parent a CLAP UI would receive (`clap_window.api = "x11"`, `clap_window.x11 = window`) if a later engine adds one. Absence of CLAP in 9.11 is not a reason to drop LV2, VST3, or VST2.

A plugin that sets `CWOverrideRedirect` on a window it creates is stored as kind `kMenu` by the unchanged `XCreateWindow` path (`B_BORDERED_WINDOW_LOOK`, `kMenuWindowFeel` 1025). The UI does not own that `BWindow` and does not call `SetLook` on it. If that editor cannot be used, the generic parameter GUI opens. The plugin still processes audio.

`plugin_window_proxy.cc` is the registry entry that shows and raises the editor window the registry owns (the titled window that contains `PluginHostView`). It is a `WindowRegistry` `BWindow`. It is not a subclass of `Gtkmm2ext::WindowProxy`. Pin management, scan, setup, missing plugin, DSP load, and I/O plugins are the dialog files in the checklist, each a `BWindow` calling the same plugin APIs the GTK file calls.

### Preferences, color, video, Lua, and the rest of the windows

`rc_option_editor.cc` is 5,554 lines of option rows. Rows that read `RCConfiguration` or `SessionConfiguration` keep those accessors. `UIConfiguration` is `gtk2_ardour/ui_config.h`: it includes `ytkmm/enums.h` and `gtkmm2ext/ui_config.h` and extends `Gtkmm2ext::UIConfigurationBase`. The native app does not include that header and does not call `UIConfiguration::instance()`.

The on-disk names in `ui_config.cc` are `ui_config`, `default_ui_config`, and the color suffix `.colors`. The user file is `ARDOUR::user_config_directory()/ui_config` (`libs/ardour/ardour/filesystem_paths.h`). `default_ui_config` is found on the Ardour config search path. The native app reimplements that variable set and reads and writes the same files with `PBD::XMLNode`. `load_color_theme` is how Appearance chooses playhead, grid, region, and waveform colors today. The native Appearance page does the same job from the parsed theme.

The 13 files under `gtk2_ardour/themes/*.colors` are parsed as name-to-RGB maps. The chosen theme name is stored in the reimplemented UI config, in the same keys `load_color_theme` uses. Arrange, playhead, grid, region, and waveform colors come from that map. There is no ytk style binding. Route and region colors stay on those objects; the color dialog edits those. A fixed `rgb_color` palette in place of the 13 themes is the rejected alternative. The checklist, this section, the data model, and the preferences PR all say the themes are parsed.

Key bindings are not loaded by the engine. `Gtkmm2ext::Bindings` (`libs/gtkmm2ext/gtkmm2ext/bindings.h`) includes `ydk/gdkkeysyms.h` and `ytkmm/action.h`. The suffix is `.keys` (`Keyboard::binding_filename_suffix` in `libs/gtkmm2ext/keyboard.cc`). `ArdourKeyboard::setup_keybindings` (`gtk2_ardour/keyboard.cc`) builds `user_keybindings_path` as `user_config_directory() / (lowercase PROGRAM_NAME + minor revision + ".keys")` and scans `*.keys`. The native key editor parses that XML with `PBD::XMLNode` and drives the native action table. It does not include `bindings.h`. A binding edited natively is the file the action table reads.

The native preferences window is a page list (`BListView`) and a form, one page per top-level name in the checklist (General through Triggering). The Control Surfaces page is one of those forms. It calls `ControlProtocolManager::activate` and `deactivate` (`libs/ardour/ardour/control_protocol_manager.h`) and the protocol's setters, `set_state`, and `get_state`. It never calls `ControlProtocol::get_gui()`. `get_gui()` stays the base that returns 0 (`control_protocol.h`). The page owns its `BWindow`s.

`tear_down_gui()` is the virtual hook on `ControlProtocol`. The GTK editor calls it on session close, on deactivation, and on re-init. After the surface rebuild it is the empty base, or it releases only protocol-side state. It does not destroy a GTK window this UI never created, and it does not destroy the page's `BWindow`. The page closes that `BWindow` itself on deactivate. `init_post_engine` still calls `ControlProtocolManager::set_state` from `Config->control_protocol_state()` on the first `AudioEngine::start`. That path must not pull GTK, which is why the surface modules are rebuilt before cutover.

The rebuild drops `libgtkmm2ext`, `libytkmm`, `libcanvas`, and `libwidgets` from every `libs/surfaces/*/wscript` that installs a `.so` the cutover will `ldd`. Dropping only `gmcp_gui.cc` and the `libgtkmm2ext` / `libytkmm` lines is enough for generic MIDI and not enough for the modules that are installed. `launch_control_xl/wscript` links `libcanvas` and `libytkmm` and does not mention `libgtkmm2ext`. Translation units that stay in the protocol build include the toolkit, so the use-line edit alone does not compile. Those includes come out of the units that remain: `console1/c1_panel.cc` (`ytkmm/drawingarea.h`, `gtkmm2ext/gui_thread.h`), `console1/c1_plugin_control_assignment.cc` (ytkmm widgets), `console1.h`, `faderport8/actions.cc` and `faderport8/callbacks.cc` (`gtkmm2ext/actions.h`, also built into faderport16 and faderport2), `us2400/surface.cc` (`gtkmm2ext/gui_thread.h`), and `launch_control_xl.cc` (`gtkmm2ext/gui_thread.h`). The same rule applies to any sibling `ldd` still flags. GUI objects and their headers leave. Protocols (MIDI, OSC, and MCP bytes) stay. The installed set today is cc121, console1, faderport, faderport2, faderport8, faderport16, generic_midi, launch_control_xl, mcp, osc, ssl_uf8, and us2400. `libardour.so` itself does not `NEEDED` gtkmm2ext. Discover `dlopen`s every `.so` on the search path during `ARDOUR::init`, so the rebuilt files, or the absence of the old ones, have to be on that path before init. An empty `control_protocol_state` does not do that.

Video dialogs, `video_timeline.cc`, and `transcode_ffmpeg.cc` stay. They talk to the existing video server the GTK UI talks to (`video_server_dialog.cc`, `tools/videotimeline`). This program does not replace that server. The timeline ruler and the video image frames are `BView`s. The monitor window (`video_monitor.cc`, the Jadeo toggle in the Window menu) is a titled `BWindow`. The video PR ports the ten checklist files (5,083 lines) and `transcode_ffmpeg.cc` (634). The sum is 5,717.

Lua: `luawindow.cc`, `luadialog.cc`, and `lua_script_manager.cc` are native windows over the existing Lua state. `luainstance.cc` (2,471) is the in-process script host that today lives in `gtk2_ardour`. It moves with the UI in the sense that the native binary must still run a script action (`script-1` through `script-9`, and the script manager). It is not rewritten as a new language. Scripts in `share/scripts/` stay. A script runs with the user's privileges, as it does now.

Recorder, trigger page, cue slots, the cue editor, meter bridge, locations, port matrix, bundle manager, plugin manager, MIDI tracer, rhythm ferret, RTA, big clock, big transport, library download, DSP stats, pitch color, speaker layout, monitor, foldback, VCA, summary, group tabs, and editor lists are the files in the checklist. Each unowned file from the review has a PR below. The port matrix is a `BView` grid of ports, fed by the same bundle and port model. It does not draw through Cairo. The log window is the `PBD::Receiver` named in the checklist.

### Thread split

```mermaid
sequenceDiagram
  participant RT as AudioEngine callback
  participant S as Session
  participant EL as PBD EventLoop to BApplication
  participant GUI as BWindow and BView

  RT->>S: process one period
  Note over RT: no BWindow lock, no BView, no file panel, no XNextEvent
  S-->>EL: PBD signal
  EL->>GUI: BMessage, coalesced
  GUI->>S: request_roll / request_locate / request_transport_speed
  Note over S: queues SessionEvent, returns
  GUI->>S: Region::set_position, ControlList::modify, NoteDiffCommand
  Note over GUI: same thread the GTK editor uses for these calls
```

`PBD::EventLoop` (`libs/pbd/pbd/event_loop.h`) is the hook the GTK UI fills with `Gtkmm2ext::UI`. `gui_context()` in `libs/gtkmm2ext/gtkmm2ext/gui_thread.h` is a macro for `Gtkmm2ext::UI::instance()`. It is not a function that returns a replaceable `EventLoop`. The native program does not call it and does not link gtkmm2ext. Signals that the GTK sources connect with that macro are connected, in the new UI, to the `EventLoop` subclass. They are not left pointing at the GTK singleton.

The native program subclasses `PBD::EventLoop`, implements `call_slot` as a `BMessage` to `ArdourApp`, and calls `EventLoop::set_event_loop_for_thread` on the `BApplication` thread. libpbd stays. gtkmm2ext is not linked.

Rules:

- The audio callback and the butler thread never call `BWindow::Lock`, `BView::Draw`, `BMenu`, `BFilePanel`, `XPending`, or `XNextEvent`. They may emit a `PBD::Signal` whose slot only enqueues a message.
- The GUI thread never runs inside `AudioEngine`'s process callback and never blocks the callback on a window lock.
- Transport buttons use `request_*` with `TRS_UI`.
- Edits that the GTK editor already performs on the GUI thread (region geometry, playlist cut/copy/paste, automation `modify`, MIDI diffs, processor reorder, tempo-map `update`) are performed on the GUI thread. Those methods take the locks they already take. This design does not move them onto the callback and does not add a new lock that the callback would wait on.
- A burst of automation or position signals coalesces to one invalidate per view per turn of the looper. The 5.333 ms period is not a GUI frame.
- Exactly one `XNextEvent` caller exists at a time, on the one `Display` `XOpenDisplay` returns. While the host holds the queue, the `BMessageRunner` is that caller. It runs on the app looper, calls `XNextEvent` only when `XPending` is greater than zero, and runs `dispatch_x_events`: `ConfigureNotify` on the parent, `ReparentNotify` installing `_XEventProc`, `LaunchEditor` (`data.l[0] == 0x0FEEDBAC`) calling `vstfx_launch_editor`, button, key, and expose to the named window, then `eventProc` when it is non-null. `gui_event_loop` is not started, so it does not also call `XNextEvent`. The 40 ms idle pass (`effEditIdle`, `dispatcher_wantcall`, destroy) runs on the GUI thread and does not read the queue. While a plugin thread is the caller, the JUCE case named in `dispatch_x_events`, the runner does not call `XNextEvent` for that editor. If the host cannot tell that the plugin took the queue, that editor uses the generic GUI. `LaunchEditor` is still consumed by the runner before `effEditOpen`.

`ulimit -r` is 0, so the callback stays `SCHED_OTHER` unless the system limit changes outside this program. The UI does not call `sched_setscheduler`.

### What is new code, and what is a thin call

Measured GTK surface that the native UI replaces, and the new-code budget. The ranges are additive. They are not a second copy of the 299,951 lines, and they are not the rejected 10–20k subset. The new-code column is unchanged by the recount fixes below. Low sum about 118k. High sum about 182k.

| Area | GTK it replaces (recount) | New C++ | What is thin |
|---|---|---|---|
| App, registry, thread bridge, transport bar, clocks | `ardour_ui*.cc`, `window_manager.cc`, transport and clock files (~8–15k) | 6–9k | `request_*`, `Locations`, config toggles |
| Menu tree, popups, key bindings | `ardour.menus.in` 1033, `editor_actions.cc` 1681, `keyeditor.cc` 664 | 4–7k | Each item names one command. Bindings XML is reimplemented. |
| Action bodies | `editor_ops.cc` 9699, split across five command-group PRs | 6–9k | Most bodies are one playlist or region call plus `Session` history |
| Arrange: lanes, regions, waveforms, playhead, rulers, drags | `editor.cc` 5950, `editor_drag.cc` 8022, mouse, selection, markers, canvas events, rulers, `editing_context.cc` 4404, region and stream views ~8k | 24–36k | Drag end is `set_position`, `trim_front`, `set_length`, or a public `TempoMap` mutator on a writable copy |
| Automation, envelopes, fades | nine `*automation*.cc` files, 4,736, plus the drag finish path | 5–8k | `editor_add`, `modify`, `erase`, fade setters, `Session::commit_reversible_command` |
| Piano roll, event list, step entry, virtual keyboard | `midi_view.cc` 6024, `pianoroll.cc` 3382, step and list and keyboard ~4k | 14–22k | `NoteDiffCommand` on the `Session` |
| Mixer, processor list, faders, meters, knobs | `mixer_ui.cc` 4701, `mixer_strip.cc` 2187, `route_ui.cc` 2908, `processor_box.cc` 5037, `plugin_selector.cc` 1283, plus widgets library 29,421 not ported | 14–22k | `set_value`, `add_processor`, `reorder_processors` |
| Session and file dialogs | 13,408, including `engine_dialog.cc` 3370 and the sfdb pair | 8–11k | `Session` ctor, `save_state`, `import_files`, `AudioEngine::start` |
| Route dialogs | 2,597 | 2–3k | route and group APIs |
| Region and time dialogs | 6,718 | 4–6k | region APIs and `TempoMap::write_copy` / `update` |
| Export dialogs | 3,260 | 2–3k | `ExportHandler::do_export` |
| MIDI dialogs (forms, not the canvas) | 3,340 | 2–3k | the same operators |
| Plugin GUI, pin dialog, scan, embed | plugin UI `.cc` including selector 1,283, generic 1,435, `plugin_ui` 1,113, the embed hosts, plus pin dialog 2,254 | 5–8k | SUIL and `IPlugView::attached` are calls; the form is new |
| Preferences, keys, colors | 7,591 plus 13 `.colors` files parsed as RGB maps | 4–6k | `RCConfiguration` accessors; UI config and `.keys` reimplemented |
| Video | ten `.cc` files 5,083 plus `transcode_ffmpeg.cc` 634 = 5,717 | 4–6k | existing video server protocol |
| Lua UI and script host glue | windows ~2.1k plus `luainstance.cc` 2471 | 2–4k | existing Lua state |
| Recorder, trigger, cue editor, monitor, foldback, VCA, summary, group tabs, editor lists, meters, locations, matrix, RTA, clocks, library, DSP, speaker, tracer, log | the earlier ~13k window list, plus `cue_editor.cc` 2126, `monitor_section.cc` 1372, `foldback_strip.cc` 1139, `vca_master_strip.cc` 631, `editor_summary.cc` 1058, `group_tabs.cc` 986 | 8–12k | engine and port model. Each of those named files has a PR. |
| Peak-tile cache and shared control drawing | replaces canvas 17.6k and the Cairo wave view | 4–7k | `read_peaks` |

**Plan on 120–180 thousand lines of new C++ under `src/kanso/apps/ardour`.** The midpoint is about 150k. About two thirds of that is view code: layout, hit testing, paint, dialog fields. About one third is glue that packs arguments into a libardour call. `libs/tk` (837k), `libs/canvas`, and `libs/gtkmm2ext` are not part of the new line count because they are not copied. The surface-GUI removal deletes translation units from the prefix build. It does not add to this range.

The automation figure 6,282 mixed headers into a `.cc` sum and is withdrawn. The later 5,026 figure is 4,736 plus `control_point.cc` (189) and `control_point_dialog.cc` (101), and it is withdrawn too. The nine `gtk2_ardour/*automation*.cc` files sum to 4,736: `automation_line.cc` 1898, `automation_time_axis.cc` 1245, `automation_region_view.cc` 372, `automation_controller.cc` 363, `automation_streamview.cc` 338, `automation_text_entry.cc` 306, `midi_automation_line.cc` 101, `editor_automation_line.cc` 62, `pianoroll_automation_line.cc` 51. `control_point_dialog.cc` stays only in the region-and-time total of 6,718. `control_point.cc` is the point widget on the drag path. It is not added to the 4,736 and not added to the 6,718. The video figure ~5,940 did not match the listed files and is withdrawn. None of these recounts moves the 120–180k plan. The automation new-code range stays 5–8k.

A 15k-line UI cannot contain a note canvas, an automation editor, a 654-item menu with live handlers, and the dialog set above. Do not publish that number again.

### Drawing and invalidate budget

One session, one user, one machine. Not a server. Design budgets, not measurements:

- Arrange repaint of a dirty rect inside one frame of the app server. Do not repaint every lane on every playhead tick. The playhead is a narrow invalidate.
- Waveform tiles: at most 64 MB resident.
- A session the view code must still scroll: on the order of 64 visible lanes and a few thousand regions. Hit testing walks visible lanes, not every region in the session, and uses the playlist's time order.
- Plugin editor resize follows the size the plugin reports (`IPlugView::getSize`, SUIL widget size). The host resizes `PluginHostView`, then `XMoveResizeWindow` on the root window to that view's screen rectangle. `fit_on_screen` may inset the result. The decorator tab stays on screen.

## API and interface changes

One libardour API is added:

```cpp
// libs/ardour/ardour/lv2_plugin.h
static void LV2Plugin::set_host_ui_container(const char* uri);
```

The default container is `LV2_UI__GtkUI`. Both `lilv_ui_is_supported` calls in `lv2_plugin.cc` use the container from this setter. The GTK binary does not call it. The native UI calls it with `LV2_UI__X11UI` before `PluginManager::refresh`. No libardour function takes a `BWindow`. No session, route, or file-format signature changes.

The surface-module rebuild drops `libgtkmm2ext`, `libytkmm`, `libcanvas`, and `libwidgets` from every `libs/surfaces/*/wscript` that installs a `.so` cutover will `ldd`, and it removes toolkit includes from the translation units that remain (`c1_panel.cc`, `c1_plugin_control_assignment.cc`, `console1.h`, `faderport8/actions.cc`, `faderport8/callbacks.cc`, `us2400/surface.cc`, `launch_control_xl.cc`, and any sibling the same `ldd` still flags). `ControlProtocol::get_gui`, `tear_down_gui`, and `has_editor` stay as they are. `get_gui` keeps returning 0 from the base. `ControlProtocolManager::discover_control_protocols`, `activate`, `deactivate`, and `set_state` stay.

The new process boundary is the command table inside `src/kanso/apps/ardour`. Each action name from `ardour.menus.in` maps to a function. A function is either implemented or, during the program, still absent. An absent function is a failed checklist item. It is not a hidden no-op in a release build. Debug builds log the action name once when an unbound item is chosen. Menu completion is the PR that checks the unbound count is zero. It does not invent the edit, region, track, view, or marker bodies. Those land in the command-group PRs.

Undo is the existing `PBD::HistoryOwner` API on `Session`:

```cpp
void begin_reversible_command(const std::string& cmd_name);
void abort_reversible_command();
void commit_reversible_command(PBD::Command* cmd = 0);
void add_command(PBD::Command* const cmd);
```

Tempo edits are the existing public mutators on a `TempoMap::write_copy()`, followed by `TempoMap::update` or `TempoMap::abort_update`.

The GUI event-loop interface is the existing one:

```cpp
// libs/pbd/pbd/event_loop.h
virtual bool call_slot(InvalidationRecord*, const std::function<void()>&) = 0;
static void set_event_loop_for_thread(EventLoop* ui);
```

`ArdourApp` provides the subclass. `gui_context()` stays a macro for `Gtkmm2ext::UI::instance()` inside gtkmm2ext, which this binary does not link. New connections use the subclass.

Plugin parenting, in the new UI's host:

- SUIL container for an LV2 UI: `LV2_UI__X11UI`, parent the root-parented `Window`. The support check uses that same container because `set_host_ui_container` was called.
- VST3: `IPlugView::attached(window, kPlatformTypeX11EmbedWindowID)` with that `Window`.
- VST2: `effEditOpen` with `Display*` in `value` and that `Window` in `ptr`.

Session XML, `instant.xml`, route state, region state, and automation state are written by the existing `get_state` / `set_state` paths. The native UI does not write a parallel session file.

## Data model changes

None in the session format. A session saved by the native UI opens in the GTK binary, and the reverse, because both call `Session::save_state` and the constructor.

UI-only state:

- Window frames and which pages are detached live in the existing user config directory under the sandbox `HOME`, as a `BMessage` archive written by the registry. They are not stuffed into the session XML and not stuffed into a GTK accel map.
- The reimplemented UI config reads and writes `user_config_directory()/ui_config` and `default_ui_config`. The variable set matches `ui_config_vars.inc.h`. The native code parses it with `PBD::XMLNode`. It does not include `ui_config.h`.
- The 13 `gtk2_ardour/themes/*.colors` files are name-to-RGB maps. The chosen theme name is stored in the UI-config keys `load_color_theme` already uses. Arrange, playhead, grid, region, and waveform colors are looked up in that map. Route and region colors stay on those objects.
- Key bindings stay in the `*.keys` files. The user file is `user_config_directory() / (lowercase PROGRAM_NAME + minor revision + ".keys")`, suffix `.keys`. The native action table parses that XML. The engine does not load it. `RCConfiguration` and `SessionConfiguration` stay the persistence for the preferences and session options that already live there.
- The native selection memento is UI state, stored with the window archive, not in the session file. Selection undo still goes through `Session::add_command` so one undo step restores both.

No migration script. Rollback does not convert files. A theme name written by the native UI is a name the GTK `load_color_theme` path already understands, because the keys and the `.colors` files are the same.

## Alternatives considered

### 1. Keep GTK and keep patching the X11 shim

The shim would grow the next pixmap, menu-feel, and show-counter fix until popups stopped painting black. Rejected. Those bugs are why this program exists. Popup clients have already gone black with the decorator up and the client at RGB 0,0,0. `B_FLOATING_APP_WINDOW_FEEL` and borderless menu windows do not become a sound toolkit by another patch. This document does not specify that patch. The shim is not the UI for Ardour's windows.

A child drawable blitted into the host frame is not this alternative. That blit is the narrow exception in the plugin section: `XCreateWindow`'s non-root branch, and the parent walk in `write_drawable`, `kanso_x11_put_image`, `kanso_x11_fill`, and `read_drawable`. It exists so the editor the plugin creates, including nested grandchildren, fills, and `XCopyArea` sources, is visible. It does not keep GTK, and it does not draw Ardour's own windows.

Cost of the rejection: 120–180k lines of new UI, and foreign plugin UIs still need an X parent. That parent is the root-parented host frame. The child paints into its bitmap. That cost is accepted.

### 2. Ship a 10–20k "day-one audio" subset and park the rest

New/open/save, transport, audio tracks, arrange, mixer, import, WAV export. The menu, the piano roll, automation curves, and the dialog set called a later project. Rejected by the user on 2026-12-19: porting the menu, the piano roll, automation curves, and the dialogs is part of the job, and the port is all or nothing. A subset PR may exist inside the program as an early reviewable step. It is not a non-goal list and not a place the program is allowed to stop. Adding the missing PRs below does not shrink this decision. Menu completion is a check over handlers that already landed, not a place to discover that the editor was never written.

### 3. Keep ArdourCanvas, retarget its draw to `BView`

`libs/canvas` would remain the scene graph and would paint into a view instead of Cairo-on-GTK. Drag classes in `editor_drag.cc` would keep their item pointers. Rejected as the architecture. The canvas is 17.6k lines of a retained-mode scene the dialogs and menus do not use. Keeping it saves none of the dialog set, none of the menu, and none of gtkmm2ext. The interaction code (hit testing, drags, note layout) has to be touched anyway because it is written against canvas items and GTK events. A `BView` that draws regions, notes, and points is less machinery, not more. The drag classes are reimplemented as state objects that call the same engine methods at the end of the drag.

What this alternative gets right, and what the design keeps: the engine calls at the end of `RegionMoveDrag`, `TrimDrag`, `FadeInDrag`, `FadeOutDrag`, `TempoMarkerDrag`, `MeterMarkerDrag`, and `ControlPointDrag` do not change. Tempo calls go through `write_copy` and the public mutators. Undo goes through `Session`.

### 4. One GTK framebuffer inside a single `BWindow`

Rejected earlier for this port: no Xorg on DRM, and no single framebuffer inside one window. It would also keep the entire GTK UI, which is the component being removed.

### 5. Leave surface GTK GUIs loaded and narrow `ldd` to the main executable

The Preferences page would parent the `Gtk::Box` from `ControlProtocol::get_gui()`, and cutover would ignore `NEEDED` entries of `prefix/lib/ardour9/surfaces/*.so`. Rejected. A page cannot be a `Gtk::Box` and also satisfy "do not link GTK." `discover_control_protocols` dlopens every `surfaces/*.so` during `ARDOUR::init`, before `set_state`, so a clean main-executable `ldd` hides the toolkit. An empty `control_protocol_state` only skips `set_state`. Native pages call setters and never `get_gui()`. The modules are rebuilt without `libgtkmm2ext`, `libytkmm`, `libcanvas`, and `libwidgets`, and the translation units that remain drop toolkit includes, before cutover.

### 6. A fixed arrange palette instead of the 13 `.colors` files

Rejected. The checklist already requires the palettes as data. `load_color_theme` is how Appearance picks playhead, grid, region, and waveform colors. The native code parses the files as name-to-RGB maps and stores the chosen theme in the same UI-config keys. No ytk style binding.

## Security and privacy

- **Plugins are in-process**, as they are in the GTK build. A plugin UI can draw and can run code as the user. This program does not add a sandbox and does not widen one. Embedding does not run the plugin as root. The root-parented editor window is a `BWindow` in this team.
- **Lua scripts are in-process** with the user's privileges. The Lua window does not gain a new privilege and does not run scripts by itself at startup. Actions `script-1` through `script-9` stay user-invoked.
- **Library download** (`library_download_dialog.cc`) is user-invoked network, as in the GTK UI. It is not a background phone-home. The build flag `--no-phone-home` stays in force. The dialog does not grow a new telemetry path.
- **Files.** The panel can read the user's Music so import works. Session read and write stay on `/data` or `/var`. The UI does not copy a session into the document store "to be helpful."
- **Devices.** The UI does not chmod `/dev/snd/*`, does not open HDMI by becoming root, and does not restart PipeWire or the media server. If the backend cannot open a device, the engine dialog shows the backend's error.
- **VST2 license.** No proprietary SDK is copied into `src/kanso` or into the prefix as part of this program. The host code already in `libs/fst` is the host.
- **Input.** Menu actions and dialog fields pass strings and numbers into existing engine APIs that already validate session names (`Session::session_name_is_legal`) and route names. The native dialogs use those checks. They do not shell out to a path built from an unsanitized field.
- **Threats this program does not take on:** a malicious plugin, a malicious Lua script the user chose to run, and a malicious file the import path already decodes inside libardour (sndfile and the existing importers). Those are the current Ardour threat model. The native UI does not enlarge it.

## Observability

- The process keeps writing the Ardour log under the sandbox `HOME` (`/data/sandboxes/ardour/home/ardour.log` when launched the way `/tmp/run-ardour.sh` launches). Native code uses the existing `PBD` `DEBUG` and error stream. It does not invent a second logger. The log window is a `PBD::Receiver` on that stream.
- Debug builds count, and log once, every menu action that has no handler. The done build has a zero count. That counter is how a reviewer sees a stub that a screenshot would miss. PR 37 fails if the count is not zero.
- Debug builds assert if `call_slot`'s implementation detects that it is running on the audio callback and about to take a `BWindow` lock. The implementation must enqueue and return. The same assert fires if the audio callback calls `XNextEvent`.
- DSP load, xruns, and buffer figures that `dsp_stats_window.cc` and the engine dialog already read stay on those windows. No new metric pipeline.
- The GUI message queue depth is logged if it exceeds 1,000 pending `BMessage`s. That is a coalesce failure, not a steady state. At 30 Hz playhead updates the queue should stay near empty.
- Plugin embed failures (SUIL returns null, `IPlugView::attached` is not `kResultOk`, `effEditOpen` fails, or a plugin window arrives as `kMenu` because it set override-redirect) are an error on the existing error stream and a visible line in the plugin window. The processor stays in the route. The generic GUI is offered. A child that the blit paints, including a grandchild reached by the parent walk, is a successful custom editor, not one of these failures. Two concurrent `XNextEvent` callers on the plugin `Display` are a debug assert. An editor that opened the generic GUI because the host could not tell whether a plugin thread had taken the queue logs that choice on the error stream.
- `init_post_engine`'s `set_state` logs which surface modules it loads. Cutover review compares that list with `ldd` of each `surfaces/*.so`.

No new alerting system. This is one interactive process.

## Rollout

There is one program and one cutover. There is no staged "audio only" release.

1. **While the checklist is open,** `/tmp/run-ardour.sh` still execs `prefix/lib/ardour9/ardour-9.11.0`. The native binary is built and can be started beside it. An environment variable `ARDOUR_UI=gtk|beapi` selects. Default is `gtk`. The variable is a launch switch between two binaries. It is not a mode inside the GTK process and not a license to stop at a subset.
2. **Sessions are compatible** in both directions the whole time, because the file format does not change. A tester may open the same session in either binary. Do not save a session with the native binary and then claim a missing feature is a file-format gap. Missing behavior is a missing checklist item. Theme names and `.keys` files are the same files both UIs read.
3. **Cutover** is the PR that flips the default to `beapi` after the checklist is ticked, the surface modules have been rebuilt, and `ldd` on the native binary and on every `prefix/lib/ardour9/surfaces/*.so` does not show `libytk`, `libydk`, `libgtkmm2ext`, `libcanvas`, or `libwidgets`. `libsuil` may appear on the main binary, because LV2 embed uses it. A SUIL wrapper that dlopens GTK for a plugin UI may appear only after a plugin editor opens, and that is recorded in the plugin PR, not hidden. `ldd` of the main executable alone is not the gate.
4. **Rollback** is `ARDOUR_UI=gtk` or pointing the launcher back at the GTK binary. No file migration runs. Unsaved native-only window layout (the `BMessage` frame archive) is ignored by GTK. Session content is not.

The GTK sources in the Ardour tree are not deleted by this program. They remain the rollback binary. They are not the UI Kanso ships once the default has flipped.

## Risks

| Risk | Severity | Mitigation |
|---|---|---|
| Scope. 120–180k lines, a 654-item menu, and the full dialog set. A subset will look like a finished DAW before it is one. | High | The checklist is the definition of done. Automation, the piano roll, and the dialog groups are required PRs in the middle of the plan. The last steps are the zero-unbound menu check and then cutover. Early PRs say they are not a stop. The launcher default stays `gtk` until the checklist is true. |
| MIDI edit fidelity. `midi_view.cc` is 6,024 lines of overlap, hit testing, and drag modes. A clean rewrite can drop a gesture and still "show notes." | High | Same `NoteDiffCommand` commits on the `Session`. The note canvas is shared by the inline region and the detached roll. The PR is not done until move, resize, velocity, channel, add, delete, and undo match on a fixture session. No second, simpler roll. `cue_editor.cc` uses that canvas. |
| Plugin embed. The host frame paints. A nested child, a fill, or a copy whose source is a child does not, until the parent walk is in `write_drawable`, `kanso_x11_put_image`, `kanso_x11_fill`, and `read_drawable`. `gui_event_loop` and the runner both calling `XNextEvent` steal `LaunchEditor` or race a JUCE UI thread. | High | Host frame stays a root-parented titled `BWindow` (look 1, feel 0, kind `kSession`). The four paint functions walk `slot->parent` to the `ChromeWindow` and add origins, so grandchildren, `XFillRectangle`, the `XCreateSimpleWindow` background fill, and `XCopyArea` from a child all hit that bitmap. The runner is the only `XNextEvent` caller and runs `dispatch_x_events`. `gui_event_loop` is not started. A plugin thread that takes the queue, the JUCE case, becomes the caller and the runner stops. If the host cannot tell, that editor uses the generic GUI. `LaunchEditor` is consumed by the runner before `effEditOpen`. Custom editors stay in scope. No new CLAP host. Win32 VST class ported and not pretended to run here. |
| A plugin sets override-redirect and the unchanged shim builds a `kMenu` window. | Medium | The UI does not call `SetLook` on a `BWindow` it does not own. If that editor cannot be used, the generic GUI opens and the plugin still processes. |
| Control surfaces map GTK at `ARDOUR::init`, because `discover_control_protocols` dlopens every `surfaces/*.so` before `set_state`. An empty `control_protocol_state` does not stop that. | High | Native pages never call `get_gui()`. PR 32 drops `libgtkmm2ext`, `libytkmm`, `libcanvas`, and `libwidgets` from every surface wscript and strips toolkit includes from the units that remain. The dev process calls `init` only after that search path holds the rebuilt modules, or the GTK-linked `.so` files are absent. `ldd` covers every `surfaces/*.so`. |
| File panel versus the document VFS. Import must see Music. Sessions must not move onto the document store. A POSIX bypass next to `BFilePanel` would fork the file model again. | Medium | `BFilePanel` pointed at Music for import and at `/data` or `/var` for sessions. If the panel cannot see Music, stop and report. Do not add a private `opendir` browser. Do not redesign the VFS in this program. The sfdb PR is still that panel, plus audition and import options. |
| GTK binary removed too early. The native UI can roll transport and cannot yet quantize a note or open the loudness dialog. | Medium | Two binaries until cutover. Cutover is after the checklist. Rollback is the launcher. |
| `Show`/`Hide` counter and menu windows. The shim's black frames came from this. | Medium | `Show` once, `Hide` once. Menus are `BMenuBar` / `BPopUpMenu` only. No look 19, no feel 4, for Ardour windows. The plugin window is mapped once with `XMapWindow`. |
| Audio callback waits on the GUI, or the X drain blocks the looper. | High | `PBD::EventLoop` posts a `BMessage` and returns. `XNextEvent` runs only when `XPending` is greater than zero, on the GUI looper. Debug assert on a lock or an `XNextEvent` from the callback. Meters paint on the GUI timer from data the engine already published. |
| Waveform peak reads on the GUI thread stall the arrange. | Medium | Tile cache, 64 MB cap, worker plus `BMessage`. No peak read on the callback. |
| Video server is an external program. The dialogs can be ported and still have nothing to talk to. | Medium | Dialogs, `transcode_ffmpeg.cc`, and the timeline view are in scope. Replacing the server is not. The window shows the server's error when it is down. |
| GPL accident. Copying a GTK file into an unrelated app, or linking libardour into a non-GPL tool. | Medium | The UI lives in `src/kanso/apps/ardour` and stays GPL-2.0-or-later. It is an Ardour UI, not a kit demo. |
| `XOpenDisplay` before `ArdourApp` constructs a second `BApplication`. | Medium | PR 1 constructs `ArdourApp` and does not open the display. The plugin PR opens it after the app exists. |

## Open questions

These do not reopen scope. The embed architecture and the control-surface page are decided above.

1. **SUIL wrappers in the prefix.** The host container is `LV2_UI__X11UI`. The remaining fact to check, in the plugin PR, is whether prefix `libsuil` can instantiate an X11 UI in an X11 parent, and whether any Gtk UI still wraps into that parent. If a given UI returns null from `suil_instance_new`, the generic parameter GUI is the fallback and the plugin still runs. The question is not which container the support check uses.
2. **Music through `BFilePanel`.** Confirm the panel lists the user's Music directory without a VFS change. If it does not, that is a reported blocker. It is not permission to design a VFS rewrite here, and not permission to keep the GTK chooser.
3. **ALSA device.** Opening `hw:1,11` needs a device node this user cannot open. Left as it is. `ARDOUR_ALSA_DEVICE=null` stays until someone changes device permissions outside this program.
4. **Document-store sessions.** Who proves write and fsync, and when, is not decided here. Until that proof, sessions stay on `/data` or `/var`.
5. **Packaging.** The binary links `/data/sandboxes/ardour/prefix` and is not installed to `/usr`. A later package can move the prefix. This program does not.

## References

- This document: `docs/plan/ardour-beapi-ui.md` in the Kanso-Ports repository. Neighboring notes: `docs/plan/PORTS_LANES.md` and `docs/plan/PORTS_STATUS.md`. The OS tree's media and ports notes are `docs/plan/MEDIA_DESIGN.md` and `docs/plan/PORTS_DESIGN.md` in Kanso-Operating-System.
- Ardour 9.11 source: `/data/sandboxes/ardour/work/src/ardour-9.11`.
- Menu source: `gtk2_ardour/ardour.menus.in` (1,033 lines, 654 `<menuitem>` tags, 71 `<menu>` tags, `Popup` as its own attribute).
- Engine headers: `libs/ardour/ardour/session.h` (`Session` extends `PBD::HistoryOwner`), `route.h`, `stripable.h`, `track.h`, `playlist.h`, `region.h`, `audioregion.h`, `automation_list.h`, `automation_control.h`, `midi_model.h`, `audioengine.h`, `audio_backend.h`, `source_factory.h`, `export_handler.h`, `location.h`, `session_configuration_vars.inc.h`, `filesystem_paths.h`, `plugin_manager.h` (`refresh(bool cache_only = false)`), `control_protocol_manager.h` (`discover_control_protocols`, `activate`, `deactivate`, `set_state`).
- Startup: `libs/ardour/ardour/ardour.h` (`init`, `init_post_engine`, `cleanup`), `libs/ardour/globals.cc` (`running_from_gui`, `AudioEngine::create` inside `init`, `init_post_engine` refresh-skip and `ControlProtocolManager::set_state`), `libs/ardour/audioengine.cc` (`start` calls `init_post_engine`). GTK main passes `with_gui` true from `gtk2_ardour/main.cc`.
- Tempo: `libs/temporal/temporal/tempo.h`. Public RCU entry points are `write_copy`, `set`, `update`, `abort_update`. Public mutators include `set_tempo`, `set_meter`, `remove_tempo`, `remove_meter`, `move_tempo`, `move_meter`, `replace_tempo`, `change_tempo`. `add_tempo`, `add_meter`, and `remove_point` are private. GTK pattern: `gtk2_ardour/editor_tempodisplay.cc`.
- Undo: `libs/pbd/pbd/history_owner.h`. GTK commit path: `gtk2_ardour/editor_ops.cc` (`Editor::commit_reversible_command`). Selection UI state: `gtk2_ardour/selection_memento.h`. Native code does not include `editing_context.h`.
- Control-list edits: `libs/evoral/evoral/ControlList.h`.
- Cross-thread UI hook: `libs/pbd/pbd/event_loop.h`. `gui_context()` is the `Gtkmm2ext::UI::instance()` macro in `libs/gtkmm2ext/gtkmm2ext/gui_thread.h`. The native loop does not call it.
- Log window behavior to reimplement: `libs/gtkmm2ext/gtk_ui.cc` (`show_errors`, `toggle_errors`, `display_message`). The native type is `PBD::Receiver` in `libs/pbd/pbd/receiver.h`.
- UI config files: `gtk2_ardour/ui_config.cc` (`ui_config`, `default_ui_config`, `.colors`, `load_color_theme`). Key-binding suffix `.keys`: `libs/gtkmm2ext/keyboard.cc`. User path: `gtk2_ardour/keyboard.cc` (`ArdourKeyboard::setup_keybindings`). Themes: `gtk2_ardour/themes/*.colors` (13 files).
- Control surfaces: `libs/ctrl-interface/control_protocol/control_protocol/control_protocol.h` (`get_gui` returns 0, `tear_down_gui`, `has_editor`). GTK page: `gtk2_ardour/rc_option_editor.cc` (the `get_gui` cast). Discover dlopens every module: `libs/ardour/control_protocol_manager.cc` (`Glib::Module`) from `ARDOUR::init` in `globals.cc`. Surface edits: every `libs/surfaces/*/wscript` use-line for `libgtkmm2ext`, `libytkmm`, `libcanvas`, and `libwidgets`, plus toolkit includes in `console1/c1_panel.cc`, `c1_plugin_control_assignment.cc`, `console1.h`, `faderport8/actions.cc`, `faderport8/callbacks.cc`, `us2400/surface.cc`, `launch_control_xl.cc`, and any sibling `ldd` still flags. `launch_control_xl/wscript` links `libcanvas` and `libytkmm`. Proxy type to avoid: `gtk2_ardour/window_manager.h`, `libs/gtkmm2ext/gtkmm2ext/window_proxy.h`.
- Drag and automation behavior to match: `gtk2_ardour/editor_drag.h`, `editor_drag.cc` (`ControlPointDrag::finished`), `automation_line.cc` (`modify`, `erase`, `value_edited`).
- LV2 UI selection: `libs/ardour/lv2_plugin.cc` (both `lilv_ui_is_supported` calls). The new setter lives on `LV2Plugin` in `libs/ardour/ardour/lv2_plugin.h`. SUIL instantiate today: `gtk2_ardour/lv2_plugin_ui.cc`. VST3 parent: `gtk2_ardour/vst3_x11_plugin_ui.cc`. VST2 parent: `gtk2_ardour/linux_vst_gui_support.cc` (`vstfx_create_editor`, `dispatch_x_events`, `gui_event_loop`, `vstfx_launch_editor`, `effEditOpen` with `Display*` in `value` and `Window` in `ptr`, atom `_XEventProc`). Windows VST class: `gtk2_ardour/windows_vst_plugin_ui.cc`.
- Kanso window looks and the menu feel: `src/kanso/libs/include/kanso/interface/Window.h`, `src/kanso/libs/include/kanso/interface/WindowPrivate.h` (`kMenuWindowFeel` 1025). Show counter: `src/kanso/kits/interface/Window.cpp` (`fShowLevel` starts at 1, `Show` decrements, `Hide` increments).
- App build pattern: `src/kanso/apps/midiplayer/CMakeLists.txt` (`kanso_port_program`) and `src/kanso/apps/midiplayer/MidiPlayer.rdef` (the `app_signature` resource; Ardour's string is `application/x-vnd.kanso-ardour`).
- File panel: `src/kanso/libs/include/kanso/storage/FilePanel.h`.
- Shim: `src/kanso/libs/kanso_x11/src/Shim.cpp`. `XOpenDisplay` builds `application/x-vnd.kanso-ardour` only when `be_app` is null. `XCreateWindow` calls `kanso_x11_create` for parent 0 or 1. The non-root branch stores a slot with `window = NULL`; that branch is the one this program changes so the child stays parented to the host frame. `kanso_x11_create` birth look/feel is titled / normal unless the window is a menu. `CWOverrideRedirect` forces kind `kMenu`. `XMapWindow` / `kanso_x11_map` calls `Show` once and `fit_on_screen` for non-menu windows. `XMoveResizeWindow` also calls `fit_on_screen`. `XReparentWindow` updates the parent id and is not part of the change. `XPending` returns the queue size. `XNextEvent` waits while the queue is empty and pops the event. `write_drawable` returns `BadDrawable` when `slot->window` is null. `kanso_x11_put_image` and `kanso_x11_fill` return `BadWindow` through `lock_window(NULL)`. `read_drawable` returns false. Those four walk `slot->parent` until a `ChromeWindow`, adding each null-window slot's origin. A pixmap stays a pixmap. A root window uses its own `ChromeWindow`. `XFillRectangle` and the `XCreateSimpleWindow` background fill go through `kanso_x11_fill`. `XCopyArea` reads through `read_drawable`. `ChromeView::Blit` and `ChromeView::Fill` invalidate. `ChromeView::MouseDown` hit-tests child slots and posts a `ButtonPress`. VST2 queue behavior is `gtk2_ardour/linux_vst_gui_support.cc`: `vstfx_create_editor` posts `LaunchEditor` (`data.l[0] == 0x0FEEDBAC`), `dispatch_x_events` handles `ConfigureNotify`, `ReparentNotify` (`_XEventProc`), and that client message by calling `vstfx_launch_editor`, then calls `eventProc`. `gui_event_loop` is the `XNextEvent` loop this host does not start. `XOpenDisplay` returns the existing `Display` on a second call.
- Running binary and launcher: `/data/sandboxes/ardour/prefix/lib/ardour9/ardour-9.11.0`, `/tmp/run-ardour.sh`. The launcher does not set the application signature.

## Key Decisions

1. **The scope is the whole UI.** Decided by the user on 2026-12-19. The menu tree, the piano roll, automation curves, and every secondary dialog are in the program. Phased pull requests are an order of work. No phase is a stopping point. The 10–20k audio subset is not the design and not a non-goal bucket to park the rest in. The extra PRs below add owners. They do not shrink the program.
2. **The engine stays, with two bounded libardour exceptions and one shim exception.** `Session`, `Route`, `Playlist`, `Region`, `AutomationList`, `MidiModel`, `AudioEngine`, the ALSA backend, and the session file format are not redesigned. The libardour exceptions are `LV2Plugin::set_host_ui_container` (default `LV2_UI__GtkUI`; this host sets `LV2_UI__X11UI` before `PluginManager::refresh`) and dropping GTK from `libs/surfaces` wscripts, including the toolkit includes in the translation units that remain. The shim exception is the plugin child blit in `XCreateWindow`'s non-root branch and the parent walk in `write_drawable`, `kanso_x11_put_image`, `kanso_x11_fill`, and `read_drawable`. No `BWindow` parameter is added. Protocols are not rewritten. Ardour's own windows stay off the shim.
3. **Control-surface pages are native, and the modules are rebuilt before discover can see them.** The page calls `ControlProtocolManager::activate`, `deactivate`, and the protocol setters / `set_state` / `get_state`. It never calls `get_gui()`. `tear_down_gui()` remains the session-close, deactivate, and re-init hook and does not destroy a GTK window this UI never created. `discover_control_protocols` dlopens every `surfaces/*.so` during `ARDOUR::init`, before `set_state`. An empty `control_protocol_state` skips only `set_state`. The dev process stays free of ytk only when the protocol search path already holds the rebuilt modules, or those GTK-linked `.so` files are absent, before `init` runs. `init_post_engine` still calls `set_state` on the first `AudioEngine::start`. The registry does not subclass `Gtkmm2ext::WindowProxy`. Cutover `ldd` is the main executable and every `prefix/lib/ardour9/surfaces/*.so`. Narrowing that check to the main `NEEDED` list is rejected.
4. **Foreign plugin UIs use a root-parented host frame, and the child paints into it.** Parent 0 or 1, so `kanso_x11_create` builds a `ChromeWindow`, kind `kSession`, look 1, feel 0. The host calls `XMapWindow` once and keeps the frame equal to `PluginHostView`'s screen rectangle with `XMoveResizeWindow`. `fit_on_screen` may inset that rectangle and is left alone. The plugin's `XCreateWindow` uses that frame as parent. The non-root branch leaves `window` null and keeps the parent id and the origin. `write_drawable`, `kanso_x11_put_image`, `kanso_x11_fill`, and `read_drawable` walk `slot->parent` until a `ChromeWindow`, adding each null-window slot's origin, so a grandchild, a fill, and an `XCopyArea` source paint in that bitmap. A pixmap stays a pixmap. A root window uses its own `ChromeWindow`. The unchanged shim does not paint the editor. Exactly one `XNextEvent` caller exists at a time. `gui_event_loop` is not started. The GUI-thread runner performs `dispatch_x_events`: `ConfigureNotify` on the parent calls `VSTSizeWindow`, `ReparentNotify` installs `_XEventProc`, `LaunchEditor` with `data.l[0] == 0x0FEEDBAC` calls `vstfx_launch_editor` before `effEditOpen`, and a non-null `eventProc` receives the event. While a plugin thread is the reader, the JUCE case that comment names, the runner does not call `XNextEvent` for that editor. If the host cannot tell, that editor uses the generic GUI. The audio callback never touches the queue. `XOpenDisplay` runs only after `ArdourApp` exists. `effEditOpen` passes `Display*` as `value` and `Window` as `ptr`. VST3 `attached` and SUIL X11UI receive that same frame. A plugin that sets override-redirect becomes `kMenu`; the UI does not call `SetLook` on it, and the generic GUI opens if that editor cannot be used. A successful open that creates a child is a custom editor and stays on screen. This shim edit does not become the UI for Ardour's own windows.
5. **Native menus are `BMenuBar` and `BPopUpMenu`.** Not X override-redirect windows. Not look 19. Not feel 4. Titled windows are look 1, feel 0. `Show` and `Hide` are used as a counter.
6. **Drawing is `BView`, not Cairo-on-GTK.** Regions, notes, automation points, waveforms from `AudioSource::read_peaks`, meters, and the port matrix are views. ArdourCanvas and ArdourWaveView are not ported.
7. **The audio callback never waits on the GUI.** Cross-thread delivery is `PBD::EventLoop::call_slot` implemented as a `BMessage`. Transport goes through `request_*`. Edits go through the same GUI-thread engine calls the GTK editor uses. `gui_context()` is not called.
8. **New code lives in `src/kanso/apps/ardour`**, C++17, GPL-2.0-or-later. The build is `kanso_port_program` plus `target_link_libraries` against `/data/sandboxes/ardour/prefix` (`libardour.so.3`, `libpbd`, `libtemporal`, `libevoral`, `libaudiographer`, `libsuil`, the ALSA backend) and an `.rdef` whose signature is `application/x-vnd.kanso-ardour`. The native `BApplication` uses that signature because `/tmp/run-ardour.sh` does not set it. `src/haiku-upstream` and `src/linux-upstream` are not modified. Nothing is installed into `/usr`.
9. **Sessions stay on `/data` or `/var`.** Import uses `BFilePanel` and must be able to reach Music. The sfdb PR owns audition and import options on top of that panel. No VFS rewrite in this program. Audio stays ALSA through PipeWire at 48 kHz, quantum 256. The media-kit ring is not used. The 16-slot ring is not shrunk.
10. **The GTK binary remains the launcher default** until the checklist is complete and the surface modules are clean. Rollback is the launcher, because the session format did not change.
11. **Size.** The full native UI is planned at 120–180k new lines (low about 118k, high about 182k). A figure near 15k is a subset, and the subset is rejected. The nine `*automation*.cc` files are 4,736 lines. `control_point_dialog.cc` (101) is only inside the region-and-time 6,718. `control_point.cc` (189) is not in either sum. Video `.cc` files are 5,717 including `transcode_ffmpeg.cc`.
12. **Tempo edits use the public RCU API.** `TempoMap::write_copy`, the public mutators (`set_tempo`, `set_meter`, `remove_tempo`, `remove_meter`, `move_tempo`, `move_meter`, `replace_tempo`, `change_tempo`), then `TempoMap::update` or `abort_update`. Private `add_tempo`, `add_meter`, and `remove_point` are not called.
13. **Undo is `Session` / `HistoryOwner`.** `begin_reversible_command`, `add_command`, `commit_reversible_command`, `abort_reversible_command`. The native selection memento is UI state added on that history. `EditingContext` is not used.
14. **UI configuration and key bindings are reimplemented files.** Same `ui_config`, `default_ui_config`, and `*.keys` paths, parsed with `PBD::XMLNode`. The 13 `.colors` files are name-to-RGB maps stored under the existing theme keys. No ytk style binding. The log window is a `PBD::Receiver`.
15. **Startup is specified.** `ARDOUR::init(..., true)` calls `discover_control_protocols`, which dlopens every `surfaces/*.so` on the search path, before `AudioEngine::start`. An empty `control_protocol_state` skips only `set_state`. Then `set_backend` and `start` (so `init_post_engine` runs), `set_host_ui_container` then `PluginManager::refresh(true)` from the UI, `Session` construction after that, `ARDOUR::cleanup` on quit. `XOpenDisplay` comes after `ArdourApp`.

## PR Plan

Ordered. Each PR is reviewable on its own. None of them is a release, and none of them is a point at which the program may stop. The definition of done is the checklist in Goals, reached only after the last PR. The GTK binary keeps building through all of these. The launcher default flips in the last PR.

Early PRs exist so a session can be loaded and heard under review. They are scaffolding. A reviewer who can roll transport and export a WAV does not get to call the UI done. `editor_ops.cc` is split into command groups before the menu check. The menu check does not invent those commands.

### PR 1. Process skeleton and link line

- **Files:** `src/kanso/apps/ardour/CMakeLists.txt` (`kanso_port_program`, `target_link_libraries`), `ArdourApp`, the `.rdef`, launch notes for `ARDOUR_UI`.
- **Depends on:** the existing prefix at `/data/sandboxes/ardour/prefix`.
- **Does:** `BApplication("application/x-vnd.kanso-ardour")`. The `.rdef` carries the same signature. Links `libardour.so.3`, `libpbd`, `libtemporal`, `libevoral`, `libaudiographer`, and the ALSA backend. One empty titled window, look 1 feel 0, `Show` once, placed with `get_deskbar_frame`. Does not call `XOpenDisplay`. Does not call `ARDOUR::init`. Does not link ytk, ydk, gtkmm2ext, canvas, or widgets. `ldd` of this binary is part of the review.
- **Not done:** no session, no menu, no plugin display.

### PR 2. GUI event loop

- **Files:** `EventLoop` subclass in `src/kanso/apps/ardour`.
- **Depends on:** PR 1.
- **Does:** `PBD::EventLoop::call_slot` posts a `BMessage`. `set_event_loop_for_thread` on the app thread. A test signal from a non-GUI thread repaints a view. Asserts that the slot does not take `BWindow::Lock` on the calling thread. Does not call `Gtkmm2ext::UI::instance()` or `gui_context()`.
- **Not done:** the engine is not driven yet.

### PR 3. Window registry and dialog base

- **Files:** registry, `BWindow` dialog base, progress window equivalent of `interthread_progress_window.cc`.
- **Depends on:** PR 2.
- **Does:** Named windows can be shown, hidden, and raised. The progress window is updated from the butler by `BMessage` on the event loop from PR 2. Modal questions use modal look and app-modal feel. Show/Hide are paired. Frames stay above the deskbar. The registry does not subclass `Gtkmm2ext::WindowProxy` and does not include `window_manager.h`.
- **Not done:** the windows are empty.

### PR 4. Startup and session new, open, save

- **Files:** startup sequence, a first cut of the session dialog and save-as path. Not the whole session dialog group. Not `engine_dialog.cc`.
- **Depends on:** PR 2, PR 3.
- **Does:** `ARDOUR::init(..., true)`. Discover runs inside init and dlopens every `surfaces/*.so` on the protocol search path. An empty `control_protocol_state` skips only the later `set_state`. This PR's dev run points that path at the rebuilt modules, or at a directory those GTK-linked `.so` files are absent from, before init. `AudioEngine::create` has already run inside init. `set_backend` and `AudioEngine::start`, so `init_post_engine` runs, including `ControlProtocolManager::set_state` when the node is set. `LV2Plugin::set_host_ui_container(LV2_UI__X11UI)`, then `PluginManager::instance().refresh(true)`. Construct `Session` on a path under `/data` or `/var`. `save_state`, `rename`, close. `ARDOUR::cleanup` on quit. Recent list from the existing config. The GTK binary can open the same directory afterward.
- **Not done:** metadata, archive, templates, cleanup, missing-file flows, the engine dialog. This PR is how reviewers load a session. It is not the session-dialog checklist.

### PR 5. Transport bar

- **Files:** transport view, clocks.
- **Depends on:** PR 4.
- **Does:** `request_roll`, `request_stop`, `request_locate`, `request_play_loop`, `request_transport_speed`, `maybe_enable_record`, `goto_start`, `goto_end`, `midi_panic`. Punch and auto-input and auto-return toggle `SessionConfiguration`. Clocks on the GUI timer. Playhead position is read, not yet drawn on a canvas.
- **Not done:** the Transport menu's mark and cue submenus. Those bodies land in the marker command PR.

### PR 6. Arrange: regions, waveforms, playhead, move and trim

- **Files:** `ArrangeView`, lane view, region view, peak cache, move drag, trim drag, rulers for time and markers.
- **Depends on:** PR 5.
- **Does:** Draw audio regions from `read_peaks` under the 64 MB cap. Playhead invalidate at about 30 Hz, coalesced. `RegionMoveDrag` commits `set_position` inside `Session::begin_reversible_command`. `TrimDrag` commits `trim_front` / `set_length` the same way. Tempo and meter drags, when this PR draws the markers, use `TempoMap::write_copy`, the public mutators, and `TempoMap::update`. Marker locations display.
- **Not done:** fades, automation lanes, MIDI notes, the rest of the drags. An arrange that shows waveforms is not the editor checklist.

### PR 7. Mixer strips and processor list

- **Files:** mixer window, strip, fader, meter, knob, processor `BListView`.
- **Depends on:** PR 4.
- **Does:** `gain_control`, `mute_control`, `solo_control`, `rec_enable_control`. `foreach_processor`, `add_processor`, `remove_processor`, `reorder_processors`. Meters paint on the GUI thread.
- **Not done:** `plugin_selector.cc`, the processor context menu's full item set, pin dialog, custom plugin editors, monitor, foldback, VCA.

### PR 8. Import and export, the thin file-panel path

- **Files:** import panel, simple export, `BFilePanel` wiring.
- **Depends on:** PR 4, PR 6.
- **Does:** Import copy via `Session::import_files`. Embed via `SourceFactory::createExternal`. Panel directory for audio is the user's Music. Session paths stay on `/data` or `/var`. Quick export of a WAV through `ExportHandler::do_export`.
- **Not done:** `sfdb_ui.cc`, `editor_audio_import.cc`, `export_format_dialog.cc` (1,356 lines), stem export, video export, MIDI export. This PR must not be described as "import is done" or "export is done."

### PR 9. Engine dialog

- **Files:** native `engine_dialog.cc` (3,370).
- **Depends on:** PR 4.
- **Does:** Audio/MIDI setup. `available_backends`, `set_backend`, `start`, `stop`, `running`, `setup_required`, and the `AudioBackend` device, rate, buffer, MIDI, and latency calls. `start` is the same call that runs `init_post_engine`. The dialog states `ARDOUR_ALSA_DEVICE=null` and does not chmod a device node. Window menu Audio/MIDI setup opens this window.

### PR 10. Sound file database and audio import

- **Files:** native equivalents of `sfdb_ui.cc` (2,284) and `editor_audio_import.cc` (1,181).
- **Depends on:** PR 8.
- **Does:** Audition, import options, and the import-status form. Still ends in `import_files` and `createExternal`. Still uses `BFilePanel`. This is the rest of the session-group import files. It is not a VFS rewrite.

### PR 11. Automation curves, lanes, envelopes, fades

- **Files:** automation lane view, control-point drag, region gain envelope, fade drags, control-point dialog, automation text entry.
- **Depends on:** PR 6. Mixer faders from PR 7 for touch.
- **Does:** Draw `AutomationList` in lanes and on audio regions. Add, move, and delete points through `editor_add`, `modify`, `erase`. Undo via `MementoCommand<AutomationList>`, `Session::add_command`, and `Session::commit_reversible_command`. Fade-in and fade-out drags. `show-touched-automation`. Lane mode via `set_automation_state` and touch via `start_touch` / `stop_touch`. `AudioRegion::set_scale_amplitude` for constant gain. Repaint posts go through the `EventLoop` subclass.
- **This is required scope, not a follow-up.** The arrange PR is not complete without this one. The program is still not done after it.

### PR 12. Piano roll

- **Files:** `NoteCanvas`, inline MIDI region, `PianoRollWindow`, keyboard header, velocity lane, event list.
- **Depends on:** PR 6, PR 11 (MIDI controller lanes reuse the point editor).
- **Does:** Detached roll and inline notes. Per-note move, resize, add, delete, velocity, channel. Commits `MidiModel::NoteDiffCommand` with `apply_diff_command_as_commit` on the `Session`. Event list edits the same model. Patch-change and SysEx diffs are included.
- **This is required scope.** A session with a MIDI region that only shows a rectangle is not done.

### PR 13. Step entry, virtual keyboard, and the MIDI dialogs

- **Files:** step entry, step editor, virtual keyboard, and the MIDI dialog files in the checklist (note, velocity, channel, note select, quantize, transform, transpose, patch change, chord, scale).
- **Depends on:** PR 12.
- **Does:** Each dialog is a form over the existing operator or diff command. Step entry and the virtual keyboard insert notes through the same diff path. Window menu can show the virtual keyboard.
- **Not done:** the rest of the dialog groups. `cue_editor.cc` is PR 35.

### PR 14. Session and file dialogs, the remainder

- **Files:** native equivalents of `session_dialog.cc`, `session_metadata_dialog.cc`, `session_option_editor.cc`, `session_archive_dialog.cc`, `template_dialog.cc`, `save_template_dialog.cc`, `save_as_dialog.cc`, `missing_file_dialog.cc`, `missing_filesource_dialog.cc`, `ambiguous_file_dialog.cc`, `add_route_dialog.cc`, and the progress window if PR 3 did not finish it.
- **Depends on:** PR 4.
- **Does:** Every remaining session-group checklist file has a native window and calls the same `Session` method. Cleanup, archive, templates, metadata, missing files. `engine_dialog.cc` is PR 9. `sfdb_ui.cc` and `editor_audio_import.cc` are PR 10.
- **Not a stop.** Export format, region tools, and preferences are still open.

### PR 15. Route and mixer dialogs

- **Files:** duplicate routes, both panner editors, panner editor base, route comment, route group, speaker dialog, strip export, strip import, trigger jump.
- **Depends on:** PR 7.
- **Does:** The route checklist, including speaker layout. The Window menu shows speaker configuration even though the GTK `ardour.menus.in` has that item inside `#if 0`.

### PR 16. Region and time dialogs

- **Files:** region editor and its window, audio region editor, layering order, analysis, loudness, normalize, strip silence, time fx, tempo, insert/remove time, BBT marker, ruler, transport masters, varispeed, rhythm ferret.
- **Depends on:** PR 6, PR 11.
- **Does:** The region-and-time checklist. The tempo dialog uses `TempoMap::write_copy`, the public mutators, and `TempoMap::update`. Loudness and spectrum open from the Region menu actions once the region command PR binds them. This PR supplies the windows.

### PR 17. Export dialogs, the remainder

- **Files:** export dialog, export format dialog, the rest of `editor_export_audio.cc`, MIDI export, stem and quick-export actions that PR 8 did not bind.
- **Depends on:** PR 8.
- **Does:** Format and preset editing against `share/export/` and `ExportHandler`. Region bounce and region export actions have windows to open.

### PR 18. Plugin selector

- **Files:** native `plugin_selector.cc` (1,283).
- **Depends on:** PR 7.
- **Does:** The chooser `mixer_ui.cc` constructs. Insert from the chooser calls `Route::add_processor`. This PR is the chooser only. Embed is PR 19.

### PR 19. Plugin dialogs and embed

- **Files:** `PluginHostView`, the root-parented host frame, the child-blit in `src/kanso/libs/kanso_x11/src/Shim.cpp` (`XCreateWindow`'s non-root branch, and the parent walk in `write_drawable`, `kanso_x11_put_image`, `kanso_x11_fill`, and `read_drawable`), the GUI-thread X reader that performs `dispatch_x_events`, generic parameter view, LV2 SUIL host, VST3 X11 attach, VST2 `effEditOpen` parent, Windows VST class (Linux branch only as live code), pin dialog, scan, setup, missing plugin, preset, DSP-load window, I/O plugin window, plugin manager, processor context menu. The `LV2Plugin::set_host_ui_container` declaration is added with PR 4; this PR is what calls `suil_instance_new` against it.
- **Depends on:** PR 2, PR 4, PR 7, PR 18.
- **Does:** `XOpenDisplay` after `ArdourApp`. One root-parented host frame per open editor, look 1 feel 0, `XMapWindow` once, `XMoveResizeWindow` to the host view's screen rectangle. A non-root child, and that child's children, blit into the host `ChromeWindow` through the parent walk, including `XFillRectangle`, the `XCreateSimpleWindow` background fill, and `XCopyArea` from a child. The `BMessageRunner` is the `XNextEvent` caller and runs `dispatch_x_events`: `ConfigureNotify` on the parent, `ReparentNotify` installs `_XEventProc`, `LaunchEditor` (`data.l[0] == 0x0FEEDBAC`) calls `vstfx_launch_editor` before `effEditOpen`, and a non-null `eventProc` receives the event. `gui_event_loop` is not started. While a plugin thread is the reader, the runner does not call `XNextEvent` for that editor. If the host cannot tell, that editor uses the generic GUI. Plugin idle does not read the queue. LV2 container is `LV2_UI__X11UI` with that frame. VST3 `attached` uses it. `effEditOpen` passes `Display*` as `value` and `Window` as `ptr`. Generic GUI when instantiate fails or the plugin forces override-redirect and the editor cannot be used. A successful open that creates a child shows that editor. `libsuil` is linked. `libytk` is not on the editor's link line. The PR records whether a plugin UI required a SUIL wrapper to dlopen GTK. The editor window the registry owns is a `BWindow`, not a `WindowProxy` subclass. Pin dialog and scan dialog work. `plugin_scan_dialog` calls `PluginManager::refresh(false)`. The processor menu items from `ProcessorMenu` are bound.
- **Does not:** vendor a VST2 SDK, add a CLAP host the 9.11 engine does not have, change `XReparentWindow` or `fit_on_screen`, start `gui_event_loop`'s `XNextEvent`, or move Ardour's own windows onto the shim. Treating a child `XCreateWindow` as an embed failure is not this PR. Two `XNextEvent` callers on the one `Display` are not this PR.

### PR 20. Edit commands

- **Files:** the edit-menu half of `editor_ops.cc` (undo/redo, selection undo, cut/copy/paste, section edit, select, delete, crop, split, separate, consolidate, align, fade, analyze, edit point, snap and grid, mouse mode).
- **Depends on:** PR 6, PR 11, PR 12.
- **Does:** Each action is a function on the command table. Undo and redo call the `Session` history. Selection undo uses the native selection memento. Fade and automation actions call the PR 11 objects. This PR does not build the menu bar. It lands the handlers the menu check will bind.

### PR 21. Region commands

- **Files:** the region-menu half of `editor_ops.cc` (insert, play, tag, group, loop, rename, loudness, spectrum, edit, layering, MIDI, gain, position, markers, trim, ranges, fades, duplicate, export, bounce, remove).
- **Depends on:** PR 6, PR 11, PR 16.
- **Does:** Handlers for `RegionMenu` and `PopupRegionMenu`. Dialogs opened here are the windows from PR 16 and PR 17. Gain and fades call the automation objects from PR 11.

### PR 22. Track commands

- **Files:** the track-menu half of `editor_ops.cc` (add, find strip, duplicate, rec/solo/mute, playlists, insert/remove time, remove gaps, height, active, remove).
- **Depends on:** PR 6, PR 7.
- **Does:** Handlers for `TrackMenu`. Route dialogs they open are PR 15.

### PR 23. View commands

- **Files:** the view-menu half of `editor_ops.cc` that is a command rather than a window: layer display, zoom, zoom focus, scroll, saved views, ruler visibility, clock visibility, marker lines.
- **Depends on:** PR 6.
- **Does:** View state on `ArrangeView`. Windows the View menu opens (summary, group tabs, lists, monitor, foldback, VCA, video monitor) are the PRs that own those files. This PR binds the commands that do not need those windows yet, and leaves a named handler for each item those PRs complete.

### PR 24. Marker, range, and location commands

- **Files:** the marker, range, cue, and location half of `editor_ops.cc`.
- **Depends on:** PR 5, PR 6.
- **Does:** `Locations` add, remove, and range edits. Transport menu Move Playhead, Move Active Mark, Markers, and Cues have handlers. Loop and punch ranges are locations.

### PR 25. Editor lists

- **Files:** region list, route list, and source list.
- **Depends on:** PR 6, PR 21.
- **Does:** The editor-list views the View menu toggles. Edits in the region list call the same region commands as PR 21.

### PR 26. Editor summary

- **Files:** native `editor_summary.cc` (1,058).
- **Depends on:** PR 6.
- **Does:** The summary strip. Scroll and zoom it drives are the arrange view state.

### PR 27. Group tabs

- **Files:** native `group_tabs.cc` (986) for the editor, mixer, and recorder.
- **Depends on:** PR 6, PR 7.
- **Does:** Route-group tabs. Group edits call the route-group API. The route-group dialog is PR 15.

### PR 28. Monitor section

- **Files:** native `monitor_section.cc` (1,372).
- **Depends on:** PR 7.
- **Does:** The monitor section the View menu shows. It talks to the monitor routes the engine already has.

### PR 29. Foldback strip

- **Files:** native `foldback_strip.cc` (1,139).
- **Depends on:** PR 7.
- **Does:** The foldback strip. Gains and sends use the same controllable and processor calls as the mixer.

### PR 30. VCA masters

- **Files:** native `vca_master_strip.cc` (631).
- **Depends on:** PR 7.
- **Does:** The VCA pane. Assignments use the existing VCA API on the session.

### PR 31. Preferences, key editor, colors

- **Files:** preferences window covering every page named in the checklist, key editor, color dialog, the `.colors` parser, the reimplemented UI-config file.
- **Depends on:** PR 3, PR 4.
- **Does:** `RCConfiguration` and `SessionConfiguration` rows use those accessors. UI-only rows read and write `user_config_directory()/ui_config` and `default_ui_config` through `PBD::XMLNode`. The 13 `.colors` files are parsed as name-to-RGB maps, and the chosen theme is stored in the same keys `load_color_theme` uses. The key editor reads and writes the `*.keys` files, suffix `.keys`, path as in `ArdourKeyboard::setup_keybindings`. The Control Surfaces page calls `activate`, `deactivate`, and protocol setters / `set_state` / `get_state`. It never calls `get_gui()`. It does not include `ui_config.h`, `bindings.h`, or `window_proxy.h`.
- **Not done:** the surface `.so` files still contain their GTK GUI objects until PR 32. This page does not parent them.

### PR 32. Surface-module rebuild

- **Files:** `libs/surfaces/*/wscript` and the translation units that still include the toolkit, in the Ardour 9.11 tree, then a prefix reinstall of `prefix/lib/ardour9/surfaces/*.so`. Not `src/haiku-upstream` and not `src/linux-upstream`.
- **Depends on:** PR 31.
- **Does:** Drop `libgtkmm2ext`, `libytkmm`, `libcanvas`, and `libwidgets` from every wscript that installs a `.so` PR 38 will `ldd`. That set today is cc121, console1, faderport, faderport2, faderport8, faderport16, generic_midi, launch_control_xl, mcp, osc, ssl_uf8, and us2400. `generic_midi` also stops compiling `gmcp_gui.cc`. `launch_control_xl/wscript` loses `libcanvas` and `libytkmm` even though it never named `libgtkmm2ext`. Remove toolkit includes from the units that remain: `console1/c1_panel.cc`, `console1/c1_plugin_control_assignment.cc`, `console1.h`, `faderport8/actions.cc`, `faderport8/callbacks.cc` (also built into faderport16 and faderport2), `us2400/surface.cc`, `launch_control_xl.cc`, and any sibling the same `ldd` still flags. Protocols stay. GUI objects and their headers do not. `get_gui()` remains the base that returns 0. `tear_down_gui()` stays and does not destroy a GTK window. After this PR, `discover_control_protocols` during `ARDOUR::init` can map these modules without pulling ytk, and `set_state` can restore one. `ldd` of every `surfaces/*.so` is part of the review. Until this PR lands, a ytk-free dev process keeps those `.so` files off the protocol search path before init. An empty `control_protocol_state` is not that switch.
- **This is a bounded surface-GUI removal.** It is not a protocol rewrite, and it is not optional at cutover.

### PR 33. Video

- **Files:** `video_timeline.cc`, `editor_videotimeline.cc`, `add_video_dialog.cc`, `export_video_dialog.cc`, `transcode_video_dialog.cc`, `transcode_ffmpeg.cc`, `video_server_dialog.cc`, `video_monitor.cc`, `ardour_ui_video.cc`, `utils_videotl.cc`, `video_image_frame.cc`.
- **Depends on:** PR 6, PR 14.
- **Does:** The video checklist, 5,083 lines across the ten files plus `transcode_ffmpeg.cc` at 634, total 5,717. Talks to the existing video server. Does not replace it. Open Video, Close Video, and Export Video have windows.

### PR 34. Lua

- **Files:** Lua window, Lua dialog, script manager, the script-host glue that `luainstance.cc` provides so `script-1` through `script-9` run.
- **Depends on:** PR 2, PR 4.
- **Does:** The Lua checklist. Scripts under `share/scripts/` run as they do now, user-invoked, in-process.

### PR 35. Cue editor

- **Files:** native `cue_editor.cc` (2,126).
- **Depends on:** PR 6, PR 12.
- **Does:** The cue editing context. Notes go through `NoteDiffCommand` on the `Session`. It is a window of its own. `trigger_page.cc`, `cuebox_ui.cc`, and `slot_properties_box.cc` are PR 36 and open this window. They do not absorb it.

### PR 36. Remaining windows

- **Files:** recorder, trigger page, cue box, slot properties, meter bridge, meter strip, location editor, port matrix, bundle manager, MIDI tracer, log window, RTA, big clock, big transport, library download, DSP stats, pitch color.
- **Depends on:** PR 5, PR 7, PR 19, PR 35.
- **Does:** Every Window-menu surface that is not already a window in an earlier PR. The port matrix is a `BView` grid. Recorder and trigger attach and detach through the registry. The log window subclasses `PBD::Receiver`. `receive()` appends to a `BView` with the timestamp, prefix, message, and scroll behavior of `Gtkmm2ext::UI::show_errors`, `toggle_errors`, and `display_message`. It does not call `Gtkmm2ext::UI::instance()`. Cue slots open the PR 35 editor.

### PR 37. Menu completion

- **Files:** the menu table. No new edit, region, track, view, or marker behavior.
- **Depends on:** PR 11 through PR 36.
- **Does:** Walk `ardour.menus.in` for this Linux, non-Mixbus, non-Apple build. Every compiled-in item and every context popup item is a `BMenuItem` whose handler already landed in PR 20 through PR 24 or in a dialog PR. The debug unbound-action count is zero. Help items open the same destinations the GTK items open. Submenus named in the checklist exist: Session's Export, Monitor, Metadata, Cleanup; Transport's Play, Move Playhead, Move Active Mark, Markers, Cues; Edit's Select, Separate, Consolidate, Align, Fade, Analyze, edit point, marker click, Grid, Tempo, Lua scripts; Region's Edit, Layering, MIDI, Gain, Position, Markers, Trim, Ranges, Fades, Duplicate; Track's playlists and height; View's clocks, rulers, zoom, zoom focus, scroll, video monitor, saved views; Window's editor, mixer, recorder, trigger, and preferences attach menus; Processor, ruler, shuttle, region list, marker show, range show. `Popup` attributes are wired as `BPopUpMenu`s. The 71 `<menu>` tags and the 654 `<menuitem>` tags are the list this PR checks.
- **This PR is a zero-unbound-action check.** It is not the place the rest of the editor appears. It is not optional, and it is not folded into "we have a Session menu with New and Quit."

### PR 38. Cutover

- **Files:** `/tmp/run-ardour.sh` or its documented successor, and the review note. No engine changes beyond the setter and the surface wscripts already landed.
- **Depends on:** PR 32, PR 37, and a ticked checklist.
- **Does:** Default `ARDOUR_UI` becomes `beapi`. `ldd` on the native binary and on every `prefix/lib/ardour9/surfaces/*.so` has no ytk, ydk, gtkmm2ext, canvas, or widgets. `libsuil` may appear on the main binary. The GTK binary is still on disk and `ARDOUR_UI=gtk` still starts it. The PR description states that the program is done only because the checklist is true, and points at the checklist.

After PR 38 the definition of done is the checklist. If a box is unticked, PR 38 does not land.

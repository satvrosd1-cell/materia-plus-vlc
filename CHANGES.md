# Changes

## 1.0.1 (2026-12-16)

### Installer
- Fixed the VLC version check, which rejected every VLC 3.0 because Windows reports
  the version as "3,0,24,0"
- No longer runs the VLC-Waveform setup, and turns VLC-Waveform off if it is already
  enabled (it draws over the video picture)

## 1.0.0 (2026-12-16)

Modified versions of the Materia skin and of VLC 3.0's skins2 module, by Materia+ contributors.

### Skin (from Materia, PapirusDevelopmentTeam/materia-vlc)
- Renamed to Materia+; replaced the VLC cone fallback art with a neutral play icon
- Removed the separate maximized window; maximize/restore use the native window state
- Added back/forward 10 s buttons (new artwork)
- Bottom bar: transport buttons on the left, then the time bar, then previous/next,
  playlist, fullscreen, volume % and mute on the right
- File name centred in the top bar
- Vertical volume popup on hover (main and fullscreen controllers)
- Resize edges and corner grip; magenta/corner pixel fixes for native rounded corners
- Time-slider artwork resized to match the slider length

### Engine (VLC skins2, `modules/gui/skins2`)
Every changed file carries a dated notice; the full diff is `engine/patches/skins2-materia-plus.diff`.
- Win32: native frame (WM_NCCALCSIZE/WM_NCHITTEST) for Snap, snap layouts, sizing
  borders, min/max animations, own taskbar button, Alt+F4; geometry kept in sync
  with the OS (`win32_factory`, `win32_window`, `top_window`, `window_manager`)
- Win32: maximize to the monitor work area; Windows 11 rounded corners (DWM)
- Win32: bring Qt dialogs opened from the skin to the front
- Drag-to-restore from maximized (`ctrl_move`)
- Smooth playhead between position events (`vlcproc`, `vars/time`)
- Static text is click-through (`ctrl_text`)
- New actions `vlc.seek(N)`, `vlc.hotkey(name)`, `user.X.set/unset/toggle()` and
  `user.*` boolean variables (`interpreter`, `cmd_input`)
- Image `hover` and `onclick` attributes (`ctrl_image`, `builder`, `skin_parser`)
- Window `showif`/`attachto`/`attachx`/`attachy`: attached, non-activating popups
  (`top_window`, `win32_window`, `builder`); the fullscreen controller stays visible
  while one is open (`fsc_window`)
- Built out of the VLC tree with a minimal static FreeType (`build.sh`, `config.h`, `compat.c`)

# Materia+ skin for VLC (Windows)

A modernised version of the [Materia VLC skin](https://github.com/PapirusDevelopmentTeam/materia-vlc)
by Alexey Varfolomeev, together with a patched build of VLC 3.0's skins2 skin
engine that makes skinned VLC behave like a normal Windows 11 window.

> **Not affiliated with or endorsed by VideoLAN.** VLC and the VLC cone are
> trademarks of VideoLAN. This project only provides a skin and a modified
> build of one VLC plugin; it does not include or redistribute VLC itself.

## Features

**Skin**
- Back/forward 10 seconds, play/pause, previous/next, playlist, fullscreen
- File name centred in the title bar
- Vertical volume slider that appears over the video on hover, with a volume % readout
- Same controls in the fullscreen controller
- Resizable from every edge and corner

**Engine (patched skins2)**
- Native Windows frame: Snap (drag to the top or sides), Windows 11 snap layouts
  on the maximize button, sizing borders, minimize/maximize animations,
  taskbar button, Alt+F4
- Rounded corners and the native shadow on Windows 11
- Smooth playhead between VLC's position updates
- VLC's Qt dialogs (Open, Preferences, Messages...) open in front of the player
- New skin features: `vlc.seek(±N)`, `vlc.hotkey(name)`, `user.*` variables,
  hover/onclick on images, attached popup windows (`showif`, `attachto`)

## Install

Requirements: Windows 10/11 and **VLC 3.0.x 64-bit** from videolan.org.

1. Download `MateriaPlus-VLC-<version>.zip` from the Releases page and extract it.
2. Double-click **Install.cmd** and accept the admin prompt.

The installer:
- backs up VLC's original engine (`plugins\gui\libskins2_plugin.dll.orig`)
  and your `vlcrc` (`vlcrc.materia-backup-<date>`)
- installs the patched engine and the skin
- sets: skinned interface, Direct3D 11 output, D3D11 hardware decoding,
  RTX Video Super Resolution (NVIDIA RTX GPUs only), no video title overlay,
  and "High performance" GPU for VLC in Windows graphics settings.

Uninstall: double-click **Uninstall.cmd**. It restores the original engine and every
setting it changed.

### Optional add-ons (not included)

These third-party projects work well with Materia+. Get them from their authors:
- [vlc-win10smtc](https://github.com/spmn/vlc-win10smtc) - Windows media overlay / media keys
- [vlc-pause-click](https://github.com/nurupo/vlc-pause-click-plugin) - click the video to pause
- [vlc-waveform](https://github.com/ChrizzElabs/vlc-waveform) - audio waveform seek bar
- [vlc-auto-dir-enqueue-prev-next](https://github.com/eltoro0815/vlc-auto-dir-enqueue-prev-next) - previous/next file in the same folder
- [vlc-super-skipper](https://github.com/Trevelopment/vlc-super-skipper) - skip intros/outros
- more in the [awesome-vlc](https://github.com/mfkl/awesome-vlc) list

If you place their files in an `addons` folder next to `Install.cmd`
(`addons\smtc\libwin10smtc_plugin.dll`, `addons\pauseclick\libpause_click_plugin.dll`,
`addons\autodir\auto_dir_enqueue.lua`, `addons\skipper\lua\...`), the installer
installs and enables them too.

## Build from source

The release DLL is built from exactly the sources in this repository.

1. Install [MSYS2](https://www.msys2.org) and, in the **MINGW64** shell:
   `pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-zlib make tar xz`
2. Install VLC 3.0.x 64-bit (used only to generate the `libvlccore` import library).
3. Run `engine/build.sh`. It builds a minimal static FreeType from
   `engine/third_party/freetype-2.15.0.tar.xz`, then `engine/libskins2_plugin.dll`.
4. Pack the skin: `skin/MateriaPlus/` as a gzip tar with the folder at the root,
   saved as `MateriaPlus.vlt` (or export it with the VLC Skin Editor).

`engine/patches/skins2-materia-plus.diff` lists every change made to VLC's
original skins2 sources (VLC 3.0.x, `modules/gui/skins2`).

## Licence

GPL-3.0-or-later, see [LICENSE](LICENSE).

- The Materia skin is GPL-3.0 (Alexey Varfolomeev).
- skins2 is part of VLC and is GPL-2.0-or-later (© the VideoLAN team and
  contributors); the modified version here is distributed under GPL-3.0-or-later.
- VLC headers in `engine/include` are LGPL-2.1-or-later.
- Fonts, FreeType and zlib keep their own licences: see
  [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) and the `licenses` folder.

All changes are listed in [CHANGES.md](CHANGES.md).

# KiriView

KiriView is a desktop image viewer built with KDE Kirigami.

## Features

- Supports common image formats through Qt and KDE image plugins.
- Adds dedicated support for APNG, RAW images, AVIF images with alpha channels, and HEIF images using non-HEVC codecs, including HEIF sequences, where Qt/KDE support is limited.
- Opens comic book archives: `.cbz`, `.cbr`, `.cb7`, `.cbt`.
- Preloads adjacent images for faster previous/next navigation, while respecting the system Power Saver mode.

## Limitations

KiriView relies on archive libraries instead of implementing archive parsers itself. ZIP is handled through the Rust `zip` crate, and 7Z, TAR, and RAR through libarchive, so archive compatibility, encryption support, and error handling follow those libraries.

As of May 2026, libarchive 3.8.5 in the current Flatpak SDK does not support RAR4 solid archives.

## Known Issues

On some Plasma Wayland systems with KWin 6.4 or 6.5, rapidly opening or closing the toolbar application menu can crash KWin. KDE tracks the related compositor crash as [Bug 506916](https://bugs.kde.org/show_bug.cgi?id=506916), fixed in KWin 6.6.1. If you encounter this, update Plasma/KWin to 6.6.1 or newer.

In the Flatpak build, Move to Trash can fail with "Could not delete the selected file." on hosts that run xdg-desktop-portal 1.22.0 or 1.22.1. These versions reject trash directories that do not have mode `0700`. xdg-desktop-portal 1.22.2 [fixes this](https://github.com/flatpak/xdg-desktop-portal/pull/2088). If you cannot update, set the trash directory and its `files` and `info` subdirectories to mode `0700`. The trash directory is `~/.local/share/Trash` for files on the home filesystem, and usually `.Trash-<uid>` at the mount point for files on other filesystems.

## Development Build

KiriView can be built and installed locally as a Flatpak development build. This is not a stable release build.

```sh
just install
flatpak run org.hnjae.kiriview
```

See [Flatpak Development Builds](docs/flatpak.md) for manual build steps, removal instructions, and packaging notes.

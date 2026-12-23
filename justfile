#!/usr/bin/env -S just --justfile

set unstable
set fallback := false
set lazy

_:
    @just --list

alias fmt := format

[group('ci')]
format:
    devenv shell -- treefmt

[group('ci')]
format-check:
    devenv shell -- treefmt --ci

[group('ci')]
lint:
    devenv shell -- prek validate-config prek.toml
    devenv shell -- devenv tasks run ci:lint
    devenv shell -- prek run --all-files --hook-stage manual

[group('ci')]
test:
    devenv shell -- devenv tasks run ci:test

alias check := ci

[group('ci')]
ci:
    devenv shell -- devenv tasks run --mode=single ci

refresh-fc-cache:
    flatpak run --user --command=fc-cache org.hnjae.kiriview -rv /run/host/fonts

[group('build')]
run:
    #!/bin/sh
    set -eu

    runtime_dir="${XDG_RUNTIME_DIR:-/run/user/$(id -u)}"

    set -- \
        --socket=wayland \
        --socket=pulseaudio \
        --device=dri \
        --talk-name=org.freedesktop.portal.Desktop \
        --talk-name=org.kde.KIOFuse \
        --talk-name=org.kde.kpasswdserver6 \
        --filesystem=home \
        --filesystem=/media \
        --filesystem=/mnt \
        --filesystem=/run/media \
        --nofilesystem=/run/user \
        --filesystem=xdg-run/pipewire-0 \
        --filesystem=xdg-run/gvfs \
        --env=LIBHEIF_PLUGIN_PATH=/app/lib/libheif \
        --env=QSG_RHI_BACKEND="${QSG_RHI_BACKEND:-vulkan}" \
        --env=WAYLAND_DISPLAY="${WAYLAND_DISPLAY:-wayland-0}" \
        --env=QT_QPA_PLATFORM=wayland \
        --env=QT_LOGGING_RULES="${QT_LOGGING_RULES:-org.hnjae.kiriview.input.debug=true;org.hnjae.kiriview.predecode.debug=true;org.hnjae.kiriview.decode.debug=true}"

    if [ -d "$runtime_dir/doc" ]; then
        set -- "$@" --bind-mount="$runtime_dir/doc=$runtime_dir/doc"
    fi

    for kio_fuse_path in "$runtime_dir"/kio-fuse-*; do
        [ -d "$kio_fuse_path" ] || continue
        set -- "$@" "--filesystem=xdg-run/$(basename "$kio_fuse_path")"
    done

    flatpak build \
        "$@" \
        app/build-dir \
        kiriview

# flatpak-builder 1.4.12 and older unmount rofiles-fuse with `fusermount`, which
# FUSE 3-only hosts lack, so the second uncached module fails to mount. Remove
# --disable-rofiles-fuse from the recipes below and docs/flatpak.md once the
# packaged flatpak-builder has the fix for
# https://github.com/flatpak/flatpak-builder/issues/486.

[group('build')]
install:
    flatpak-builder \
        --disable-rofiles-fuse \
        --install \
        --user \
        --disable-tests \
        --install-deps-from=flathub \
        --default-branch main \
        --delete-build-dirs \
        --force-clean app/build-dir \
        app/org.hnjae.kiriview.json

[group('build')]
build:
    flatpak-builder \
        --disable-rofiles-fuse \
        --disable-tests \
        --install-deps-from=flathub \
        --delete-build-dirs \
        --force-clean app/build-dir \
        app/org.hnjae.kiriview.json

[group('build')]
build-flatpak-with-test:
    #!/bin/sh
    set -eu

    flatpak-builder \
        --disable-rofiles-fuse \
        --install-deps-from=flathub \
        --delete-build-dirs \
        --force-clean app/build-dir \
        app/org.hnjae.kiriview.json

    flatpak build --runtime --readonly app/build-dir sh -euc '
        plugin=/app/lib/plugins/kf6/kio/smb.so
        test -f "$plugin"
        dependencies=$(LC_ALL=C ldd "$plugin" 2>&1)
        printf "%s\n" "$dependencies"
        ! printf "%s\n" "$dependencies" | grep -F "not found"
    '

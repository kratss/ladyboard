#!/usr/bin/env bash

# Packages an installed Ladybird build as an AppImage. The upstream variant advertises a zsync update file.
#
# Usage: package-appimage.sh BUILD_DIRECTORY VERSION ARCHITECTURE OUTPUT_DIRECTORY [--vim-navigation]
# BUILD_DIRECTORY is a configured and built Linux build, and ARCHITECTURE is x86_64 or arm64.

set -euo pipefail

if [ "$#" -lt 4 ] || [ "$#" -gt 5 ] || { [ "$#" -eq 5 ] && [ "$5" != --vim-navigation ]; }; then
    echo "Usage: $0 BUILD_DIRECTORY VERSION ARCHITECTURE OUTPUT_DIRECTORY [--vim-navigation]" >&2
    exit 1
fi

vim_navigation=${5-}
version=$2
case "$3" in
    x86_64) architecture=x86_64 ;;
    arm64 | aarch64) architecture=aarch64 ;;
    *)
        echo "Unknown architecture: $3" >&2
        exit 1
        ;;
esac
build_directory=$(realpath "$1")
mkdir -p "$4"
output_directory=$(realpath "$4")

LINUXDEPLOY_URL=https://github.com/linuxdeploy/linuxdeploy/releases/download/1-alpha-20251107-1
APPIMAGETOOL_URL=https://github.com/AppImage/appimagetool/releases/download/1.9.1
RUNTIME_URL=https://github.com/AppImage/type2-runtime/releases/download/20251108

case "$architecture" in
    x86_64)
        LINUXDEPLOY_SHA256=c20cd71e3a4e3b80c3483cef793cda3f4e990aca14014d23c544ca3ce1270b4d
        APPIMAGETOOL_SHA256=ed4ce84f0d9caff66f50bcca6ff6f35aae54ce8135408b3fa33abfc3cb384eb0
        RUNTIME_SHA256=2fca8b443c92510f1483a883f60061ad09b46b978b2631c807cd873a47ec260d
        ;;
    aarch64)
        LINUXDEPLOY_SHA256=620095110d693282b8ebeb244a95b5e911cf8f65f76c88b4b47d16ae6346fcff
        APPIMAGETOOL_SHA256=f0837e7448a0c1e4e650a93bb3e85802546e60654ef287576f46c71c126a9158
        RUNTIME_SHA256=00cbdfcf917cc6c0ff6d3347d59e0ca1f7f45a6df1a428a0d6d8a78664d87444
        ;;
esac

name="ladybird-${version}-Linux-${architecture}.AppImage"
update_options=()
if [ -n "$vim_navigation" ]; then
    name="ladybird-vim-${version}-Linux-${architecture}.AppImage"
else
    update_options=(-u "zsync|https://download.ladybird.org/linux/latest/ladybird-Linux-${architecture}.AppImage.zsync")
fi

work_directory=$(mktemp -d)
trap 'rm -rf "$work_directory"' EXIT

fetch() {
    local url=$1 sha256=$2 file=$3
    curl --fail --location --silent --show-error --output "$work_directory/$file" "$url"
    echo "$sha256  $work_directory/$file" | sha256sum --check --quiet
    chmod +x "$work_directory/$file"
}

fetch "$LINUXDEPLOY_URL/linuxdeploy-$architecture.AppImage" "$LINUXDEPLOY_SHA256" linuxdeploy
fetch "$APPIMAGETOOL_URL/appimagetool-$architecture.AppImage" "$APPIMAGETOOL_SHA256" appimagetool
fetch "$RUNTIME_URL/runtime-$architecture" "$RUNTIME_SHA256" runtime

# The AppImage tools are AppImages themselves, which run without FUSE in a container.
export APPIMAGE_EXTRACT_AND_RUN=1

appdir="$work_directory/AppDir"
for component in ladybird_Runtime ladybird_Freedesktop; do
    cmake --install "$build_directory" --prefix "$appdir/usr" --component "$component" --strip
done
echo AppImage >"$appdir/usr/share/Lagom/package-format"

# Keep the installed runpaths working on systems that use lib64.
if [ -d "$appdir/usr/lib64" ] && [ ! -e "$appdir/usr/lib" ]; then
    mv "$appdir/usr/lib64" "$appdir/usr/lib"
    ln -s lib "$appdir/usr/lib64"
fi

desktop_file="$appdir/usr/share/applications/org.ladybird.Ladybird.desktop"
icon_file="$appdir/usr/share/icons/hicolor/scalable/apps/org.ladybird.Ladybird.svg"
if [ -n "$vim_navigation" ]; then
    vim_desktop_file="${desktop_file%.desktop}Vim.desktop"
    vim_icon_file="${icon_file%.svg}Vim.svg"
    sed -e 's/^Name=Ladybird$/Name=Ladybird Vim/' -e 's/^Icon=.*/Icon=org.ladybird.LadybirdVim/' "$desktop_file" >"$vim_desktop_file"
    mv "$icon_file" "$vim_icon_file"
    rm "$desktop_file"
    desktop_file=$vim_desktop_file
    icon_file=$vim_icon_file
fi

# A build that uses system Qt has no installed Qt plugins for linuxdeploy to discover.
if [ ! -d "$appdir/usr/Qt6/plugins/platforms" ]; then
    qt_plugins=$(qtpaths6 --plugin-dir)
    for plugin_type in iconengines imageformats platforminputcontexts platforms position \
        wayland-decoration-client wayland-graphics-integration-client wayland-shell-integration xcbglintegrations; do
        if [ -d "$qt_plugins/$plugin_type" ]; then
            mkdir -p "$appdir/usr/Qt6/plugins"
            cp -R "$qt_plugins/$plugin_type" "$appdir/usr/Qt6/plugins/"
        fi
    done
    printf '[Paths]\nPrefix = ..\nPlugins = Qt6/plugins\n' >"$appdir/usr/bin/qt.conf"
fi

plugin_options=()
while IFS= read -r -d '' plugin; do
    plugin_options+=(--deploy-deps-only "$plugin")
done < <(find "$appdir/usr/Qt6/plugins" -type f -name '*.so' -print0)

# CMake has already stripped Ladybird. Use the host patchelf for the host ELF layout.
NO_STRIP=1 PATCHELF="$(command -v patchelf)" "$work_directory/linuxdeploy" --appdir "$appdir" \
    --deploy-deps-only "$appdir/usr/lib" --deploy-deps-only "$appdir/usr/libexec" \
    --executable "$appdir/usr/bin/Ladybird" \
    --desktop-file "$desktop_file" --icon-file "$icon_file" "${plugin_options[@]}"

# linuxdeploy gives every library the runpath of one in usr/lib, which the plugins in directories below it do not share.
while IFS= read -r library; do
    if patchelf --print-rpath "$library" >/dev/null 2>&1; then
        patchelf --set-rpath "\$ORIGIN:\$ORIGIN/$(realpath --relative-to="$(dirname "$library")" "$appdir/usr/lib")" "$library"
    fi
done < <(find "$appdir/usr/lib" "$appdir/usr/Qt6/plugins" -mindepth 2 -type f -name '*.so*')

if [ -n "$vim_navigation" ]; then
    install -m755 "$(dirname "$0")/appimage-vim-apprun.sh" "$appdir/AppRun"
else
    ln -sf usr/bin/Ladybird "$appdir/AppRun"
fi

ARCH="$architecture" "$work_directory/appimagetool" --no-appstream --runtime-file "$work_directory/runtime" \
    "${update_options[@]}" "$appdir" "$output_directory/$name"

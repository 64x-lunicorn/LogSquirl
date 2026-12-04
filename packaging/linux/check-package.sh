#!/bin/bash
# Checks a deb or rpm package in a plain container of the distribution it is
# built for (CI Build, .github/actions/docker-package) (#226):
#
# 1. It ships only what the application needs at runtime: no static
#    libraries, headers (except the Plugin SDK header), CMake or pkg-config
#    files. It does ship the command line tool beside the application (#430),
#    and the file types LogSquirl opens: the MIME package, the document icon
#    in the hicolor theme and the scripts that refresh their caches after an
#    install and an uninstall (#717).
# 2. It brings the Qt it was built against ($QT_VERSION) along (#1034): the
#    executables in /usr/lib/logsquirl with the Qt libraries, Qt's plugins
#    (only the xcb platform, no VNC, #514) and a qt.conf, /usr/bin/logsquirl and
#    /usr/bin/logsquirl_grep symlinks to them, and no qt.conf in /usr/bin. It
#    declares no Qt package of the distribution.
# 3. The package manager installs it, with the system libraries it declares,
#    whatever Qt the distribution has; the command line tool then runs, and the
#    application loads its bundled xcb platform plugin (it has no display to
#    connect to, so it stops there).
#
# Usage: QT_VERSION=6.12.1 check-package.sh <package.deb|package.rpm>
set -euo pipefail

package=${1:?usage: QT_VERSION=<version> $0 <package.deb|package.rpm>}
: "${QT_VERSION:?QT_VERSION must name the Qt version the package was built against}"

fail() {
    echo "::error::$(basename "$package"): $*"
    exit 1
}

case $package in
    *.deb)
        kind=deb
        files=$(dpkg-deb --fsys-tarfile "$package" | tar -t | sed 's|^\./|/|')
        requires=$(dpkg-deb --field "$package" Depends | tr ',' '\n' | sed 's/^ *//')
        ;;
    *.rpm)
        kind=rpm
        files=$(rpm -qlp "$package")
        requires=$(rpm -qpR "$package")
        ;;
    *) fail "not a .deb or .rpm package" ;;
esac

echo "Files:"
echo "$files"
echo "Declared dependencies:"
echo "$requires"

# 1. Contents
unwanted=$(echo "$files" | grep -E '\.(a|la|pc)$|/include/|/lib(64)?/cmake/|/lib(64)?/pkgconfig/' \
    | grep -Ev '^/usr/include/?$|^/usr/include/logsquirl/?$|^/usr/include/logsquirl/logsquirl_plugin_api\.h$' || true)
if [ -n "$unwanted" ]; then
    fail "ships build-time files of its dependencies: $(echo "$unwanted" | tr '\n' ' ')"
fi
# The command line tool ships beside the application (#430).
for file in /usr/bin/logsquirl /usr/bin/logsquirl_grep /usr/lib/logsquirl/logsquirl \
    /usr/lib/logsquirl/logsquirl_grep /usr/lib/logsquirl/qt.conf /usr/lib/logsquirl/lib/libQt6Core.so.6 \
    /usr/lib/logsquirl/lib/libQt6Widgets.so.6 /usr/lib/logsquirl/qtplugins/platforms/libqxcb.so; do
    echo "$files" | grep -qx "$file" || fail "does not ship $file"
done
echo "$files" | grep -qx "/usr/lib/logsquirl/lib/libQt6Core.so.$QT_VERSION" \
    || fail "does not bring Qt $QT_VERSION along (no /usr/lib/logsquirl/lib/libQt6Core.so.$QT_VERSION)"
echo "$files" | grep -qx '/usr/bin/qt.conf' && fail "ships /usr/bin/qt.conf, which every Qt application in /usr/bin would read"
# Only the xcb platform plugin: above all no VNC (#514).
platforms=$(echo "$files" | grep '^/usr/lib/logsquirl/qtplugins/platforms/.' | grep -Ev '/libqxcb\.so$|/libqwayland[^/]*\.so$' || true)
[ -z "$platforms" ] || fail "ships platform plugins LogSquirl does not use (#514): $(echo "$platforms" | tr '\n' ' ')"

# The file types (#717, cmake/FileTypes.cmake)
for file in /usr/share/applications/logsquirl.desktop /usr/share/mime/packages/logsquirl.xml \
    /usr/share/icons/hicolor/scalable/mimetypes/logsquirl-document.svg; do
    echo "$files" | grep -qx "$file" || fail "does not ship $file"
done
for size in 16 32 48 64 128 256 512; do
    file=/usr/share/icons/hicolor/${size}x${size}/mimetypes/logsquirl-document.png
    echo "$files" | grep -qx "$file" || fail "does not ship $file"
done
case $kind in
    deb)
        desktop=$(dpkg-deb --fsys-tarfile "$package" | tar -xO ./usr/share/applications/logsquirl.desktop)
        scripts=$(dpkg-deb --info "$package" postinst; dpkg-deb --info "$package" postrm) \
            || fail "has no postinst or postrm"
        ;;
    rpm)
        desktop=""
        scripts=$(rpm -qp --scripts "$package")
        ;;
esac
if [ -n "$desktop" ]; then
    echo "$desktop" | grep -q '^MimeType=.*application/x-logcat;' \
        || fail "its desktop entry does not open application/x-logcat"
fi
[ "$(echo "$scripts" | grep -c 'update-mime-database /usr/share/mime')" -ge 2 ] \
    || fail "does not refresh the MIME database after an install and an uninstall"

# 2. No Qt of the distribution
qt_requires=$(echo "$requires" | grep -Ei 'qt6|libqt' || true)
[ -z "$qt_requires" ] || fail "declares a Qt dependency although it brings Qt along: $(echo "$qt_requires" | tr '\n' ' ')"

# 3. Install and start
log=$(mktemp)
case $kind in
    deb)
        apt-get update -qq
        install_package() { DEBIAN_FRONTEND=noninteractive apt-get install -y "$package"; }
        ;;
    rpm)
        install_package() { dnf install -y "$package"; }
        ;;
esac
if ! install_package > "$log" 2>&1; then
    cat "$log"
    fail "does not install"
fi
tail -n 20 "$log"

[ "$(readlink -f /usr/bin/logsquirl)" = /usr/lib/logsquirl/logsquirl ] \
    || fail "/usr/bin/logsquirl does not lead to /usr/lib/logsquirl/logsquirl"
/usr/bin/logsquirl_grep --version || fail "the command line tool does not run"

# Without a display the application stops at its platform plugin. The xcb
# plugin says it could not connect to the display only once Qt found it
# through qt.conf and loaded it with the libraries it links.
start_log=$(QT_QPA_PLATFORM=xcb DISPLAY= timeout 60 /usr/bin/logsquirl --version 2>&1 || true)
echo "$start_log"
echo "$start_log" | grep -q 'could not connect to display' \
    || fail "the application does not load its bundled xcb platform plugin"
echo "Installs and loads the Qt it brings along."

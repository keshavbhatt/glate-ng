<p align="center"><img src="dist/screenshots/banner.png" alt="Glate, a desktop translator that works online and offline"></p>

# Glate: translator for Linux, online and offline, with text to speech

Glate is a translator for the Linux desktop. Translate text between more than 100 languages online,
or in nearly 60 languages offline, on your own computer and without internet. Hear the text and its
translation read aloud, save the speech as an audio file, and translate the text you select in any
app with a keyboard shortcut.

<p align="center">
  <a href="https://snapcraft.io/glate"><img src="dist/screenshots/badges/snap-store.png" alt="Get it from the Snap Store" height="56"></a>
  <a href="https://flathub.org/apps/com.ktechpit.glate"><img src="dist/screenshots/badges/flathub.png" alt="Get it on Flathub" height="56"></a>
  <a href="https://github.com/keshavbhatt/glate-ng/releases/latest"><img src="dist/screenshots/badges/appimage.png" alt="Download as an AppImage" height="56"></a>
  <a href="https://aur.archlinux.org/packages/glate"><img src="dist/screenshots/badges/aur.png" alt="Get it from the AUR" height="56"></a>
</p>

<!-- screenshots:lead:begin -->
![Translate between 100+ languages](dist/screenshots/store/01-translate.png)

<p align="center">The text and its translation side by side: online in more than 100 languages, with the language detected for you.</p>
<!-- screenshots:lead:end -->

## Install

### Snap Store

On any Linux distribution with [snap](https://snapcraft.io/docs/installing-snapd):

```sh
sudo snap install glate
```

To try the newest build before it is released:

```sh
sudo snap install glate --edge     # or, when already installed:
sudo snap refresh glate --edge
```

### Flathub

```sh
flatpak install flathub com.ktechpit.glate
```

### AppImage

One file for any recent 64-bit Linux desktop. Download `glate-<version>-x86_64.AppImage` from the
[latest release](https://github.com/keshavbhatt/glate-ng/releases/latest), then:

```sh
chmod +x glate-*-x86_64.AppImage
./glate-*-x86_64.AppImage
```

### Arch Linux (AUR)

```sh
yay -S glate      # or another AUR helper
```

## Features

- **Online translator** for more than 100 languages, up to 5,000 characters at a time, with
  language detection.
- **Offline translator** for nearly 60 languages: download a language once and translate without
  internet. The text stays on your computer.
- **Line by line** view that sets each line beside its translation, for checking a text or
  learning a language.
- **Text to speech:** hear the text, its translation or the part you select, and choose the voice.
- **Speech to a file:** save what is read aloud as MP3, WAV, FLAC or M4A.
- **Quick Translate:** select text in any app and press a shortcut to translate it.
- **History** with search, to open or remove earlier translations.
- **Share** a translation by email or as a link, or save it as a text file.
- **On your desktop:** a tray icon, a light and a dark look that can follow the system, and an
  interface in English, German, French, Italian and Brazilian Portuguese.

<!-- screenshots:begin -->
| | |
|---|---|
| ![Translate without internet](dist/screenshots/store/02-offline.png)<br>Offline translation runs on your own computer, in nearly 60 languages, and says so under the result. | ![Check it line by line](dist/screenshots/store/03-line-by-line.png)<br>Line by line: each line next to its translation, to copy or hear on its own, useful for checking a text or learning a language. |
| ![Only the languages you need](dist/screenshots/store/04-languages.png)<br>Offline languages: download the ones you need, see their size and remove them again. | ![Every translation, kept](dist/screenshots/store/05-history.png)<br>The translation history, with search: open an earlier translation again, or remove it. |
| ![Share it, or save it as audio](dist/screenshots/store/06-share.png)<br>Share a translation by email or as a link, or save it as a text file or as speech in an MP3, WAV, FLAC or M4A file. | ![Set up your way](dist/screenshots/store/07-settings.png)<br>Settings: offline translation, a reading voice for every language, the keys of Quick Translate and the light or dark look. |
<!-- screenshots:end -->

## Offline translation

Glate translates offline with the translation models of Mozilla's Firefox. None ship with the app:
turn on "Translate offline" in Settings, press "Manage..." and download the languages you need.

- Each language covers both directions to and from English, in 40 to 100 MB. Pairs without
  English, such as German to French, go through English and need both languages.
- The models come from this repository's
  [`models` release](https://github.com/keshavbhatt/glate-ng/releases/tag/models), unchanged from
  Mozilla, and every file is checked before it is used.
- Reading aloud needs the internet, in offline mode too.

## Quick Translate

Select text in any app and press Ctrl+Shift+Space; the keys can be changed in Settings. On Wayland
the desktop owns such shortcuts and may ask once to allow it (KDE Plasma, GNOME 48 and later,
Hyprland). On a desktop without that service, add a shortcut in its own settings that runs
`glate --quick-translate`.

## Help

- An older [video tour](https://www.youtube.com/watch?v=FxTDqcIgk7g) of Glate.
- [What changed](https://github.com/keshavbhatt/glate-ng/releases) in each version.
- Found a bug or miss something? [Open an issue](https://github.com/keshavbhatt/glate-ng/issues),
  or use "Report a problem" in About, which fills in the system details.

## Build from source

Glate needs Qt 6.10 or later (Core, Gui, Widgets, Network, Multimedia, LinguistTools),
CMake 3.25, a C++20 compiler, git, and on Linux X11/xcb and PCRE2 development files. The first
configure fetches Mozilla's translation engine and the CLD2 language detector into `third_party/`,
at the versions pinned in `cmake/`; they build with the app.

```bash
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release -j
```

Add `-DGLATE_OFFLINE_ENGINE=OFF` to build without the offline engine; offline mode is then hidden.

### Development builds

Day-to-day development builds against the same Qt the snap ships, from the KDE snap SDK
(see `DOCS/DECISIONS.md`, ADR-001). Install the snaps once:

```bash
sudo snap install kde-qt6-core24-sdk kf6-core24
sudo snap install cmake --classic
```

Then:

```bash
make build        # build into build-sdk/ with tests, warnings as errors on new code
make test         # build, then run the test suite
make lint         # clang-format, clang-tidy, shellcheck, reuse
scripts/dev-run.sh
```

The offline translation tests use real models; install them once with
`python3 tools/models/models.py install third_party/test-models en-de de-en`.
`make screenshots` retakes the pictures in `dist/screenshots/store/`.

### Packages

#### Snap

```bash
snapcraft
```

The snap version is derived from the CMake project version during the build. Releases are
tag based: see `.github/RELEASE.md`.

#### Flatpak

The Flathub package ([flathub/com.ktechpit.glate](https://github.com/flathub/com.ktechpit.glate))
builds from a release tag of this repository, with Mozilla's engine as pinned source archives
(`tools/flathub/engine_sources.py` prints them). For a local Flatpak built from this source tree:

```bash
./build-flatpak.sh
```

This creates a versioned bundle like `glate-<version>.flatpak`.

#### Windows

```bash
cmake -S . -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-release -j
cpack --config build-release/src/CPackConfig.cmake
```

Windows packaging output is generated through NSIS/ZIP via CPack.

## Contributing

Contributions are welcome under the GPL-3.0-or-later. Run `make test` and `make lint` before
sending a change. New code follows `.clang-format` and `.clang-tidy`; decisions are recorded in
`DOCS/DECISIONS.md` and third-party components in `THIRD_PARTY.md`.

## Credits

[Alan Pope](https://github.com/popey) of [Canonical](https://github.com/canonical) helped decide the app name.
Offline translation uses Mozilla's [translation engine and models](https://github.com/mozilla/translations)
(MPL-2.0), and its offline language detection uses [CLD2](https://github.com/CLD2Owners/cld2) (Apache-2.0).

## Licence

Glate is free software under the GPL-3.0-or-later. The account and licence code is
source-available under the Ktechpit Licensing Module License. See [LICENSING.md](LICENSING.md)
for which files are covered by which licence. Glate 4.3.0 and earlier were released under MIT.

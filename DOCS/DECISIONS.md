# Decisions

Architecture decisions for glate, in the format used by omnidict: context, decision,
consequences. Newest last. A decision changes only through a new ADR that supersedes it.

## ADR-001: Linux dev builds use the KDE Qt snap SDK (2026-10-22)

**Context.** The snap is built with the `kde-neon-6` extension on core24, which brings Qt 6.11
from the KDE content snaps. Building on the host against whatever Qt the distribution ships
hides breakage that only shows up in the snap.

**Decision.** `scripts/dev-build.sh` builds against `kde-qt6-core24-sdk` and `scripts/dev-run.sh`
runs against `kf6-core24`, as in omnidict. `cmake/SnapSdkWorkaround.cmake` keeps the SDK's
generic `/usr/include` from shadowing the host libc headers. The scripts prefer the cmake snap
because the SDK's library path breaks the host cmake on rolling distributions (libarchive).
Windows is built in CI for the Microsoft Store (ADR-016).

**Consequences.** Developers need three snaps: `kde-qt6-core24-sdk`, `kf6-core24` and `cmake`.

The Flathub package (github.com/flathub/com.ktechpit.glate) builds from source on the KDE 6.11
runtime, like omnidict's: the glate-ng git source at a tag, plus Mozilla's engine and the
submodules it needs as pinned source archives, configured with `-DGLATE_ENGINE_PREFETCHED=ON`
because Flathub builds have no network. Those archives must move together with
`GLATE_ENGINE_COMMIT`; `tools/flathub/engine_sources.py` prints them for the current pin.
(Up to 4.2 the Flathub package repackaged the snap binary.) The local
`com.ktechpit.glate.yml` builds this source tree with network access instead, for testing.

## ADR-002: Coding standards apply to new code first (2026-10-22)

**Context.** omnidict's `.clang-format`, `.clang-tidy` and warning set are the standard. The
existing glate sources use a different style (2-space LLVM) and would need about 2,400 changed
lines to conform, which would bury real history under a formatting commit.

**Decision.** The standards are enforced, with warnings as errors in CI, on `tests/` and on
new modules starting with `modules/OfflineTranslation`. Legacy `src/` and the older modules
build with `glate_set_legacy_warnings()` and are not linted. A file moves under the strict set
when it is substantially rewritten.

**Consequences.** `make lint` and CI check only the strict set (`STRICT_DIRS` in the Makefile).

## ADR-003: Offline translation engine is Mozilla's bergamot inference (2026-10-22)

**Context.** Offline translation needs a local engine. Options compared:

- kotki + marian-lite (what LocalTranslate uses): Linux only, depends on OpenBLAS, protobuf
  and SQLite, and trails Mozilla's current model format. LocalTranslate itself is GPL-3.0,
  so none of its code can come into MIT glate.
- Mozilla's inference engine (`mozilla/translations`, `inference/`, formerly
  bergamot-translator): MPL-2.0, builds with GCC, Clang and MSVC, and is the engine the
  Firefox models are made for.
- An LLM: far larger downloads and slower on CPU for the same quality on short text.

**Decision.** Use Mozilla's inference engine, fetched at a pinned commit with only the
submodules it needs (`cmake/FetchTranslationsEngine.cmake`), built from source as a static
library. Float matrix products use ruy (`USE_RUY_SGEMM`) so no system BLAS is needed;
int8 products use intgemm on x86 and ruy on ARM. No model ships with the app.

**Consequences.** MPL-2.0 is file-level copyleft: the engine's files stay MPL and their
source stays available, which the pinned upstream commit satisfies. Build time grows by a few
minutes; the engine is behind `GLATE_OFFLINE_ENGINE` so it can be turned off.

## ADR-004: Translation models are mirrored on a rolling GitHub release (2026-10-22)

**Context.** Mozilla publishes the models through Firefox Remote Settings, an endpoint built
for Firefox that can change without notice. Models are 15 to 55 MB per direction (median
about 35 MB), English to and from about 60 languages, about 4 GB for every direction.

**Decision.** As in omnidict ADR-016, a manually started workflow
(`.github/workflows/models.yml`) copies a pinned list of Mozilla models into the rolling
`models` release of the public glate-ng repository together with a `catalog.json` (SHA-256
per file).
The app reads only that catalogue and verifies every file it downloads. Models install into
the app data directory, one folder per direction. Pairs without English pivot through English.

**Consequences.** glate controls which model versions users get. The workflow runs only when
the owner starts it.

## ADR-005: Offline translation is a Pro feature (2026-10-22)

**Decision.** Downloading models and translating offline both go through the existing
`LicenseService` Pro check. Online translation is unchanged.

## ADR-006: GPL-3.0-or-later with a source-available licensing module (2026-10-22)

**Context.** The repository becomes public. Glate was MIT up to 4.3.0. The owner's other
apps (omnidict, playlist-dl) use one model: the program under the GPL, the account and licence
code source-available under the Ktechpit Licensing Module License, joined by a GPL section 7
additional permission for official builds.

**Decision.** Adopt that model (`LICENSING.md`, `REUSE.toml`, `LICENSES/`). The module is
`modules/AccountAndLicense/`, `src/GlateLicenseConfig.h`, `src/licenseservice.*`,
`src/accountdialog.*` and `src/planscomparisiondialog.*`. Vendored third-party files keep their
licences (QHotkey BSD-3-Clause, QtWaitingSpinner MIT, Remix Icon Apache-2.0). Releases up to
4.3.0 stay MIT. `reuse lint` runs in `make lint` and CI.

**Consequences.** Mozilla's engine (MPL-2.0) and Qt (LGPL-3.0) are compatible with the GPL.
New files are covered by the GPL annotation in `REUSE.toml` unless they belong to the module,
whose paths must then be added to `REUSE.toml` and `LICENSING.md` together.

The repository was checked before it went public: no credentials, tokens or private keys in
the working tree or in any of its 167 commits; the licence server endpoints are public by
nature (they ship in every build), and history before 2026-03-19 was already public in
keshavbhatt/glate.

## ADR-007: Tag-based releases; main goes to edge, tags to stable (2026-10-22)

**Context.** Releases were cut by hand: the tag workflow built artifacts, and the snap was
uploaded separately. omnidict publishes from CI.

**Decision.** As in omnidict, `.github/workflows/snap.yml` builds the snap for amd64 and
arm64 on every push to `main` that touches the app and publishes it to `edge` with the
version `X.Y.Z+git<hash>`; a `vX.Y.Z` tag publishes `X.Y.Z` straight to `stable` (owner,
2026-10-22: edge is the testing channel, so a tag is the decision to ship; omnidict does the
same since its ADR-021). The tag must equal `project(VERSION)`, checked by both workflows.
The tag workflow (`release.yml`) makes the GitHub release (the Windows package goes to the
Microsoft Store, ADR-016);
the snap and the Flatpak no longer go there (owner, 2026-10-22: Flathub already publishes
the Flatpak). Flathub follows tags through the manifest's `x-checker-data`. Publishing is gated by the `SNAPCRAFT_STORE_CREDENTIALS` secret
and the `PUBLISH_TO_STORE` repository variable. As in omnidict, builds are not kept as
workflow artifacts (owner, 2026-11-04: align with omnidict; the store channels are the
download), and a newer push to a branch cancels its older build, never a tag's. The steps are in `.github/RELEASE.md`.

**Update (2026-12-29).** amd64 only: KDE stopped publishing the Qt 6 SDK snap for arm64. A tag
publishes to `stable` and `edge`, so edge is never behind.

## ADR-008: App shell module, as in omnidict (2026-10-23)

**Context.** Glate had a popup slide show on first start, an About text box, no log, no way
to report a bug from the app, and nothing that showed when offline mode was on. omnidict
has a shell for all of this.

**Decision.** A strict, reusable `modules/AppShell` (namespace `glate::shell`) ports
omnidict's pieces: `LogSink` (Qt message handler, `<AppData>/logs/glate.log` rotated at 2 MB,
the last 1000 lines in memory), logging categories `glate.*`, diagnostics text, the About,
What's new, bug report and shortcuts windows, a first-run `WelcomeCard` shown in place in the
empty result pane (never a popup), and a `StatusPill` for the "Offline" indicator.
`src/glateshell.*` holds what is specific to Glate. Every screen had an approved HTML mock
first (`DOCS/mocks/`). Differences from omnidict:

- What's new reads the `<releases>` notes of the metainfo file (bundled as `:/meta/`), so the
  release notes are written once; `tst_app_shell` fails when the newest release does not
  match `project(VERSION)`.
- The bug report can include the last 200 log lines (ticked by default). The log never
  holds the text being translated or its translation: request URLs are logged without their
  query (`redactUrlQueries`), and the home directory is replaced with `~`.
- An existing install without a recorded version (no `shell/whatsNewSeenVersion`, but a
  `firstRun` key) counts as an update and sees What's new once.

## ADR-009: Global shortcut module; Wayland through the desktop portal, QHotkey removed (2026-10-23)

**Context.** Quick Translate used the vendored QHotkey: an X11 key grab, so on Wayland the
option was greyed out, and the selected text came from the `xclip` program, which the snap
does not ship. The owner asked for Wayland support as in Omnidict (ADR-019 there) and
Paraphrase.

**Decision.** A strict `modules/GlobalShortcut` (namespace `glate::shortcut`) replaces QHotkey:

- X11 (not Xwayland): the app grabs the keys with xcb, as QHotkey did. Windows:
  `RegisterHotKey`. The key is the one set in Settings (default Ctrl+Shift+Space).
- Wayland, and X11 through Xwayland: the xdg-desktop-portal `GlobalShortcuts` portal,
  through Qt DBus (adapted from Omnidict's client, on a D-Bus connection of its own that
  registers the app id first). The desktop owns the key: the Settings key is only suggested
  on the first bind, the field shows the key the desktop bound, and "Change..." opens the
  desktop's own dialog. KDE Plasma 5.27+, GNOME 48+ and Hyprland have the portal; it works
  from the snap (`desktop` plug) and the Flatpak with no extra permission.
- Without a portal (sway, GNOME 46 and 47) Settings explains a custom desktop shortcut
  running `glate --quick-translate`, which the running instance handles, with the launcher's
  activation token passed on.
- The text comes from Qt's clipboard: the selection (X11, Wayland), else the clipboard
  (Windows, or copy then shortcut). On Wayland it is read once the window is active, since
  the compositor only offers it to the focused window. `xclip` is no longer used.

**Consequences.** Qt DBus joins the Linux build (`THIRD_PARTY.md`). QHotkey (BSD-3-Clause)
leaves the tree, its licence entries and the About window. macOS has no global shortcut.
Tests run the portal flow against a fake portal on a private D-Bus daemon
(`tests/fake_portal.h`), never the session's; the real desktop dialogs are checked by hand.

## ADR-010: "More apps from Ktechpit" from the shared KtechpitApps module (2026-11-04)

**Context.** The owner wants every Ktechpit app to show users the other apps, from one shared
module, as Red does (ADR-025 there). Glate's About had a "More apps" button that only opened
the Snap Store publisher page.

**Decision.** The `ktechpit-apps` repository (MIT, by the owner) is pulled into
`modules/KtechpitApps` with `git subtree`, pinned to a release tag (`v1.0.0`), and builds the
static `ktechpit_apps` library. `main()` sets up `AppCatalog` with the host id `glate`, the
`?ref=glate-<place>` source and the way this copy was installed (snap, Flatpak, AppImage,
Windows or native), so **Get** opens the right store. About shows two cards side by side under
the link row (`AboutDialog::addBelowLinks()`, so AppShell does not depend on the module), drawn
at random each time About opens, trending apps more often; *See all* opens the full list with a
Refresh button. The "More apps" button and its icon are gone. The list ships in the module's
resources, so the cards work offline; about 20 seconds after start, at most once every 7 days,
the app downloads the current list and icons from `https://ktechpit.com/USS/public/api/apps.php`
into `~/.cache/ktechpit-apps/`, a plain GET with the user agent `KtechpitApps/1 (glate)`. The
owner decided there is no setting to hide the cards.

**Consequences.** Module updates come with
`git subtree pull --prefix modules/KtechpitApps git@github.com:keshavbhatt/ktechpit-apps.git <tag> --squash`.
Which apps can appear is decided on the site (`promote`), not in Glate. The module is not held
to Glate's strict lint set (ADR-002); it has its own tests in its repository.

## ADR-011: Qt Svg and Lucide glyphs; Omnidict's colours (2026-11-04)

**Context.** The owner asked for the look of the other Ktechpit apps (Omnidict, Red): Lucide
glyphs and Omnidict's palette, and for the icons to look right in both themes. Glate's Remix
Icon PNGs had their colour baked in, so several looked wrong in one theme. Mock
`styling.html`, approved 2026-11-04 (in the history before 4.7.0).

**Decision.** As Omnidict (ADR-014 there): Lucide SVGs, pulled with the rewrite kit's
`icons/pull.sh` and drawn in `#000000`, live in `src/icons/ui/`. `glate::shell::icons`
(`modules/AppShell/ShellIcons.*`) tints them with Qt Svg per tone (text, muted, accent, on
accent, offline, danger), with faded Disabled and on-accent Selected modes, and caches the
pixmaps and icons. `icons::bind()` remembers each button's, action's, label's or list item's
glyph and redraws it when the application palette changes, so a theme switch needs no code in
the windows. `tintedIcon()` draws SVG paths the same way. The Fusion 2 palettes and style
sheets use Omnidict's tokens; fills use `#1C71D8` in both schemes and accent text on dark the
lighter `#62A0EA` (`AppTheme::Accents::accentTextDark`). The Remix Icon PNGs are removed.

**Consequences.** Qt Svg joins the build (`THIRD_PARTY.md`); it ships with the SDK, the
`kf6-core24` runtime and the KDE Flatpak platform, so it adds no supplier. New glyphs come in
with `pull.sh <lucide-name> <glate-name> src/icons/ui` and a line in `src/icons.qrc`.

## ADR-012: How Glate asks Google for a translation (2026-12-29)

**Context.** Since autumn 2026 Google answers requests under the client name `gtx` with status
429 on more and more networks, whatever the user's own traffic. Texts in non-Latin scripts
also outgrew the length Google accepts in a URL (status 400).

**Decision.** `Request` sends the text by POST and names the client `dict-chrome-ex`, then `at`,
then `gtx`: a 429 or 403 moves on to the next, at most once each, and the accepted one is kept
while the app runs. A connection that fails is tried once more; a transfer times out after 20
seconds. Translation and speech present a current Chrome user agent (owner, 2026-12-29).
Errors on screen name the server only, never the link (owner, 2026-12-29); the log keeps the
address without its query.

**Consequences.** The endpoint is unofficial and the names are Google's own, so they can stop
working too; offline translation does not depend on them. The Chrome version in
`Request::userAgent()` is raised with releases. `tst_request` covers the order and the limits
against a local server.

## ADR-013: The offline engine is a library loaded at run time (2026-12-30)

**Context.** Glate 4.6 crashed at the start with "Illegal instruction" on processors without
SSE4.1, such as the AMD Phenom (Backlane #340). Mozilla's engine was linked into the program and
is compiled for SSE4.1 throughout, so its start-up code ran before anything could check. Building
the engine for older processors would mean patching marian's own flags at every update.

**Decision.** The engine is built as `glate-offline-engine.so`, installed in `lib/glate`
(on Windows beside the program), and loaded with the first offline translation.
`EngineInterface.h` is all the two share: standard types and one exported function.
`TranslationEngine` checks the processor first; without SSE4.1 and POPCNT, or without the
library, offline translation is not offered and everything else works.

**Consequences.** Glate itself needs only what Qt needs. The engine keeps its flags and its speed.
Packages must carry the library; `tst_offline_translator` fails when a build with the engine does
not find it.

## ADR-014: CLD2 finds the language of a text offline (2026-12-30)

**Context.** Offline, Auto Detect assumed the source language chosen last or asked for one. The
owner asked for detection on the computer. Measured over 26 languages, with one sentence each:
CLD2 finds 24, KDE's Sonnet 4 with this computer's spelling dictionaries and none without any.

**Decision.** Approved by the owner on 2026-12-30: CLD2 (`CLD2Owners/cld2` at `84b58a5`,
Apache-2.0), the small tables, about 1.7 MB, linked into Glate. Firefox uses it with the same
translation models. When CLD2 is not sure, Glate asks for the language and never guesses; the
language box names what was found. Neither the text nor the language found goes into the log.

**Consequences.** CLD2 is no longer developed, so the pinned commit stays. The snap, Flatpak and
AUR builds need its source, and `THIRD_PARTY.md` its row, with the code.

## ADR-015: Glate is drawn with the studio's design system (2026-12-30)

**Context.** Glate had three sources of its look: `modules/AppChrome` (theme and style sheet),
`modules/AppShell`'s own dialogs, and style sheets set in `src/`. Every other Ktechpit app shares
one module.

**Decision.** `ktechpit-style` (MIT, the owner's) is a git subtree in `libs/ktechpit-style`, never
edited here. Mood Refined, brand `#1C71D8` (`#62A0EA` on dark). Questions, forms and messages open
as sheets inside the window. The screens follow the mocks in `DOCS/mocks`, approved 2026-12-30.

**Consequences.** The build needs Qt's private GUI headers and `libxkbcommon-dev`. `ThemeController`,
`AppTheme`, `ShellStyle` and `ShellIcons` are gone; `modules/AppChrome` only draws the optional title
bar. Glyphs the module lacks are in `src/icons/glyphs`. `src/` is built as `glate_app`, so
`tests/tst_guards.cpp` opens the real window and every sheet in six looks and runs the module's
guards on them; with `GLATE_GRAB_DIR` set it saves a picture of each.

## ADR-016: Glate for Windows is an MSIX in the Microsoft Store (2026-12-31)

**Context.** The Windows build in CI had been dropped on 2026-10-23 to save CI minutes. The owner
asked for the Microsoft Store with 4.7.1. The other Ktechpit apps are there as MSIX packages.

**Decision.** `.github/workflows/windows.yml` builds with MSVC and the official Qt, runs the tests
and makes two packages with `scripts/ci/package-windows.ps1`: an unsigned one for Partner Center,
which signs it, and a test-signed one to try. It runs for version tags, by hand and for branches
named `windows...`, not for every push. The packages wait in a draft release (`ci-windows-<ref>`);
the owner uploads the one of the tagged commit. The NSIS installer is gone.
ffmpeg, which writes the audio files, is not part of Windows: vcpkg builds `ffmpeg.exe` with LAME
and without GPL parts, and the package carries it beside `glate.exe`.
Windows shows no app what is selected in another one, so Quick Translate takes the copied text there,
and says so.

**Consequences.** A `THIRD_PARTY.md` row for ffmpeg and LAME. The package's name and publisher are
the ones Partner Center gives (`packaging/windows/AppxManifest.xml.in`). The store text is written
from the metainfo by the studio's `msstore_listing.py`. The engine must use the same C++ runtime as
Qt (`/MD`); the packing script refuses one that does not.

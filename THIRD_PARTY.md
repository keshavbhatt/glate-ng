# Third-party components

No new third-party dependency is added without an ADR in `DOCS/DECISIONS.md` and a row here.

| Component | Version | Licence | How it is obtained | Used by |
|---|---|---|---|---|
| Qt | 6.11 | LGPL-3.0 | `kde-qt6-core24-sdk` snap (dev build), `kde-neon-6` extension (snap), official archives through `scripts/ci/fetch-qt.py` (Windows) | app |
| FFmpeg, with LAME | the system's (Linux); as in the runner's vcpkg (Windows) | LGPL-2.1-or-later, built without its GPL parts; LGPL-2.0-or-later | a program of its own: `ffmpeg-2404` snap, the Flatpak runtime, the distribution; built by vcpkg into the Windows package (ADR-016) | app (Export as audio) |
| Qt DBus | with Qt (Linux only) | LGPL-3.0 | as Qt | `modules/GlobalShortcut` (desktop portal, ADR-009) |
| KtechpitApps | `v1.2.1` tag | MIT | `git subtree` of github.com/keshavbhatt/ktechpit-apps in `modules/KtechpitApps` (ADR-010) | app (About: more apps from Ktechpit) |
| ktechpit-style | 0.2.0 | MIT (the owner's); its glyphs are Lucide's, ISC (Feather-derived ones also MIT) | `git subtree` of github.com/keshavbhatt/ktechpit-style in `libs/ktechpit-style` (ADR-015) | app (every screen) |
| CLD2 | pinned commit in `cmake/FetchCld2.cmake` | Apache-2.0 | fetched at configure time, built from source (ADR-014) | `modules/OfflineTranslation` (Auto Detect offline) |
| Lucide icons | rewrite kit snapshot, as in Omnidict | ISC (Feather-derived ones also MIT) | copied with the kit's `icons/pull.sh` into `src/icons/glyphs/`, notice in `LICENSE` there (ADR-011, ADR-015) | app (UI glyphs) |
| Qt Svg | with Qt | LGPL-3.0 | as Qt | `libs/ktechpit-style` (draws the glyphs, ADR-011, ADR-015) |
| X11, xcb | as shipped by the SDK / core24 | MIT | SDK snap (build), staged packages (snap) | `modules/GlobalShortcut` (X11 key grab) |
| Mozilla translations inference engine | pinned commit in `cmake/FetchTranslationsEngine.cmake` | MPL-2.0 | fetched at configure time, built from source (ADR-003) | `modules/OfflineTranslation` |
| marian (Mozilla fork) | in the engine tree | MIT | fetched with the engine | engine |
| sentencepiece (browsermt fork) | engine submodule | Apache-2.0 | fetched with the engine | engine |
| intgemm | engine submodule | MIT | fetched with the engine | engine (x86 int8 products) |
| ruy, cpuinfo | engine submodule | Apache-2.0, BSD-2-Clause | fetched with the engine | engine (float products, ARM int8) |
| ssplit-cpp | engine submodule | Apache-2.0 (code) | fetched with the engine | engine (sentence splitting) |
| onnxjs sgemm, simd_utils | engine submodules | MIT, BSD-2-Clause | fetched with the engine | engine |
| PCRE2 | system library (core24 base, Flatpak runtime); bundled build on Windows | BSD-3-Clause | system library; downloaded by ssplit-cpp's CMake on Windows | ssplit-cpp |
| Firefox translation models | as listed in the `models` release catalogue | MPL-2.0 | downloaded by the user at runtime from the glate-ng `models` release (ADR-004) | offline translation |

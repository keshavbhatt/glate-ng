# Releasing Glate

Glate uses a tag-based flow (DOCS/DECISIONS.md ADR-007).

| Event | Snap Store | GitHub | Flathub |
|---|---|---|---|
| Push to `main` (app code changed) | `edge`, version `X.Y.Z+git<hash>` | CI only | nothing |
| Tag `vX.Y.Z` | `stable` and `edge`, version `X.Y.Z` | release with generated notes and `packaging/release-install.md`; `appimage.yml` attaches the AppImage and its `.sha256` | the update bot opens a pull request for the tag |
| By hand | | | merge the Flathub pull request |

A tag reaches every stable user directly, so check the edge build of the commit before
tagging it (`snap refresh glate --edge`).

## Cutting a release

1. Bump `project(glate VERSION X.Y.Z)` in `CMakeLists.txt`.
2. Add a `<release version="X.Y.Z" date="YYYY-MM-DD">` entry at the top of
   `src/com.ktechpit.glate.metainfo.xml`.
3. Commit and push to `main`; that build lands in edge. Check it
   (`snap refresh glate --edge`), then tag the same commit and push the tag:

   ```bash
   git tag -a vX.Y.Z -m "Glate X.Y.Z"
   git push origin vX.Y.Z
   ```

   Both workflows refuse a tag that does not match `project(VERSION)`.
   The tag's snap (amd64) is published straight to stable, and to edge. To roll back, release
   the previous revision to stable: `snapcraft release glate <revision> stable`.
4. Flathub: the update bot opens a pull request in flathub/com.ktechpit.glate pointing at
   the new tag; check that its build passes, then merge. If the engine pin
   (`GLATE_ENGINE_COMMIT`) or the CLD2 pin (`GLATE_CLD2_COMMIT`) changed, update the engine archives in that pull request with
   `python3 tools/flathub/engine_sources.py`.

5. Microsoft Store: `windows.yml` leaves the package of the tag in the draft release
   `ci-windows-vX.Y.Z` (`python3 ../studio/scripts/fetch_ci_build.py glate --branch vX.Y.Z`).
   Upload `Glate-X.Y.Z-x64.msix` in Partner Center, with the text of
   `packaging/windows/store-listing.md`. To try a change first, push it to a branch named
   `windows...` or start the workflow by hand; `INSTALL-TEST.txt` says how to install the
   test-signed package.

## One-time setup for publishing

- Secret `SNAPCRAFT_STORE_CREDENTIALS`: the output of
  `snapcraft export-login --snaps=glate --channels=edge,stable --acls=package_access,package_push,package_update,package_release -`.
- Repository variable `PUBLISH_TO_STORE=true`. Until it is set, snap builds run but
  publish nothing; builds are not kept as workflow artifacts (the store channels are the
  download).

## Local package builds

```bash
snapcraft            # snap
./build-flatpak.sh   # Flatpak bundle from this source tree
python3 ../studio/scripts/appimage_local.py glate   # AppImage, in Docker, into dist/appimage/
```

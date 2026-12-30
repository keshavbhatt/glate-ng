
## Install or update

### Snap Store

[![Get it from the Snap Store](https://snapcraft.io/static/images/badges/en/snap-store-black.svg)](https://snapcraft.io/glate)

```sh
sudo snap install glate      # install
sudo snap refresh glate      # update now (snaps also update by themselves)
```

### Flathub

```sh
flatpak install flathub com.ktechpit.glate      # install
flatpak update com.ktechpit.glate               # update
```

Flathub publishes a new version a little later than the Snap Store.

### AppImage

One file for any recent 64-bit Linux desktop, attached to this release.

```sh
chmod +x glate-${VERSION}-x86_64.AppImage      # once, after the download
./glate-${VERSION}-x86_64.AppImage             # start it
```

To update, download the file of the newer release. The `.sha256` file beside it checks the
download: `sha256sum -c glate-${VERSION}-x86_64.AppImage.sha256`.

### Arch Linux (AUR)

```sh
yay -S glate      # install or update, with yay or another AUR helper
```

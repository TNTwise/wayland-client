# wayland-client

## Install
dependancies needed:
```sh
sudo apt install build-essential cmake pkg-config libwayland-dev libdecor-0-dev
```

## Build

Build the ImageClient project out of source so generated files stay in the
ignored build directory:

```sh
cmake -S ImageClient -B ImageClient/build
cmake --build ImageClient/build
```

## Run:

```sh
./ImageViewer 
```

## Supported Platforms:

Linux on Gnome has been tested. Other desktops may not function correctly.

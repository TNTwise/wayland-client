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

## Test Table:
| Test | Input or setup | Expected result | Actual result | Pass/Fail |
|---|---|---|---|---|
| 1 | `./ImageViewer` | Image displays correctly | Image displays correctly | Pass |
| 2a | `./ImageViewer -f red` | Image displays with red filter | Image displays correctly with red filter | Pass |
| 2b | `./ImageViewer -f blue` | Image displays with blue filter | Image displays correctly with blue filter | Pass |
| 2c | `./ImageViewer -f green` | Image displays with green filter | Image displays correctly with green filter | Pass |
| 2d | `./ImageViewer -f blur` | Image displays with blur filter | Image displays correctly with blur filter | Pass |
| 3 | `./ImageViewer fdsfsd` | Input should be rejected | `error: could not load 'fdsfsd': can't fopen` | Fail |
| 4 | `./ImageViewer unsupported_image.webp` | Unsupported file type should be rejected | `error: could not load 'unsupported_image.webp': unknown image type` | Fail |
| 5 | `./ImageViewer corrupted_file.png` | Corrupted file should be rejected | `error: could not load 'corrupted_file.png': unknown image type` | Fail |

# Crossline

Crossline is a personal fork of [CrossPoint Reader](https://github.com/crosspoint-reader/crosspoint-reader), based on CrossPoint 2.1.0. It keeps CrossPoint's features, except where noted below, and adds the ones in this section. The rest of this README is CrossPoint's own.

> **Installing and updating**: the installer and release links further down give you CrossPoint, not Crossline. To get Crossline, use a file from [Crossline releases](https://github.com/javad-amin/crossline/releases) or [build it yourself](#building-crossline). After that, **Check for Updates** on the device installs new Crossline releases. Version 2.1.0 and older still look at CrossPoint releases, so do not update from the device on those.

## What Crossline adds

### Home

- **Title List theme**: a list of recent books with title, author and reading progress. It is the default theme, and needs a device with PSRAM.
- **Book options**: hold a book in the Title List to pin it (up to 10 books), star it, see its reading stats, hide it from Home without deleting the file, or open it at a chapter (EPUB and XTC).
- **Title List settings**: show 1 to 10 books (**Home Books**), swap one row for a random book from the library (**Random Home Book**), or show a faded copy of the last sleep image behind the list (**Home Background**).
- **Shortcuts**: Home and Sleep buttons in the control center, and Home as an option for the power button.

### Library

- **Recent** shows only the books you opened. Turn off **Hide New Files in Recent** to list the rest below them.
- **New** tab with the last 30 books added.
- **A-Z button** in the Title and Author tabs: narrow the list with large letter keys, including Arabic letters.
- **Starred books**: hold a book in any tab, or in the Title List on Home, and choose **Star** to save it for later. The tab with the star icon lists these books.
- Titles sort without a leading "The", so "The Hobbit" is under H.

### Reading

- **Text settings per book**: font, size, spacing, margins and the other text settings are saved for each book. This does not apply to XTC books.
- **Search in Book**: find a word or phrase in the whole book, and tap a result to go to its page. Case and accents do not matter. It is in the reader menu, for EPUB, TXT and Markdown books.
- **Image viewer**: tap an image in an EPUB to open it, zoom, and drag to move around.
- **Notes on clippings**: tap a highlight to read it, add a note, go to the passage, or delete it.
- **Bookmark shortcuts**: set the long-press action to **Bookmark Navigation** to toggle a bookmark with previous page and jump to the latest one with next page. **Latest bookmark** is also in the reader menu.
- **Dictionary**: swipe to change page in a definition or to go back.
- **More font sizes**: 6 to 24 pt for TTF and OTF fonts.
- **Image pages** on UC8279 screens, except the X3, appear in one step, without an outline or a dark flash first, and no longer force a full refresh on the next page.

### Apps and games

Open them from the Home menu, or swipe left on Home.

- **Notes**: notes and checklists, saved as `.md` files in `/.crosspoint/notes`.
- **Clippings**: the clippings from all your books in one place. **Export to SD Card** writes them, with your notes, to one Markdown file per book in the `Clippings` folder. The next export replaces these files, so copy a file before you edit it.
- **My Words**: the words you looked up in the dictionary, with their definitions. Turn on **Save Vocabulary Lookups** at the top of the app to start the list.
- **Reading Stats**: reading time for today and the last 7 days, your streak, and the time per book with an estimate of the time left. Hold a book on Home or in the Library to see only that book. It includes the reading time that CrossPoint 2.1.0 and newer already saved on the SD card.
- **Calculator**
- **Sudoku** and **Minesweeper**, each with four difficulty levels, and **Connect Four** for two players. Games are saved so you can continue later.

### Keyboard and languages

- **Swedish and Persian keyboards**. Turn them on under Settings, System, Keyboard Layouts.
- **Enter key** for new lines in notes.
- Persian and Arabic lines are aligned to the right in Notes and Clippings.

### Sleep screen

- The **Transparent** modes draw over the last page you read, also when the device goes to sleep from Home. This needs a device with PSRAM.
- If there is no transparent image, the custom sleep image is used.

### Different from CrossPoint

- Clippings are not added to `My Clippings.txt`. Use the export in the Clippings app.

## Building Crossline

Install the [prerequisites](#prerequisites), then:

```bash
git clone --recursive https://github.com/javad-amin/crossline
cd crossline
pio run -e x4pro-gh_release -t upload
```

Replace `x4pro-gh_release` with the environment for your device from `platformio.ini`.

## Releasing Crossline

Versions are the CrossPoint version plus a Crossline release number, such as `2.1.0.1`.

1. Set `version` under `[crosspoint]` in `platformio.ini`, and merge it to `stable`.
2. Publish a GitHub release from `stable` with the same version as its tag. Do not mark it as a pre-release.
3. The **Compile Release** workflow builds the firmware and adds the files to the release. Devices find the update when the files are there.

# CrossPoint Reader

[![Fund contributors](https://img.shields.io/badge/%F0%9F%91%91_Fund_contributors-royalty.dev-BB953A?style=for-the-badge&labelColor=1a1a1a)](https://app.royalty.dev/crosspoint-reader/crosspoint-reader)

CrossPoint is open-source e-reader firmware - community-built, fully hackable, free forever. It's maintained by a growing community of developers and readers who believe your device should do what you want - not what a manufacturer decided for you.

### Now running on:

- **ESP32C3-based** Xteink X4 and X3.
- **ESP32S3-based** Xteink X4Pro and X4Classic, Seeed reTerminal Sticky, M5PaperMono, Metalio E-Ink 4, EEGOREAD A4, Boox Picco and the Waveshare ESP32-S3-ePaper-3.97 dev board.
- **ESP32C61-based** OnePage Reader

Check [our Devices page](https://crosspointreader.com/devices) for the full list.

![CrossPoint Reader running on Xteink device](./docs/images/cover.jpg)

> If you're planning to buy an Xteink device, consider purchasing an **X3/X4 Developer Edition** through https://crosspointreader.com. CrossPoint receives a small share of each sale, helping fund development costs.

## What can CrossPoint do?

- **Reader engine**: EPUB 2/3 rendering with embedded-style option, image handling, hyphenation, kerning, adaptive table layouts, native CJK ruby annotations, chapter navigation, footnotes, bookmarks, dictionary lookups ([StarDict](docs/dictionary.md)), go-to-percent, auto page turn, orientation control, focus reading, KOReader progress sync and more.

- **Various formats**: native handling for `.epub`, `.xtc/.xtch`, `.txt`, and `.bmp`.

- **Touch reading**: follow EPUB links and look up words in the dictionary on touch-enabled devices.

- **Highlights and clippings**: highlight text in EPUBs and save excerpts as clippings. Use the reader menu on button devices, or hold a word and drag the selection handles on touch devices. Look up selected words or phrases in the dictionary. Enable Sync Clippings to sync saved excerpts through a compatible CrossPoint Sync server. See [Clippings and Highlights](USER_GUIDE.md#53-clippings-and-highlights).

- **Screenshots.**

- **Custom fonts**: install your favorite fonts on the SD card.

- **Tilt page turn (X3 and Sticky)**.

- **Bluetooth page turners**: pair a remote under Settings → Connectivity → Bluetooth Page Turner. Map short and long presses to page turns, chapter navigation, the reader menu, or clipping selection.

- **Display calibration (EEGO A4)**. Open Settings → Display → Calibrate Display. Keep the reader on while it takes three readings. The screen can fade for about 35 seconds. If calibration fails, the reader keeps the previous setting.

- **USB Drive mode (X4Pro)**: access the SD card as USB mass storage.

- **Library workflow**: indexed title/author search, recently-added and alphabetical views, multilingual grouping, folder browser, recent books, and SD-cache management.

- **Wireless workflows**:
  
  - File transfer web UI
  - EPUB Optimizer
  - Web settings UI/API (edit many device settings from browser)
  - WebSocket fast uploads
  - WebDAV handler
  - AP mode (hotspot) and STA mode (join existing Wi-Fi), both with QR helpers
  - Calibre wireless connect flow
  - OPDS browser with saved servers (up to 8), search, pagination, and direct download; hold Back for one second and release in a catalog to return to the main menu
  - OTA update checks and installs from GitHub releases

- **Customization**: night mode, multiple themes (Classic, Lyra, Lyra Extended, RoundedRaff), sleep screen modes including transparent overlays, front/side button remapping, status bar controls, power-button behavior, refresh cadence, and more.

- **Localization**: 34 UI languages and counting, including CJK font fallback and RTL support.

- **SD card plugins**: install plugins for book catalogs, downloads, and tools in the device's web interface. Enable Plugins under Settings → Connectivity to show them on Home. On-device plugins use existing firmware screens and operations. JavaScript runs in a browser on your phone or computer, and its page must stay open while it works. Plugins follow [CrossPoint's reading-focused scope](SCOPE.md#out-of-scope). See the [plugin guide](docs/sd-plugins.md).

### Coming soon:

- More themes.

- Much more! stay tuned.

---

## USB-locked devices (Xteink Unlocker)

Some Xteink units purchased from third-party stores (e.g. AliExpress) ship with USB flashing locked from the factory.
If your device is locked, you will need to use the **Xteink Unlocker** tool available at
https://crosspointreader.com/#unlock-tool before you can flash CrossPoint.

**You do not need this tool if you bought your device directly from xteink.com.** Those units are not locked.

**Not sure if your device is locked?** Power it on, connect the USB-C cable, and try flashing via the web flasher first (see
[Install firmware](#install-firmware) below). If the browser's serial device picker does not show your device, try a different
USB port or browser before assuming the device is locked. Only reach for the unlocker if the device still doesn't appear.

> ### ⚠️ WARNING: READ THIS BEFORE USING THE UNLOCKER ⚠️
> 
> **The only officially supported firmwares in the unlock tool are CrossPoint and CrossInk.**
> 
> Flashing any other firmware on a USB-locked device may **permanently brick the device** or leave it **permanently
> stuck on that firmware with no recovery path**. Once USB flashing is re-locked, your only way back is via OTA, and if
> the firmware you flashed doesn't support OTA, **there is no way out**.

## Install firmware

### Web installer (recommended)

1. Connect your device to your computer via USB-C and wake/unlock the device
2. Go to https://crosspointreader.com/#flash-tools, select your device (X3, X4, Xteink X4Pro, Seeed reTerminal Sticky, or M5PaperMono), and choose an official CrossPoint release.

### Web installer (specific version)

1. Connect your device to your computer via USB-C and wake/unlock the device
2. Download the firmware file for your device from [Releases](https://github.com/crosspoint-reader/crosspoint-reader/releases), or compile yourself.
3. Go to https://crosspointreader.com/#flash-tools, select your device, click "Custom .bin" and upload the firmware file.

### Revert to Official Firmware

To revert to the official firmware, you can also flash the latest official firmware using https://crosspointreader.com/#flash-tools.

### Command line

1. Install [`esptool`](https://github.com/espressif/esptool):

```bash
pip install esptool
```

2. Download the firmware file for your device from the [releases page](https://github.com/crosspoint-reader/crosspoint-reader/releases).
3. Connect your device via USB-C.
4. Find the device port. On Linux, run `dmesg` after connecting. On macOS:

```bash
log stream --predicate 'subsystem == "com.apple.iokit"' --info
```

5. Flash an X3 or X4:

```bash
esptool.py --chip esp32c3 --port /dev/ttyACM0 --baud 921600 write_flash 0x10000 /path/to/firmware.bin
```

   Flash an Xteink X4Pro, Seeed reTerminal Sticky, or M5PaperMono:

```bash
esptool.py --chip esp32s3 --port /dev/ttyACM0 --baud 921600 write_flash 0x10000 /path/to/firmware.bin
```

### Manual

See [Development quick start](#development-quick-start) below.

---

## Custom SD-card fonts

On devices with external RAM enabled in CrossPoint, copy `.ttf`, `.otf`, or `.ttc` files to the SD card and select them as reader fonts. Put one file in `/fonts/` or `/.fonts/`, or put one family's files in a subfolder. See the [SD card font guide](./docs/sd-card-fonts.md) for the folder layout and styles.

On other devices, convert the font to `.cpfont` first. `.cpfont` files also work on devices with external RAM enabled and have better performance. No firmware reflash is needed to add fonts.

To make `.cpfont` files:

1. Go to https://crosspointreader.com/fonts and open the "SD-card font builder" form.
2. Upload up to four styles (regular, bold, italic, bold-italic), set the family name, point sizes, and Unicode range.
3. Download the generated `.cpfont` files.
4. Copy them to your SD card under `/fonts/YourFont/` (or `/.fonts/YourFont/` to hide the folder).
5. Select the font on the device from the font settings.

Conversion runs the firmware repo's `lib/EpdFont/scripts/fontconvert_sdcard.py` script unmodified, so output matches a local host build.

---

## Documentation

- [User Guide](./USER_GUIDE.md)
- [Web server usage](./docs/webserver.md)
- [Web server endpoints](./docs/webserver-endpoints.md)
- [Project scope](./SCOPE.md)
- [Contributing docs](./docs/contributing/README.md)
- [Touch and UI development](./docs/contributing/touch-and-ui.md) - how to build new screens on the FreeInkUI activity bases (UiListActivity and friends), plus build envs for the non-Xteink touch devices

---

## Development quick start

### Prerequisites

- [pioarduino PlatformIO Core](https://github.com/pioarduino/platformio-core) or [VS Code + pioarduino IDE](https://github.com/pioarduino/pioarduino-vscode-ide)
- Python 3.8+
- `clang-format` 21
- USB-C cable supporting data transfer

### Setup

```bash
git clone --recursive https://github.com/crosspoint-reader/crosspoint-reader
cd crosspoint-reader

# if cloned without --recursive:
git submodule update --init --recursive
```

### Nix/NixOS

Nix/NixOS users can enter the development shell with either `nix develop` (flakes) or `nix-shell`:

```bash
nix develop -f nix
# or
nix-shell nix
```

To flash a connected ESP32-C3 device, enable PlatformIO's udev rules in your NixOS configuration:

```nix
services.udev.packages = with pkgs; [ platformio-core.udev ];
```

After rebuilding the system configuration, reconnect the device or reload udev rules.

### Build / flash / monitor

```bash
pio run --target upload
```

### Contributor pre-PR checks

```bash
./bin/clang-format-fix
pio check -e default
pio run -e default
```

### Debugging

After flashing the new features, it’s recommended to capture detailed logs from the serial port.

First, make sure all required Python packages are installed:

```python
python3 -m pip install pyserial colorama matplotlib
```

After that run the script:

```sh
# For Linux
# This was tested on Debian and should work on most Linux systems.
python3 scripts/debugging_monitor.py

# For macOS
python3 scripts/debugging_monitor.py /dev/cu.usbmodem2101
```

Minor adjustments may be required for Windows.

---

## Internals

CrossPoint Reader is pretty aggressive about caching data down to the SD card to minimise RAM usage. The ESP32-C3 only has ~380KB of usable RAM, so we have to be careful. A lot of the decisions made in the design of the firmware were based on this constraint.

### Data caching

The first time chapters of a book are loaded, they are cached to the SD card. Subsequent loads are served from the
cache. This cache directory exists at `.crosspoint` on the SD card. The structure is as follows:

```text
.crosspoint/
├── epub_<hash>_<size>_<mtime>/ # one directory per book path and source identity
│   ├── progress.bin     # reading position (chapter, page, etc.)
│   ├── cover.bmp        # generated cover image
│   ├── book.bin         # metadata: title, author, spine, TOC
│   ├── css_rules.cache  # parsed CSS rule cache
│   ├── img_*            # rendered image cache files
│   └── sections/        # per-chapter layout cache
│       ├── 0.bin
│       ├── 1.bin
│       └── ...
├── settings.json        # device settings
├── state.json           # resume/runtime state
└── recent.json          # recent books list
```

CrossPoint 2.0.0 stores bookmarks and clippings outside the book cache, so they stay available after an upgrade. The first time CrossPoint uses a book after upgrading, it moves its older `epub_<hash>` cache to the new size-and-date key and keeps the reading position. Chapter layout is rebuilt once. Replacing a book outside CrossPoint selects a new cache when the file size or modification time changes.

To remove old caches, use **Clear Reading Cache** in reader settings. This clears all saved reading positions, but keeps bookmarks and clippings. Do not delete `/.crosspoint` to clear the cache. That folder also holds bookmarks, clippings, and device settings.

For more details on the internal file structures, see the [file formats document](./docs/file-formats.md).

---

## Contributing

Contributions are welcome. If you're new to the codebase, start with the [contributing docs](./docs/contributing/README.md). For things to work on, check the [ideas discussion board](https://github.com/crosspoint-reader/crosspoint-reader/discussions/categories/ideas) — leave a comment before starting so we don't duplicate effort.

Everyone here is a volunteer, so please be respectful and patient. For governance and community expectations, see [GOVERNANCE.md](./GOVERNANCE.md).

---

## Community forks

One of the best things about open source is that anyone can take the code in a different direction. If you need something outside CrossPoint's [scope](./SCOPE.md), check out the community forks:

- [CrossInk](https://github.com/uxjulia/CrossInk) — UX focused with minimal reading stats and broader customizations for the reading experience.

- [papyrix-reader](https://github.com/bigbag/papyrix-reader) — Adds FB2 and MD format support. Actively maintained with Arabic script support. Custom themes.

- [inx](https://github.com/obijuankenobiii/inx) — Completely reimagines the user interface with tabbed navigation.

- [Witch(hunt) Reader](https://github.com/jpirnay/witchhunt-reader) — More faithful CSS styling and background work for slightly snappier interaction. Weather information panel. Markdown support.

**Note:** Many of these features will make their way into CrossPoint over time. Each project chooses its own priorities and tradeoffs.

Want to build your own device? Be sure to check out the [Silkscreen](https://silkscreenreader.com) project or [OnePage Reader](https://github.com/MoveCall/onepage-reader).

---

CrossPoint Reader is **not affiliated with Xteink or any device manufacturer**.

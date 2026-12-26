# Eole new look

A different look for the [Eole theme](https://github.com/Ottodix/Eole-foobar-theme) by Ottodix and its contributors, for foobar2000 64-bit (2.26 or newer) on Windows 10 and 11. This is a personal fork, not the official theme.

![Cover Flow with an album turned over](pictures/cover-flow.jpg)

![Lyrics in full screen](pictures/lyrics.jpg)

**What is different:** one window with a library sidebar, pages and a queue, Home with mixes, Cover Flow, synced lyrics with visualizers, karaoke, a DJ, an equalizer, spatial audio, a compact player, colors and glass, and library tools.

## Get it

New here? Download **[`Eole-Setup.exe`](https://github.com/MiguelCarloKua/Eole-foobar-theme/raw/new-look/installer/Eole-Setup.exe)** and open it. You do not need foobar2000 first. Choose:

1. **Install or update Eole on this PC.**
2. **Make a portable copy:** the player, Eole and your settings in one folder, on any drive or a USB stick.

It downloads foobar2000 from foobar2000.org and Eole from here. Your settings stay, and the previous theme is kept as a backup. Windows may warn, because the program is not signed: *More info*, *Run anyway*. The same as a small text file that you can read first: [`Eole-Setup.cmd`](installer/Eole-Setup.cmd). The source of the program is in [`installer/exe`](installer/exe).

By hand: unpack the `eole-new-look` zip from the [updates folder](updates) into your profile folder (`%AppData%\foobar2000-v2`), over the original theme.

After that, new versions show up in the player: a banner on top of every page, or Settings > Updates. Nothing is installed without a click, and a backup is kept.

## Source

- `themes/eole/js/JSdrawer.js` is most of the new look.
- `source/foo_eole` is the small component `foo_eole.dll` (sound, tray icon, menus). Build it with `build.sh`.
- `updates/latest.json` names the newest version, its zip and checksum. The player reads it at every start and every 30 minutes.
- `source/visuals` is the renderer of the visualizers and Cover Flow (`JSvisuals.wasm`).

It has been tested with the real foobar2000 on Linux (Wine).

---

# Eole Foobar theme - x64 HiDPI version

This is a community-maintained skin for the [foobar2000](https://www.foobar2000.org) audio player. 
This theme requires Foobar2000 64-bit, version 2.26 or newer.
Follow the [instructions below](https://github.com/Ottodix/Eole-foobar-theme#installation) to install it properly.

## Contribute to the theme

If you've got some knowledge in Javascript, feel free to suggest code performance improvements, report bugs, or submit fixes.
Just open an issue ticket, share the code, or create a pull request. 

## Preview

![alt text](https://raw.githubusercontent.com/Ottodix/Eole-foobar-theme/master/preview.png)

## Installation

0. Close foobar.

1. Download this [github repository](https://github.com/Ottodix/Eole-foobar-theme/zipball/master/) and copy each folder into your foobar profile directory (`user-components-x64`, `themes`, and `milkdrop2`).
   - STANDARD foobar2000 installation: your foobar profile directory is in here: `%AppData%\foobar2000` or `%AppData%\foobar2000-v2`
   - PORTABLE foobar2000 installation: your foobar profile directory is in a folder named "`profile`" inside your installation directory.

2. Run foobar, choose `Columns UI` as user interface (from the prompt, or in `File` > `Preferences` > `Display`).
   - If `Columns UI` is not present Download and install [Columns UI](https://www.foobar2000.org/components/view/foo_ui_columns) component, restart foobar. Select `Columns UI` from the user interface prompt.

4. From the Columns UI settings in `File` > `Preferences` > `Display` > `Columns UI`, click on `Import`, and select the following file: `[FOOBAR_PROFILE_DIRECTORY]\themes\eole\columnsUI_eole.fcl`.

## Optional
  
If you want some extra polish you can change the systray icon: Click the `Foobar` button in the top left and navigate to `File` > `Preferences` > `Display` > `Columns UI`. Go to the `Notification area` tab and tick `Use custom icon`, then click `Select icon...` and select the file `[FOOBAR_PROFILE_DIRECTORY]\themes\eole\img\systray icons\white\uniEC4F.ico` (or any of the alternative icons in this folder).

That's it! Enjoy your music!

## Useful to know

- Eole uses a cover cache. The cover cache is built little by little: when a cover is displayed, if it isn't stored yet in the cache, it will be added to it. So on first display of any cover, it will be a little bit slow, but it will be a lot faster on subeequent displays. This cache is based on the `%album artist%` and `%album%` tags. After updating an existing cover, you must manually refresh it in foobar. Just right click on the cover needing to be refreshed and click `Refresh this image`.

- The library browser panel has an option to load every cover from the image cache at startup, which is enabled by default and allows to browse your library without waiting for the covers to load. Foobar memory usage is higher when this option is enabled, because all the covers are loaded into memory. This option has an effect only once the image cache is already built, which is done little by little: when a cover is displayed, if it isn't stored yet in the cache, it will be added to the cache.

- Most panels have a settings menu which can be accessed with a right click. You can also look for the hamburger (3 dots) menu icons. And if you want to get your hands dirty and edit a panel, press `SHIFT` when right clicking and click `Configure` to see which files contain the related scripts.

## Credits
- [eepytofu](https://github.com/eepytofu/) - 64-bit port
- [NeroWolfe75](https://github.com/NeroWolfe75) - HiDPI version
- [dima-lur](https://github.com/dima-lur) — [JSplitter](https://github.com/dima-lur/jsplitter)
- [TheQwertiest](https://github.com/TheQwertiest): original Spider Monkey Panel [foo_spider_monkey_panel](https://github.com/TheQwertiest/foo_spider_monkey_panel)
- [marc2003](https://github.com/marc2k3): original [foo_jscript_panel](https://github.com/marc2k3/foo_jscript_panel)
- [T.P. Wang](https://hydrogenaud.io/index.php?action=profile;u=44175): original [WSH Panel Mod](https://code.google.com/archive/p/foo-wsh-panel-mod).
- [Br3tt aka Falstaff](https://www.deviantart.com/br3tt): original code for most of the panels
- [WilB](https://github.com/Wil-B): original code of the [library tree panel](https://github.com/Wil-B/Library-Tree), and [biography panel](https://github.com/Wil-B/Biography)
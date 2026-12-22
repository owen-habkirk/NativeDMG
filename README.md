# NativeDMG

NativeDMG is a Game Boy emulator written in C++ with an SDL3 interface. It is built with Xcode for macOS.

## Features

- Browse games in the built-in library or drag and drop a ROM into the window
- Emulate Game Boy CPU, graphics, sound, timer, joypad, and cartridge banking
- Support for ROM-only, MBC1, MBC2, MBC3, and MBC5 cartridges
- Automatically load and save battery-backed cartridge data
- Persist MBC3 real-time clock data

> **Game Boy Color games are not supported.** The current emulator does not play `.gbc` games.

## Screenshots

### Game library

[![NativeDMG game library](Documents/homescreen.png)](Documents/homescreen.png)

### The Legend of Zelda: Link's Awakening

[![The Legend of Zelda: Link's Awakening running in NativeDMG](Documents/the%20legend%20of%20zelda.png)](Documents/the%20legend%20of%20zelda.png)

## Requirements

- macOS
- Xcode
- SDL3, included in the Xcode project

## Build and run

1. Download or clone the project.
2. Open `NativeDMG.xcodeproj` in Xcode.
3. Select the `NativeDMG` scheme, then build and run.
4. Ensure the app's working directory is the project folder. The emulator loads the boot ROM from `Assets/dmg_boot.bin` and looks for games in `games/`.

## Loading games

Place your legally obtained `.gb` ROM files in the `games/` folder, or drag and drop a `.gb` ROM into the emulator window. Click a game in the library to start playing.

## Controls

### Keyboard

[![Keyboard Button Map](Documents/Keyboard%20Layout.png)](Documents/Keyboard%20Layout.png)

### Controller

[![Controller Button Map](Documents/Controller%20Layout.png)](Documents/Controller%20Layout.png)

Gamepad controls use the D-pad and the buttons shown in the controller map.

Press **F9** on the keyboard or **Start** on the gamepad to pause or resume. Press **Escape** on the keyboard or the gamepad's **West** button to return to the home screen.

To change the keyboard or gamepad button mappings, edit [`src/Application/controlBindings.hpp`](src/Application/controlBindings.hpp) and rebuild the project.

## Save files

Battery-backed saves are stored in the `saves/` folder, using the ROM's filename with a `.sav` extension. For example, `games/MyGame.gb` uses `saves/MyGame.sav`.

Save data is loaded when a game starts and written periodically and when exiting a game. MBC2 internal RAM and MBC3 RTC data are also supported. Save files are created relative to the app's working directory.

## macOS SDL security warning

When opening a copy downloaded from GitHub, macOS may say that SDL cannot be checked for malicious software. This means Gatekeeper could not verify the library; it does **not** confirm that the file is safe.

Only proceed if you trust the source of the project and its SDL files. The safest option is to get SDL from its [official repository](https://github.com/libsdl-org/SDL) and build it yourself. If you trust the bundled SDL, you can try:

1. Attempt to run the app so macOS displays the warning.
2. Open **System Settings → Privacy & Security**.
3. Find the message about SDL and choose **Open Anyway** (if available), then confirm the prompt.

Alternatively, from Terminal at the project folder, you can remove the quarantine attribute from the bundled SDL framework:

```sh
xattr -dr com.apple.quarantine "src/SDL3.xcframework"
```

Removing quarantine bypasses that macOS check for those files. Do this only when you trust the SDL files; it is not a malware scan.

## Credits

- [SDL](https://github.com/libsdl-org/SDL) — windowing, input, audio, and rendering.
- [cppu](https://github.com/patr1k/cppu) — PPU code.

Please follow each project's license and attribution requirements.

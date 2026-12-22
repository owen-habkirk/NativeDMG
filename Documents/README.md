{\rtf1\ansi\ansicpg1252\cocoartf2870
\cocoatextscaling0\cocoaplatform0{\fonttbl\f0\fnil\fcharset0 Menlo-Bold;\f1\fnil\fcharset0 Menlo-Regular;}
{\colortbl;\red255\green255\blue255;\red0\green0\blue0;\red105\green179\blue255;\red174\green177\blue177;
\red173\green177\blue177;\red252\green148\blue68;\red88\green137\blue67;\red110\green229\blue115;\red190\green199\blue208;
\red203\green203\blue202;\red151\green205\blue255;\red71\green138\blue206;\red152\green206\blue255;\red173\green176\blue178;
}
{\*\expandedcolortbl;;\cssrgb\c0\c0\c0;\cssrgb\c47923\c75850\c100000;\cssrgb\c73588\c74767\c74884;
\cssrgb\c73503\c74682\c74891;\cssrgb\c99757\c64750\c33519;\cssrgb\c41481\c59899\c33082;\cssrgb\c49108\c90290\c52425;\cssrgb\c79043\c82190\c85130;
\cssrgb\c83320\c83320\c83112;\cssrgb\c65092\c84363\c100000;\cssrgb\c34146\c61677\c84338;\cssrgb\c65473\c84801\c100000;\cssrgb\c73333\c74510\c74902;
}
\margl1440\margr1440\vieww11520\viewh8400\viewkind0
\deftab720
\pard\pardeftab720\partightenfactor0

\f0\b\fs24 \cf2 \expnd0\expndtw0\kerning0
\outl0\strokewidth0 \strokec3 # NativeDMG
\f1\b0 \strokec4 \
\
NativeDMG is a Game Boy emulator written in C++ with an SDL3 interface. It is built with Xcode for macOS.\
\
\pard\pardeftab720\partightenfactor0

\f0\b \cf2 # Images\
\

\f1\b0 \strokec5 \
\
\pard\pardeftab720\partightenfactor0

\f0\b \cf2 \strokec3 ## Features
\f1\b0 \strokec5 \
\
\pard\pardeftab720\partightenfactor0
\cf2 \strokec6 -\strokec5  Browse games in the built-in library or drag and drop a ROM into the window\
\strokec6 -\strokec5  Emulate Game Boy CPU, graphics, sound, timer, joypad, and cartridge banking\
\strokec6 -\strokec5  Support for ROM-only, MBC1, MBC2, MBC3, and MBC5 cartridges\
\strokec6 -\strokec5  Automatically load and save battery-backed cartridge data\
\strokec6 -\strokec5  Persist MBC3 real-time clock data\
\
\pard\pardeftab720\partightenfactor0
\cf2 \strokec7 >\strokec8  
\f0\b \strokec9 **Game Boy Color games are not supported.**
\f1\b0 \strokec8  The current emulator does not play \strokec3 `.gbc`\strokec8  games.\strokec5 \
\
\pard\pardeftab720\partightenfactor0

\f0\b \cf2 \strokec3 ## Requirements
\f1\b0 \strokec5 \
\
\pard\pardeftab720\partightenfactor0
\cf2 \strokec6 -\strokec5  macOS\
\strokec6 -\strokec5  Xcode\
\strokec6 -\strokec5  SDL3, included in the Xcode project\
\
\pard\pardeftab720\partightenfactor0

\f0\b \cf2 \strokec3 ## Build and run
\f1\b0 \strokec5 \
\
\pard\pardeftab720\partightenfactor0
\cf2 \strokec6 1.\strokec5  Download or clone the project.\
\strokec6 2.\strokec5  Open \strokec3 `GameBoy Emulator.xcodeproj`\strokec5  in Xcode.\
\strokec6 3.\strokec5  Select the \strokec3 `GameBoy Emulator`\strokec5  scheme, then build and run.\
\strokec6 4.\strokec5  Ensure the app's working directory is the project folder. The emulator loads the boot ROM from \strokec3 `Assets/dmg_boot.bin`\strokec5  and looks for games in \strokec3 `games/`\strokec5 .\
\
\pard\pardeftab720\partightenfactor0

\f0\b \cf2 \strokec3 ## Loading games
\f1\b0 \strokec5 \
\
Place your legally obtained \strokec3 `.gb`\strokec5  ROM files in the \strokec3 `games/`\strokec5  folder, or drag and drop a \strokec3 `.gb`\strokec5  ROM into the emulator window. Click a game in the library to start playing.\
\

\f0\b \strokec3 ## Controls
\f1\b0 \strokec5 \
\

\f0\b \strokec3 ### Keyboard
\f1\b0 \strokec5 \
\
[\strokec10 ![\strokec11 Keyboard Button Map\strokec10 ](\ul \strokec10 Documents/Keyboard%20Button%20Map.png\ulnone \strokec10 )\strokec5 ](\ul \strokec5 Documents/Keyboard%20Button%20Map.png\ulnone \strokec5 )\
\

\f0\b \strokec3 ### Controller
\f1\b0 \strokec5 \
\
[\strokec10 ![\strokec11 Controller Button Map\strokec10 ](\ul \strokec10 Documents/Controller%20Button%20Map.png\ulnone \strokec10 )\strokec5 ](\ul \strokec5 Documents/Controller%20Button%20Map.png\ulnone \strokec5 )\
\
Gamepad controls use the D-pad and the buttons shown in the controller map.\
\

\f0\b \strokec3 ## Save files
\f1\b0 \strokec5 \
\
Battery-backed saves are stored in the \strokec3 `saves/`\strokec5  folder, using the ROM's filename with a \strokec3 `.sav`\strokec5  extension. For example, \strokec3 `games/MyGame.gb`\strokec5  uses \strokec3 `saves/MyGame.sav`\strokec5 .\
\
Save data is loaded when a game starts and written periodically and when exiting a game. MBC2 internal RAM and MBC3 RTC data are also supported. Save files are created relative to the app's working directory.\
\

\f0\b \strokec3 ## macOS SDL security warning
\f1\b0 \strokec5 \
\
When opening a copy downloaded from GitHub, macOS may say that SDL cannot be checked for malicious software. This means Gatekeeper could not verify the library; it does 
\f0\b \strokec9 **not**
\f1\b0 \strokec5  confirm that the file is safe.\
\
Only proceed if you trust the source of the project and its SDL files. The safest option is to get SDL from its [\strokec11 official repository\strokec5 ](\ul \strokec5 https://github.com/libsdl-org/SDL\ulnone \strokec5 ) and build it yourself. If you trust the bundled SDL, you can try:\
\
\pard\pardeftab720\partightenfactor0
\cf2 \strokec6 1.\strokec5  Attempt to run the app so macOS displays the warning.\
\strokec6 2.\strokec5  Open 
\f0\b \strokec9 **System Settings \uc0\u8594  Privacy & Security**
\f1\b0 \strokec5 .\
\strokec6 3.\strokec5  Find the message about SDL and choose 
\f0\b \strokec9 **Open Anyway**
\f1\b0 \strokec5  (if available), then confirm the prompt.\
\
Alternatively, from Terminal at the project folder, you can remove the quarantine attribute from the bundled SDL framework:\
\
```sh\
\strokec6 xattr\strokec10  \strokec12 -dr\strokec10  \strokec11 com.apple.quarantine\strokec10  \strokec11 "GameBoy Emulator/SDL3.xcframework"\
\pard\pardeftab720\partightenfactor0
\cf2 \strokec13 \
\pard\pardeftab720\partightenfactor0

\f0\b \cf2 \strokec3 ## Credits
\f1\b0 \strokec5 \
\
\strokec6 -\strokec5  [\strokec11 SDL\strokec5 ](\ul \strokec5 https://github.com/libsdl-org/SDL\ulnone \strokec5 ) \'97 windowing, input, audio, and rendering.\
\strokec6 -\strokec5  [\strokec11 cppu\strokec5 ](\ul \strokec5 https://github.com/patr1k/cppu\ulnone \strokec5 ) \'97 PPU code.\cf14 \strokec14 \
\pard\pardeftab720\partightenfactor0
\cf2 \strokec5 \
}
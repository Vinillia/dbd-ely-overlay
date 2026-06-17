# DBD ELY Overlay

DBD ELY Overlay is a standalone overlay application for displaying custom status icons on screen.

The application is intended only for visual on-screen status display and must be launched manually by the user.

## Important Notice

This application:

* is not a cheat;
* does not inject into the game process;
* does not read or modify game memory;
* does not hook any Dead by Daylight functions;
* does not interact with Dead by Daylight game files;
* does not modify gameplay;
* does not provide any gameplay advantage;
* is not technically connected to Dead by Daylight.

The overlay works as a separate external window that simply draws visual status indicators on top of other windows.

## Requirements

The application can run independently and does not require Dead by Daylight to be running.

If you want to use the overlay on top of Dead by Daylight, the game should be running in windowed mode.

Supported display modes:

* Windowed;
* Borderless Windowed.

Exclusive fullscreen mode is not recommended, because external overlays may not be displayed correctly on top of the game.

## How It Works

The program runs independently from the game.

After launch, it creates a transparent overlay window above other windows and renders user-defined status icons. All overlay elements are drawn by the application itself and do not require any interaction with the game process.

After starting the application, an icon will appear in the Windows taskbar notification area, in the bottom-right corner of the screen.

## Usage

1. Launch `dbd-ely-overlay.exe`.
2. After launch, the application icon will appear in the bottom-right taskbar notification area.
3. Press the `Insert` key to open the overlay editor.
4. Move and arrange the status icons on the screen however you like.
5. Hold `Ctrl` and scroll the mouse wheel to change the size of all status icons.
6. Use the menu in the top-left corner to configure keybinds.
7. Assigned keybinds can be used to activate or deactivate the selected status icons manually.

All configured keybinds, icon positions, and icon sizes are saved automatically when the application is closed.

To close the application, right-click the application icon in the taskbar notification area and select `Exit`.

## Keybinds

The overlay includes a small menu in the top-left corner of the screen.

This menu allows the user to assign custom keybinds for status icons. When a configured key is pressed, the corresponding status can be activated, deactivated, or toggled depending on the application settings.

All status activation is controlled manually by the user.

Configured keybinds are saved automatically and will be restored the next time the application is launched.

## Demo

### Moving

<img width="800" height="450" alt="moving" src="https://github.com/user-attachments/assets/beae6a7c-767e-4585-a47e-40f4393e39a6" />

### Binding

<img width="800" height="450" alt="binding" src="https://github.com/user-attachments/assets/d53e23c4-dde5-487f-9768-41d2cea3a01e" />

### Resizing

<img width="800" height="450" alt="resizing" src="https://github.com/user-attachments/assets/0293bf22-e9ef-4521-82de-532fc24d34c3" />

## Project Purpose

This project was created for convenient visual status display while playing.

It is not designed for anti-cheat bypassing, game data modification, automation, reading hidden game information, or any other form of interaction with the game internals.

## Build

Requirements:

* Windows;
* Visual Studio / MSVC;
* C++20 or newer.

Example build command:

```bat
build.bat
```

If configured in the project, the compiled `.exe` file will be placed in the `bin` directory.

## Project Structure

```text
.
├── src/        # source files
├── include/    # header files
├── assets/     # icons and resources
├── bin/        # compiled output files
└── README.md
```

## Disclaimer

Dead by Daylight is a trademark of Behaviour Interactive.

This project is not an official Behaviour Interactive product, is not affiliated with Behaviour Interactive, and is not endorsed or supported by the developers of Dead by Daylight.

This is an independent user-made overlay intended only for displaying visual status indicators on screen.

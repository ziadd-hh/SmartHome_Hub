# SmartHome Hub

A simulated smart home built to demonstrate six software design patterns.
A C++ program for Windows acts as the "brain" and a web page in your browser
is the control panel.

## Features

- **Devices**: add lights, air conditioners, fans and door locks, and group them by room.
- **Modes**: Eco, Comfort and Away change the whole home with one tap.
- **Remote control**: switch devices, adjust settings, and use Undo / Redo (up to 30 steps) and a Good Night scene.
- **Smart features** that can be added to any compatible device:
  - Energy Monitor
  - Schedules (daily or "in N seconds")
  - Voice Control (simple phrases such as "set brightness to 40")
  - Auto Brightness (lamp follows the room light)
- **Activity**: live monitor, history, pop-up notifications and connected panels.
- **Settings**: home name, default mode, temperatures, theme and notification options.
- Everything is saved automatically to text files on your computer.

## Design patterns

| Pattern | Where it is | Role in the app |
|---|---|---|
| Singleton | `backend/Singleton.cpp` | One shared system configuration |
| Factory Method | `backend/Factory.cpp` | Creates each kind of device |
| Observer | `backend/Observer.cpp` | Home screen, alerts, history and monitor react to every change |
| Decorator | `backend/Decorator.cpp` | Adds optional features to a device |
| Strategy | `backend/Strategy.cpp` | Eco / Comfort / Away modes |
| Command | `backend/Command.cpp` | Remote buttons with undo and redo |

## Project structure

```
App/
├── backend/
│   ├── main.cpp        web server, background clock, self-test, start-up
│   ├── App.cpp         device manager and the web API
│   ├── Core.cpp        helpers: time, strings, JSON, file storage
│   ├── Factory.cpp     Factory Method (devices)
│   ├── Decorator.cpp   Decorator (features)
│   ├── Observer.cpp    Observer (events and panels)
│   ├── Singleton.cpp   Singleton (settings)
│   ├── Strategy.cpp    Strategy (modes)
│   └── Command.cpp     Command (remote and undo)
├── frontend/
│   ├── index.html
│   ├── app.js
│   └── style.css
└── build.bat
```

## Build and run

Open a terminal in the `App` folder and run:

```bat
build.bat
```

This creates `SmartHomeHub.exe`. Start it:

```bat
SmartHomeHub.exe
```

Your browser opens at `http://localhost:8080`. Keep the console window open while you use the app. Close it to stop the program.

### Options

| Option | Meaning |
|---|---|
| `--port 9000` | Start searching for a free port at 9000 (default 8080) |
| `--no-browser` | Do not open the browser automatically |
| `--selftest` | Run the automatic checks of all six patterns |

To build and test in one step: `build.bat test`

## Where your data is saved

Saved in the `data` folder next to the `frontend` folder:

- `devices.txt`: devices and their features
- `config.txt`: settings
- `activity.txt`: history

Use **Settings → Delete all devices** or **Restore sample home** to reset.

## Created By
| Name | ID |
|---|---|
| Ziad Hatem | 192200065 |
| Mariz Gurguis | 192200310 |
| Yehia Ahmed | 192200038 |
| Ahmed Atta | 192200093 |
| Mohamed Khaled | 192200047 |
| Shady Emad | 192200024 |

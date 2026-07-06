# Repository Guidelines

## Project Structure & Module Organization

This repository contains an ESP8266 smart PWM fan controller built with PlatformIO and Arduino C++17.

- `firmware/platformio.ini` defines the `esp01_1m` build environment.
- `docs/` holds project documentation: requirements, architecture, hardware, API, development notes, roadmap.
- `README.md`, `CHANGELOG.md`, and `LICENSE` provide top-level project metadata.

When adding firmware code, use the standard PlatformIO layout under `firmware/`: `src/` for application code, `include/` for shared headers, `lib/` for local reusable libraries, and `test/` for PlatformIO tests. Keep modules aligned with the documented layers: Application, Domain, Infrastructure, Web, and Simulation.

## Build, Test, and Development Commands

Run commands from `firmware/` unless noted otherwise.

- `pio run` builds the ESP8266 firmware for the configured board.
- `pio run -t upload` uploads firmware to a connected device.
- `pio device monitor` opens the serial monitor for runtime logs.
- `pio test` runs PlatformIO tests when test files are present.

If PlatformIO is unavailable, install it before building, for example with `pip install platformio` or the official installer.

## Coding Style & Naming Conventions

Use C++17, as configured by `build_flags=-std=gnu++17`. Prefer small, focused classes and keep hardware-specific code behind infrastructure abstractions so domain logic remains testable. Use 2 or 4 spaces consistently within each file; do not mix tabs and spaces.

Use `PascalCase` for class and type names, `camelCase` for functions and variables, and `UPPER_SNAKE_CASE` for constants or compile-time macros. Name files after their primary type or module, for example `FanController.cpp` and `FanController.h`.

## Testing Guidelines

Place PlatformIO tests in `firmware/test/`. Name test directories and files after the behavior under test, such as `test_fan_control/test_main.cpp`. Prefer unit tests for Domain logic and isolated tests for Web/API behavior before testing on hardware. Run `pio test` before submitting changes that affect firmware behavior.

## Commit & Pull Request Guidelines

The current history only contains `Initial commit`, so no detailed convention is established yet. Use short, imperative commit subjects such as `Add PWM fan control service` or `Document REST API endpoints`.

Pull requests should include a clear summary, testing notes, and any hardware assumptions. Link related issues when available. Include screenshots or serial output only when they clarify user-facing web behavior, API responses, or device diagnostics.

## Security & Configuration Tips

Do not commit Wi-Fi credentials, MQTT credentials, API tokens, or device-specific secrets. Keep local configuration in ignored files or documented environment-specific settings. Document new pins, serial settings, REST endpoints, or MQTT topics in `docs/` when they change behavior.

# Ecosystem Simulation Project

This project contains two C11 implementations of a 2‑D ecosystem simulator that can be used to explore basic population dynamics for plants, herbivores, and predators. It is designed as a student project: one part is a simple single-file program, and the other is a modular version with configuration files, metrics, and logging.

## Repository Layout
- `basic/` – “Basic” assignment: one source file plus a small Makefile.
- `pro/` – “Pro” assignment: modular architecture with headers in `include/`, source files in `src/`, tests, config file, metrics, and logging.

## Basic Simulator
1. Build: `cd basic && make`
2. Run with defaults: `./ecosim_basic`
3. Override parameters (width, height, ticks, initial counts, seed): `./ecosim_basic 40 30 120 400 40 12 42`
4. Clean: `make clean`

Behavior per tick:
- Plants regrow/spawn; herbivores move randomly, eat plants, reproduce when energized, lose energy, and die at zero energy; predators chase nearby herbivores, eat them, reproduce, and lose energy in the same way.
- The program prints per-tick counts and a final min/avg/max summary along with elapsed time (ms).

## Advanced Simulator
1. Build: `cd pro && make build`
2. Run with config: `./build/ecosim` (uses `ecosim.cfg` defaults). Override options such as `--ticks`, `--grid-w`, `--grid-h`, `--seed`, `--ascii`, `--metrics`, `--log`, etc.
3. Tests: `make test`
4. Release build: `make release` (adds `-O3 -march=native`)
5. Clean: `make clean`

Features:
- Modules for RNG, config parsing, CLI, grid management, entity pools, rules, simulation loop, logging, and metrics.
- Deterministic xorshift128+ RNG seeded from config/CLI.
- Double-buffered grid updates (plants → herbivores → predators → cleanup).
- Config file `pro/ecosim.cfg` (simple `key=value`). CLI flags override config.
- Metrics written to CSV (`metrics.csv` by default): per-tick populations, births, deaths, starvation, mean energy, and mean age.
- Optional event logging with `--log` (append format `event tick=… x=… y=…`).
- Minimal unit tests (`pro/tests/test_all.c`) that check RNG determinism, config parsing, and rules copy behavior.

## Suggested Exercises
1. Experiment with config values (reproduction probability, energy gains/costs) and graph the resulting metrics.
2. Add additional species or behaviors (e.g., scavengers or disease) to the modular simulator.
3. Extend the logger to capture more context, or visualize `metrics.csv` in a plotting tool.
4. Optimize the basic simulator for larger grids (profiling, better plant spread rules).

## Requirements
- Standard C toolchain (e.g., `gcc` or `clang`) with POSIX support for `clock_gettime`.
- No external libraries are required.

Feel free to adapt either version for coursework, demos, or experiments with population dynamics.

from code.up8.edu private repository
# SERVER.HOOD

<p align="center">
  <strong>SERVER.HOOD</strong><br>
  <sub>Local-first server infrastructure monitor</sub>
</p>

SERVER.HOOD is a small C++20 terminal dashboard for observing a self-hosted
Linux environment from one place.

The project is designed for a private home-lab or a single server. It is not a
hosted monitoring service, does not require a public account, and is not
intended to publish infrastructure details to the internet.

## Collectors

The Linux collectors provide CPU/memory, filesystem capacity, network byte
counters, and an optional read-only Docker daemon ping. Storage paths and network
interface selection are supplied by local configuration; Docker access uses a
Unix socket and is never enabled by an automatic recovery action.

See [collector behavior and privacy boundaries](docs/collectors.md) for details.

## Goals

- Show real system metrics: CPU, memory, load, storage and network activity.
- Check configured services using meaningful health probes.
- Inspect Docker availability and container state.
- Keep a short in-memory history for live terminal graphs.
- Detect service and network changes and report them clearly.
- Provide cautious watchdog recommendations; recovery actions must be
  explicit and controlled.

The dashboard is intended to be readable over SSH and lightweight enough to
run alongside ordinary home-server workloads.

> **Status:** early development. Features are added incrementally; items in
> the goals list are planned capabilities, not claims that they are already
> implemented.

## Planned architecture

The codebase is separated by responsibility:

| Area | Responsibility |
| --- | --- |
| `core/` | Shared data models, monitor lifecycle and metric history |
| `collectors/` | Linux system, network, storage and Docker metrics |
| `services/` | Health probes for configured applications |
| `agents/` | Analysis, watchdog decisions and operational reports |
| `ui/` | Terminal layout, panels, theme and user interaction |
| `tests/` | Tests for parsing, calculations and monitoring logic |
| `config/` | Safe example configuration and local configuration templates |

### Project layout

```text
SERVER.HOOD/
├── CMakeLists.txt
├── CMakePresets.json
├── README.md
├── .gitignore
├── config/
│   ├── server.example.json
│   └── services.example.json
├── include/serverhood/
│   ├── core/
│   ├── collectors/
│   ├── services/
│   ├── agents/
│   └── ui/
├── src/
│   ├── core/
│   ├── collectors/
│   ├── services/
│   ├── agents/
│   ├── ui/
│   └── main.cpp
└── tests/
```

The layout is a target structure for incremental implementation. The first
system collector and read-only system health agent are now present. See
[docs/architecture.md](docs/architecture.md) for the component boundaries and
planned AI-provider safety model.

## Privacy and local configuration

This repository contains source code, documentation and neutral example
configuration only.

- Do not commit real IP or MAC addresses, hostnames, usernames, credentials,
  tokens, private URLs, logs, database files or machine-specific inventories.
- Keep real settings in local files that are excluded by `.gitignore`.
- Use the `.example.json` files as templates and replace example values on
  the target machine.
- Review staged changes before every commit, especially configuration and
  diagnostic output.

SERVER.HOOD is intended to run locally on the machine being monitored. Any
future remote integrations must be opt-in and documented separately.

## Planned dashboard sections

- **Overview** — live system health and compact metric graphs.
- **Services** — configured service probes and response status.
- **Docker** — daemon and container overview.
- **Storage** — mounted filesystems and capacity.
- **Network** — interfaces, addresses and traffic counters.
- **Agents** — analysis and watchdog state.
- **Logs** — recent events with access to more detailed local logs.

These sections describe the intended interface; they become active as their
collectors and probes are implemented.

## Build direction

The application is written in C++20 and uses CMake, FTXUI and libcurl. A Debug
build and test preset is available on Linux:

```bash
cmake --preset debug
cmake --build --preset debug --parallel
ctest --preset debug
```

The GitHub Actions workflow runs the same configure, build and test stages on
Ubuntu 24.04 for pushes and pull requests targeting main.

## Safety model

Monitoring must not silently become system administration. The first
iterations are read-only. Restarting services, changing network settings or
editing configuration must require an explicit policy and user approval.

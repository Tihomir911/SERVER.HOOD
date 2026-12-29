# SERVER.HOOD

SERVER.HOOD is a local-first C++20 terminal dashboard for observing a Linux server or home-lab host. It combines read-only system collectors, service health probes, deterministic health agents, bounded metric history, and a multi-page FTXUI interface.

The application runs on the machine being monitored. It does not require an account or a hosted backend.

## Current functionality

- Hostname, current runtime username and uptime.
- CPU and memory usage.
- Automatic discovery of mounted filesystems, with a scrollable all-mount list, usage meters, source device, filesystem type, capacity and free space.
- Network interface traffic rates with zero-based RX/TX sparklines and active local IPv4/IPv6 addresses.
- Copyable \`cd\` and SSH command suggestions.
- Optional read-only Docker daemon and container inspection, including the configured socket path and actionable socket-access diagnostics.
- Configurable HTTP/HTTPS health probes with visible endpoint URLs, HTTP status codes and color-coded response latency.
- Per-agent status tiles and detailed system, storage, Docker, network and service findings.
- Bounded in-memory metric history with compact sparklines.
- Bounded in-memory event history plus a private local JSONL event log with rotation and watchdog recovery proposals.
- Optional, manually invoked Ollama summaries restricted to loopback endpoints.
- Multi-page terminal dashboard with automatic and manual refresh.

## Dashboard navigation

| Key | Action |
| --- | --- |
| \`1\` | Overview |
| \`2\` | Storage / mounted filesystems |
| \`3\` | Network / local addresses |
| \`4\` | Service health |
| \`5\` | Docker containers |
| \`6\` | Agents and watchdog proposals |
| \`7\` | Local event history |
| \`J\` / \`K\` | Select a mount point or local IP |
| \`C\` | Copy the selected command to the terminal clipboard |
| \`R\` | Refresh immediately |
| \`Q\` | Quit |

On the Storage page, select a mount point and press \`C\` to copy a command such as \`cd -- '/mnt/data'\`. Paste it into a separate terminal to change directories there.

On the Network page, select an active local address and press \`C\` to copy an SSH command based on the username running SERVER.HOOD and that address. Paste it into a separate terminal to connect.

On the Agents page, use `J` / `K` to scroll through finding details while the agent tiles stay visible.

The Agents page lists every registered analysis agent in its own tile and shows the latest findings with recommendations. The built-in network-health agent watches interface and address changes; dedicated NetAlertX API monitoring is not implemented yet and remains a follow-up integration. Additional agents currently use the in-process C++ extension interface; managing external executable agents (launch, pause, restart and PID tracking) is not implemented.

Clipboard copy uses the terminal OSC 52 escape sequence. Terminal multiplexers or terminal emulators may disable clipboard access; in that case, the command remains visible on the selected row for manual copying. SERVER.HOOD never executes the generated shell command.

## Build

Requirements: CMake 3.25+, a C++20 compiler, Ninja and libcurl development files. FTXUI and nlohmann/json are fetched by CMake.

\`\`\`bash
cmake --preset debug
cmake --build --preset debug --parallel
ctest --preset debug --output-on-failure
\`\`\`

The \`server-hood\` executable is produced in the debug build directory.

## Local configuration

Copy the neutral examples on the target server:

\`\`\`bash
cp config/server.example.json config/server.json
cp config/services.example.json config/services.json
\`\`\`

The local files are ignored by Git. Never commit real hostnames, usernames, IP/MAC addresses, service URLs, credentials, logs, or infrastructure inventories.

### Server settings

\`\`\`json
{
  "refresh_interval_ms": 1000,
  "history_samples": 180,
  "network_interface": "",
  "discover_mounts": true,
  "storage_paths": ["/"],
  "docker_enabled": false,
  "docker_socket": "/var/run/docker.sock",
  "ai_enabled": false,
  "ai_endpoint": "http://127.0.0.1:11434",
  "ai_model": "",
  "ai_timeout_ms": 10000
}
\`\`\`

- \`discover_mounts\`: discovers mounted filesystems from the current mount table. Virtual filesystems and container overlay mounts are excluded.
- \`storage_paths\`: adds explicit paths to the storage list. These paths are useful for separately mounted data directories.
- \`network_interface\`: leave empty to collect counters for all interfaces, or specify one interface.
- \`docker_enabled\`: Docker monitoring is disabled by default. Enable it only when the process has permission to access the configured socket.

### Service settings

Configure health probes in \`config/services.json\`. Only enabled HTTP/HTTPS services are checked. The application uses finite timeouts, does not follow redirects, and does not retain response bodies.

## Privacy and safety model

- Collectors are read-only.
- Docker inspection uses GET requests only; containers are not started, stopped, restarted, or modified.
- Watchdog output consists of recommendations only. No shell command or recovery action is executed.
- Clipboard shortcuts only copy text; they do not execute commands or change the current shell.
- Host-specific configuration is stored locally in ignored files.
- Metric history remains in bounded memory. Events are also written to the ignored `logs/events.jsonl` file with private file permissions and a bounded backup rotation.
- Network and AI integrations must remain explicitly configured and documented. Local AI is disabled by default and accepts only localhost/loopback endpoints.

## Development status

The core collectors, service probes, health agents, monitoring engine, configuration loader, event history, dashboard pages, clipboard helpers and automatic refresh path are present. The project still requires operator-side testing on the target server, terminal compatibility checks and additional monitoring refinements.

See [docs/architecture.md](docs/architecture.md), [docs/collectors.md](docs/collectors.md), [docs/keyboard-shortcuts.md](docs/keyboard-shortcuts.md), [docs/event-log.md](docs/event-log.md), [docs/ai-provider.md](docs/ai-provider.md) and [docs/server-setup.md](docs/server-setup.md).

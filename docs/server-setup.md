# Linux server setup

This guide describes a neutral installation on a Linux host. It intentionally contains no machine-specific addresses, usernames or service endpoints.

## 1. Install build dependencies

On Ubuntu or Debian:

\`\`\`bash
sudo apt update
sudo apt install --yes git cmake ninja-build g++ libcurl4-openssl-dev
\`\`\`

CMake downloads the pinned FTXUI and nlohmann/json dependencies during configuration.

## 2. Get the repository

\`\`\`bash
git clone https://github.com/Tihomir911/SERVER.HOOD.git
cd SERVER.HOOD
\`\`\`

Keep the working directory at the repository root when launching the application. Local configuration and the event log use paths relative to this directory.

## 3. Create local configuration

\`\`\`bash
cp config/server.example.json config/server.json
cp config/services.example.json config/services.json
\`\`\`

Edit the ignored local files for the host. The server settings support automatic mounted filesystem discovery, extra explicit storage paths, optional network interface filtering, optional Docker socket inspection and optional local Ollama analysis.

Docker and AI are disabled in the example configuration. Enable them only when their local permission and privacy boundaries are understood.

## 4. Build and launch

For a server deployment, use the Release preset:

\`\`\`bash
cmake --preset release
cmake --build --preset release --parallel
./build/release/server-hood
\`\`\`

Run the executable from the repository root so it finds config/server.json and config/services.json and writes the local event history under logs/.

## 5. Use over SSH

The Network page lists active local addresses. Select an address and press C to copy a ready-to-paste SSH command. The Storage page lists mounted filesystems; select a mount and press C to copy a cd command.

Paste copied commands into a separate terminal. SERVER.HOOD never starts SSH or executes the copied command itself.

The dashboard uses OSC 52 for terminal clipboard integration. Some terminal emulators and SSH clients require OSC 52 clipboard access to be enabled. The command remains visible when clipboard access is blocked.

A terminal with at least 80 columns is recommended for the full navigation bar.

## 6. Local files and permissions

The application creates logs/events.jsonl for persistent local event history. It restricts the log directory and file permissions and retains one rotated backup.

The following files are intentionally ignored by Git:

- config/server.json
- config/services.json
- logs/
- local environment and runtime data files

Do not commit hostnames, usernames, IP/MAC addresses, service URLs, credentials, logs or infrastructure inventories.

## 7. First operator review

After building and launching on the target server, verify:

- The hostname and runtime username are correct.
- The displayed local address is reachable from the intended client network.
- The mounted filesystem list includes the intended data volumes.
- The generated cd and SSH commands point to the selected targets.
- Docker data appears only when Docker monitoring is explicitly enabled.
- The event log is created locally and remains outside Git.

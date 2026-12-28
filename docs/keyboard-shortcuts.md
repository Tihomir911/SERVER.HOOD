# Dashboard keyboard shortcuts

SERVER.HOOD uses a full-screen terminal interface.

| Key | Action |
| --- | --- |
| 1 | Overview |
| 2 | Storage |
| 3 | Network |
| 4 | Services |
| 5 | Docker |
| 6 | Agents and watchdog proposals |
| 7 | Events |
| J | Select next mount point or IP address |
| K | Select previous mount point or IP address |
| C | Copy the selected command |
| A | Request an Ollama summary on the Agents page |
| R | Collect a fresh snapshot |
| Q | Exit |

## Storage page

Select a mounted filesystem with J/K. The selected row displays its mount path, source device, filesystem type, capacity and a ready-to-paste cd -- 'path' command. Press C to send that text to the terminal clipboard.

Paste the command into another terminal. It is not executed by SERVER.HOOD and does not change the working directory of the dashboard process.

## Network page

Select an active local IPv4 or IPv6 address with J/K. The selected row displays an SSH command using the current runtime username. Press C to copy it, then paste it into a separate terminal.

The Agents page accepts A to request a one-shot local Ollama summary when ai_enabled is explicitly enabled in config/server.json. It can block the dashboard while the local model responds. AI output is advisory only.

Clipboard support uses OSC 52. Some terminal emulators and SSH clients require clipboard access to be enabled. When clipboard access is unavailable, the generated command stays visible for manual selection.

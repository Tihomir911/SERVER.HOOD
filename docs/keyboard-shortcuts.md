# Dashboard keyboard and mouse shortcuts

SERVER.HOOD uses a full-screen terminal interface. A highlighted `[ Q ] QUIT` control is displayed in the bottom-right corner on every page; click it with the left mouse button to exit.

| Key | Action |
| --- | --- |
| 1 | Overview |
| 2 | Storage |
| 3 | Network |
| 4 | Services |
| 5 | Docker |
| 6 | Agents and watchdog proposals |
| 7 | Events |
| J | Select next mount point, IP address or agent finding |
| K | Select previous mount point, IP address or agent finding |
| C | Copy the selected command |
| A | Request an Ollama summary on the Agents page |
| R | Collect a fresh snapshot |
| Q | Exit |
| Left mouse click on `[ Q ] QUIT` | Exit from any dashboard page |

## Storage page

Select a mounted filesystem with J/K. The scrollable list shows every discovered mount point, a compact usage meter, usage percentage and available capacity. The selected row's details include its source device, filesystem type, total/used/free capacity and a ready-to-paste cd -- 'path' command. Press C to send that text to the terminal clipboard.

Paste the command into another terminal. It is not executed by SERVER.HOOD and does not change the working directory of the dashboard process.

## Network page

Select an active local IPv4 or IPv6 address with J/K. The selected row displays an SSH command using the current runtime username. Press C to copy it, then paste it into a separate terminal. Physical interfaces also show live RX/TX sparklines and current byte rates. Traffic graphs use a zero baseline so idle traffic stays at the bottom of the graph.

The Agents page shows a separate status tile for every registered analysis agent, including its current findings count. The latest findings are listed with descriptions and recommendations. The built-in network-health agent tracks local interface and address changes; it is not a dedicated NetAlertX API monitor. Additional C++ agents can be registered through DashboardController::add_agent().

On the Agents page, J/K scroll the latest findings list while the registered-agent tiles remain visible.

The Agents page accepts A to request a one-shot local Ollama summary when ai_enabled is explicitly enabled in config/server.json. It can block the dashboard while the local model responds. AI output is advisory only.

Clipboard support uses OSC 52. Some terminal emulators and SSH clients require clipboard access to be enabled. When clipboard access is unavailable, the generated command stays visible for manual selection.

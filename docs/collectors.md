# Linux Collectors

SERVER.HOOD keeps collection read-only. Collectors observe host metrics and return structured snapshots; they do not change operating-system or service state.

## Host information

The host collector reads the machine hostname, the effective user name of the SERVER.HOOD process, and uptime from /proc/uptime. These values are obtained at runtime and are not stored in repository configuration.

## System

The system collector reads CPU counters from /proc/stat and memory data from /proc/meminfo. CPU utilization is unavailable until a second sample exists.

## Storage

The storage collector enumerates /proc/self/mounts and inspects discovered mount points with statvfs(2). It records the mount path, source device, filesystem type, total capacity, used capacity, and available capacity.

Common virtual filesystems such as proc, sysfs, tmpfs, cgroup and container overlay mounts are excluded from the disk overview. Explicit paths in local configuration are added if they are not already discovered. Inaccessible paths are reported independently so one failed mount does not hide the rest.

The interface displays a copyable cd -- 'mount-path' command for the selected mount. Copying is handled through the terminal clipboard protocol; SERVER.HOOD does not execute the command.

## Network

The network collector reads byte counters from /proc/net/dev. The first sample contains cumulative counters only. Subsequent samples may include receive and transmit rates.

Active non-loopback local addresses are collected with getifaddrs(3) and displayed by interface. IPv4 entries are ordered before IPv6 entries to make ordinary SSH targets easier to find. The interface displays a copyable SSH command using the runtime username and selected address. It never opens an SSH connection itself.

## Docker

When explicitly enabled in local configuration, the Docker collector sends read-only requests through the configured Unix socket:

- GET /_ping to check daemon availability.
- GET /containers/json?all=1 to list container names, images and states.

The collector does not enumerate container logs, inspect environment variables, execute commands, start, stop, restart, or modify containers. Access to the Docker socket is powerful; only enable it when the operator understands the local permission boundary.

## Service probes

Configured HTTP/HTTPS endpoints are checked with finite timeouts. Redirects are not followed and response bodies are not retained. NetAlertX, Jellyfin and other applications remain external services; SERVER.HOOD can check a configured HTTP/HTTPS health endpoint for them. The current repository does not yet contain a dedicated NetAlertX API agent: the built-in network-health agent only tracks local interface and IP-address changes.

## Errors and privacy

No collector sends metrics to an external service. No host-specific addresses, interface names, mount paths, socket paths, service endpoints or inventories belong in tracked example files. Collection errors are returned as data for the dashboard and event history; they are not silently converted into healthy states.

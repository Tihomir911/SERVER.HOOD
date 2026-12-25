# Linux Collectors

SERVER.HOOD keeps collection read-only. Collectors observe host metrics and return
structured snapshots; they do not change operating-system or service state.

## System

The system collector reads CPU counters from `/proc/stat` and memory data from
`/proc/meminfo`. CPU utilization is unavailable until a second sample exists.

## Storage

The storage collector uses `statvfs(2)` for each configured mount path. Paths
are supplied by local configuration; inaccessible paths are reported separately
so one failed mount does not hide the remaining results.

## Network

The network collector reads byte counters from `/proc/net/dev`. The first sample
contains cumulative counters only. Subsequent samples may include receive and
transmit rates. Interface selection is optional and is never guessed from a
machine-specific default.

## Docker

The Docker collector sends a read-only `GET /_ping` request through a configured
Unix socket. It does not enumerate, start, stop, restart, or modify containers.
The socket path is supplied by local configuration or the collector's neutral
default. Access to the Docker socket is powerful; deployments should grant it
only when the operator explicitly enables Docker monitoring.

## Privacy and failure handling

No collector sends metrics to an external service. No host-specific addresses,
interface names, mount paths, socket paths, container names, or service endpoints
belong in tracked example files. Collection errors are returned as data for the
dashboard and agents to display; they are not silently converted into healthy
states.

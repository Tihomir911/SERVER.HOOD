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

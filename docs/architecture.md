# SERVER.HOOD Architecture

## Design goals

SERVER.HOOD is a local-first monitoring application. Its first responsibility is
to observe and explain the state of a Linux host. It must not silently turn
monitoring into remote administration.

The architecture uses small components with explicit responsibilities:

    Linux host / local APIs
             |
             v
    Collectors -----> Service probes
         |                  |
         +--------+---------+
                  v
          Observation model
                  |
                  v
           Agent coordinator
          /       |        \
      system   service    network
      health   health     analysis
          \       |        /
                  v
              Event stream
                  |
          +-------+--------+
          |                |
        TUI view       Local event history

## Components

### Collectors

Collectors read operating-system metrics such as CPU, memory, storage and
network counters. They should be read-only and return typed data rather than
printing directly to the terminal.

### Service probes

The HTTP service probe checks one configured HTTP or HTTPS endpoint and
returns reachability, health status, response time, HTTP status and an error
description. Requests have a finite timeout and do not follow redirects.
NetAlertX, Jellyfin and other applications remain external services;
SERVER.HOOD observes them through their supported interfaces.

### Agent coordinator

The coordinator owns no agents; it stores non-owning references, so registered
agents must outlive it. It runs each agent against the same observation context
and combines their findings for the dashboard. Exceptions from an individual
agent are converted into warning findings so later agents can still run.

### Agents

Agents consume observations and produce findings. A finding contains a
severity, a short explanation and (when useful) a recommendation.

Initial agents are deterministic and locally testable:
- System health agent: CPU and memory pressure.
- Service health agent: configured endpoint availability, HTTP status and
  slow responses.
- Network agent: interface state and address/configuration changes.

An agent does not execute shell commands or change host configuration.

#### Registering an additional agent

A C++ extension can be registered through
`DashboardController::add_agent(const agents::Agent&)`. The agent instance
must outlive the controller because the coordinator stores a non-owning
reference. Keep `name()` stable and use the same value in each finding's
`source` field. The Agents page builds a separate status tile for every
registered agent and groups its findings by that source name.

### External process agents

External executable agents are not currently supported. The extension API above
runs C++ agent objects inside the SERVER.HOOD process; it does not launch
scripts or binaries, track child-process PIDs, or provide pause/restart controls.
A future process supervisor needs an explicit protocol for exchanging findings,
argument-safe process creation without a shell, bounded shutdown and restart
behavior, and tests for child-process failure. Until that work is implemented,
agent lifecycle controls must not be presented as available functionality.

### AI analysis providers

An optional AI provider can summarize findings on explicit user request. The current Ollama adapter is disabled by default, accepts only loopback endpoints and receives agent findings rather than raw host inventory. Its output is advisory and never controls monitoring or recovery actions.

AI output is advisory. It cannot directly execute tools, run arbitrary
commands, restart services, edit configuration or change network settings.
Provider selection, model endpoint and data sharing must be explicit local
configuration. The application must remain useful when no model is installed
or reachable.

### Watchdogs and recovery

Watchdogs are a separate layer from analysis agents. The first implementation
will report conditions and propose recovery steps only. Any future recovery
executor must require an explicit policy, a visible action record and user
approval. Restart loops and repeated destructive actions must be prevented.

### Dashboard

The TUI is a presentation layer. It displays the large SERVER ASCII header
with SERVER INFRASTRUCTURE AUDIT directly beneath it, followed by system
and service information. Separate pages expose mounted filesystems, local
IP addresses, Docker containers, findings and event history. Clipboard shortcuts
copy suggested shell commands but never execute them. Collectors and agents must not depend on UI code.

## Data flow

1. Collectors and probes gather a snapshot.
2. The coordinator builds an observation context.
3. Agents analyze that context and return findings.
4. Findings are presented in the dashboard, retained in bounded in-memory history and appended to a private local JSONL event log.
5. Optional AI analysis can summarize selected findings without becoming an
   authority for system actions.

## Privacy and failure behavior

- Real hostnames, addresses, tokens, service URLs and inventories stay in
  ignored local configuration files.
- Example configuration contains neutral placeholders only.
- Network/model integrations are opt-in.
- A failed collector or unavailable model must be represented as a status or
  error, not as fabricated healthy data.
- The monitoring path is read-only by default.

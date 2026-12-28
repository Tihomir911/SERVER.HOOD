# Local event log

SERVER.HOOD keeps a bounded in-memory event history for the current session and appends accepted events to a local JSON Lines file:

\`logs/events.jsonl\`

Each line contains a Unix timestamp in milliseconds, severity, source and message. Event records are not sent to any external service.

## Privacy and permissions

- The \`logs/\` directory is created with owner-only permissions when possible.
- The event file is created with owner read/write permissions (0600).
- The file path is ignored by Git.
- Event source and message fields are length-limited before writing.
- The log is rotated when it approaches 2 MiB. One previous file is retained as \`events.jsonl.1\`.
- If disk persistence fails, monitoring continues and the Events page displays a persistence warning.

Events can include host-specific operational details such as interface names or local IP address changes. Keep the log on the monitored host and do not upload it to the public repository.

## Current limitations

The event log is local and append-only. It does not yet support filtering, export, or configurable retention. The in-memory view displays the most recent entries from the current application session; the JSONL file preserves events across restarts.

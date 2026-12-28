# Optional local AI provider

SERVER.HOOD includes an optional Ollama adapter for explaining current agent findings. It is disabled by default.

## Privacy boundary

The provider accepts only an HTTP endpoint whose authority is exactly localhost, 127.0.0.1, or [::1], with an optional valid port. URL userinfo, remote hosts, paths and redirects are not accepted.

A manual request sends the current agent findings (severity, source, title, description and recommendation) to the configured local Ollama instance. Findings can contain operational labels or an address-change description, so enable the feature only when the local model runtime is trusted.

Raw metric history, storage inventories, full service response bodies and Docker environment data are not sent by this adapter. The provider does not read container environments or logs.

## Enable manually

1. Install and start Ollama on the same host as SERVER.HOOD.
2. Ensure the local Ollama API listens on a loopback address.
3. Edit the ignored local file config/server.json:

\`\`\`json
{
  "ai_enabled": true,
  "ai_endpoint": "http://127.0.0.1:11434",
  "ai_model": "your-installed-model",
  "ai_timeout_ms": 10000
}
\`\`\`

4. Open page 6 (Agents) and press A.

Use the exact model name already available in the local Ollama installation. SERVER.HOOD does not download models or enable AI automatically.

## Behavior

- Analysis runs only after the user presses A.
- The configured timeout bounds the request duration.
- The result is displayed as advisory text.
- The adapter does not execute, parse or dispatch shell commands from model output.
- If Ollama is unavailable, the dashboard displays an error and normal monitoring continues.
- The current implementation performs the manual request on the UI event thread, so the interface may pause until the model responds or the timeout expires.

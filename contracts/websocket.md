# PixelForge WebSocket protocol (`v1.0`)

One live WebSocket connection per active editor tab delivers committed project events, lock-state changes and transient presence. All mutations, uploads, downloads, login, admin settings and initial state stay on HTTPS (see [API.md](API.md) and [openapi.yaml](openapi.yaml)). No periodic HTTP refresh loop is used.

JSON message schemas are defined in [schemas/websocket.schema.json](schemas/websocket.schema.json).

## Endpoints, origin check and protocol version

| Environment | URL |
| --- | --- |
| Local development | `ws://localhost:8081/api/v1/ws` |
| Production | `wss://<api-host>/api/v1/ws` |

- **Protocol version:** `"1.0"` (sent optionally in `auth.protocolVersion`, echoed in `auth.ok.protocolVersion`). Unsupported versions receive an `error` event with `UNSUPPORTED_VERSION` and close code `4400`.
- **Origin validation:** Before completing the HTTP Upgrade handshake, the server validates the browser `Origin` header against the configured frontend allowlist. Disallowed origins are rejected before upgrade with no access grant.
- **No tokens in URLs:** Query-string tokens are forbidden and rejected. Credentials are never logged.

## Authentication and lifecycle

1. Client opens the socket (UI state: `Connecting`).
2. Within **5 seconds** (authentication deadline), client sends an `auth` message carrying the opaque session token. Any `subscribe` or other protected message sent before authentication receives `error` (`AUTH_REQUIRED`) and is rejected.
3. On valid session, server responds with `auth.ok` (UI state remains `Connecting` until project `ready`). On invalid/expired token or deadline timeout, server emits `error` (`AUTH_FAILED` or `AUTH_TIMEOUT`) and closes with `4401`.
4. Client sends `subscribe` with `projectId` and `afterRevision`.
5. Server checks membership, establishes a consistent revision boundary, buffers incoming live commits while reading catch-up history, sends missing `operation.committed` events in ascending `revision` order, flushes buffered newer commits, and signals `ready` (UI state: `Live`).
6. If retained history cannot cover `afterRevision`, server emits `resync.required` with `reason: "history_unavailable"`. The client fetches a fresh authorized snapshot over HTTPS and resubscribes from its revision.

## Size limits, heartbeats and backpressure

- **Inbound frame limit:** `64 KiB` (`65536` bytes). Oversized messages receive `error` (`MESSAGE_TOO_LARGE`) and close code `1009`.
- **Outbound buffer:** Bounded per-connection queue (`256` messages or `1 MiB`). Slow consumers are disconnected (`error` `SLOW_CONSUMER`, close `1008`) for resynchronization instead of blocking the single mutation worker.
- **Heartbeats:** Client sends `ping` every `25 s` (server replies `pong`); server closes silent connections after `75 s` (`3 x` heartbeat interval). Reverse proxies must configure idle timeouts longer than the heartbeat interval.
- **Cursor throttling:** `presence.cursor` messages are transient, disposable, throttled client-side (at most `10 Hz`) and never alter document revision.

## Message catalog

All messages are UTF-8 JSON objects matching `additionalProperties: false` in [schemas/websocket.schema.json](schemas/websocket.schema.json).

| `type` | Direction | Schema `$defs` | Purpose / notes |
| --- | --- | --- | --- |
| `auth` | Client → Server | `AuthMessage` | First message; carries session `token` and optional `protocolVersion: "1.0"`. |
| `subscribe` | Client → Server | `SubscribeMessage` | Join project channel and request events after `afterRevision`. |
| `unsubscribe` | Client → Server | `UnsubscribeMessage` | Leave project channel cleanly. |
| `ping` | Client → Server | `PingMessage` | Application heartbeat. |
| `presence.cursor` | Client → Server | `PresenceCursorMessage` | Disposable throttled pointer position. |
| `auth.ok` | Server → Client | `AuthOkEvent` | Confirms authentication, `userId`, `protocolVersion` and `expiresAt`. |
| `ready` | Server → Client | `ReadyEvent` | Signals catch-up complete at `currentRevision` with current `participants`. |
| `operation.committed` | Server → Client | `OperationCommittedEvent` | Durable committed edit broadcast to authorized subscribers including the sender. |
| `resync.required` | Server → Client | `ResyncRequiredEvent` | Tells client to refetch state over HTTPS (`history_unavailable`, `revision_gap`, `slow_consumer`). |
| `presence.joined` | Server → Client | `PresenceJoinedEvent` | Transient participant join notice. |
| `presence.left` | Server → Client | `PresenceLeftEvent` | Transient participant leave notice. |
| `presence.cursor` | Server → Client | `PresenceCursorEvent` | Disposable remote cursor position. |
| `lock.changed` | Server → Client | `LockChangedEvent` | Global read-only lock toggle without exposing other admin settings. |
| `access.revoked` | Server → Client | `AccessRevokedEvent` | Sent immediately when membership is revoked; subscription is terminated. |
| `session.expired` | Server → Client | `SessionExpiredEvent` | Sent when session expires or logs out; connection closes. |
| `pong` | Server → Client | `PongEvent` | Heartbeat reply with optional `serverTime`. |
| `error` | Server → Client | `WsErrorEvent` | Protocol/auth/size/permission error. |

## Verbatim examples

Client subscription (`SubscribeMessage`):

```json
{"type":"subscribe","projectId":"project_001","afterRevision":12}
```

Server broadcast (`OperationCommittedEvent`):

```json
{"type":"operation.committed","projectId":"project_001","operationId":"op_105","revision":13,"actorId":"user_7","delta":{"type":"brightness","layerId":"layer_002","value":25}}
```

## Ordering, deduplication and convergence

- The server publishes `operation.committed` only **after** durable commit and includes the sender.
- The HTTP response and WebSocket event may arrive in either order. Clients deduplicate by `operationId` and `revision` and ignore revisions already applied.
- If a received `revision` is greater than `lastAppliedRevision + 1`, the client requests `GET /api/v1/projects/{id}/changes?after=<lastAppliedRevision>` once (or resubscribes). If `snapshotRequired: true`, refetch the full project/layers/canvas state.
- Raw server files are never transmitted over WebSockets.

## Revocation, expiry and lock handling

- Permissions are rechecked before emitting any protected event.
- On access revocation, logout or session expiry, the server immediately stops forwarding project events, emits `access.revoked` or `session.expired`, and drops the subscription (or socket). The client clears protected views and preserves unsent local edits for user review.
- `lock.changed` broadcasts `{ "type": "lock.changed", "locked": true|false }` to connected clients without exposing admin-only settings.

## Reconnect policy and UI states

- Visible text states: **`Connecting`**, **`Live`**, **`Reconnecting`**, **`Offline`**.
- Capped exponential backoff with jitter: `min(30000 ms, 1000 ms * 2^attempt) * random(0.5, 1.0)`.
- On reconnect, retain unsent local edits, reauthenticate, resubscribe from the last applied revision and require user review for any conflicts (`409` or overlapping changes).

## Close codes

| Code | Meaning |
| --- | --- |
| `1000` | Normal closure (logout / tab closed) |
| `1008` | Policy violation / slow consumer disconnected for resync |
| `1009` | Inbound message exceeded `64 KiB` limit |
| `4400` | Unsupported protocol version |
| `4401` | Authentication failed, timed out or session expired |
| `4403` | Access revoked or forbidden |

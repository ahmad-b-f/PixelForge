# Shared interfaces

Both developers own contract compatibility. Person 2 maintains the provider specifications and JSON Schemas; Person 1 owns the consumer example fixtures under `contracts/examples/` (pending P1 PR).

## Contract index

| Artifact | Purpose | Owner |
| --- | --- | --- |
| [openapi.yaml](openapi.yaml) | OpenAPI 3.1.0 HTTP specification (29 paths / 36 HTTP operations, expanded paths, MIME rules) | P2 |
| [websocket.md](websocket.md) | WebSocket `v1.0` lifecycle, origin check, auth deadline, catch-up and reconnect rules | P2 |
| [API.md](API.md) | Human-readable route inventory, role matrix, ordering, idempotency and 11 admin defaults | P2 |
| [ERRORS.md](ERRORS.md) | HTTP status mapping, `ErrorCode` catalog and privacy guarantees | P2 |
| [VERSIONING.md](VERSIONING.md) | Versioning rules, compatibility policy and PR review order | P2 |
| [schemas/user.schema.json](schemas/user.schema.json) | Safe user summary, registration/login requests and admin user summary | P2 |
| [schemas/session.schema.json](schemas/session.schema.json) | Login session token envelope and logout acknowledgement | P2 |
| [schemas/project.schema.json](schemas/project.schema.json) | Project metadata, sharing/roles, collaborators and asset upload metadata | P2 |
| [schemas/layer.schema.json](schemas/layer.schema.json) | Raster/group layer records, create/update/reorder/merge requests | P2 |
| [schemas/operation.schema.json](schemas/operation.schema.json) | Operation envelope (including strict `brightness` parameters), selection and undo/redo | P2 |
| [schemas/version.schema.json](schemas/version.schema.json) | Snapshots, paginated history, revision catch-up and export jobs | P2 |
| [schemas/config.schema.json](schemas/config.schema.json) | All 11 admin configuration defaults/bounds, metrics and minimal health payload | P2 |
| [schemas/envelope.schema.json](schemas/envelope.schema.json) | Shared `ErrorResponse` and typed success response envelopes | P2 |
| [schemas/websocket.schema.json](schemas/websocket.schema.json) | Client-to-server and server-to-client WebSocket `v1.0` message schemas | P2 |
| `contracts/examples/` | Synthetic HTTP and WebSocket fixtures (not yet merged on this branch) | P1 |

See [../docs/architecture/interfaces.md](../docs/architecture/interfaces.md) for the 15 student C++ DSA header agreements.

## Recommended validation commands and pinned tools

Full OpenAPI and JSON Schema Draft 2020-12 validation requires an external validator (none are preinstalled in this environment yet):

- **Node option (recommended when network/npm is available):** `@redocly/cli@1.25.2` (OpenAPI 3.1 lint) and `ajv-cli@5.0.0` + `ajv-formats@3.0.1` (`--spec=draft2020`).
- **Python option:** `jsonschema>=4.23` and `openapi-spec-validator>=0.7`.

Offline syntax check (parses JSON only; does not validate Draft 2020-12 semantics):

```sh
python -c "import json,pathlib; files=list(pathlib.Path('contracts').rglob('*.json')); assert files, 'No JSON files found'; [json.loads(f.read_text(encoding='utf-8')) for f in files]; print(len(files), 'JSON files parsed')"
git diff --check
```

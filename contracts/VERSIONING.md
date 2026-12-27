# Contract versioning and change ownership

## Active versions

| Surface | Version / dialect | Location |
| --- | --- | --- |
| HTTP API | `/api/v1` (exception: exact `/admin/config`) | [openapi.yaml](openapi.yaml) |
| WebSocket protocol | `"1.0"` (`/api/v1/ws`) | [websocket.md](websocket.md) |
| JSON Schema dialect | Draft 2020-12 (`https://json-schema.org/draft/2020-12/schema`) | `contracts/schemas/*.schema.json` |

## Breaking vs. additive changes

- **Additive (compatible within `v1` / `"1.0"`):** adding a new optional response field, a new endpoint, a new optional query parameter with a safe default or a new WebSocket server event ignored safely by older clients (note: mutation requests remain strict `additionalProperties: false`).
- **Breaking (requires version bump or coordinated cutover):** renaming/removing fields, changing types or enum values, tightening required inputs, altering HTTP status meanings, changing `ErrorCode` values, or modifying WebSocket auth/ordering semantics. Breaking HTTP changes move to `/api/v2`; breaking WebSocket changes bump `protocolVersion` to `"2.0"`.

## Ownership and review workflow

| Path | Owner | Reviewer |
| --- | --- | --- |
| `contracts/openapi.yaml`, `contracts/websocket.md`, `contracts/API.md`, `contracts/ERRORS.md`, `contracts/VERSIONING.md`, `contracts/schemas/**` | Person 2 (Ahmad) | Person 1 |
| `contracts/examples/**` | Person 1 | Person 2 (Ahmad) |
| `contracts/README.md` | Person 2 (coordinator) | Person 1 |
| `docs/architecture/interfaces.md` | Person 2 (coordinator) | Both |

1. Only one developer edits a shared contract file at a time.
2. Provider schema PR merges to `develop` first after P1 review.
3. Consumer fixture PR (`contracts/examples/**`) syncs with `develop`, validates against the merged schemas, and merges after P2 review.
4. Any schema mismatch discovered during validation is corrected by P2 on the provider contract (or by P1 on the fixture when the fixture violates agreed behavior); both sides rerun checks before merging.
5. Never silently relax `additionalProperties: false` or weaken validation rules just to make a failing fixture pass.

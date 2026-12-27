# PixelForge HTTP API guide (`v1`)

Machine-readable specification: [openapi.yaml](openapi.yaml) (OpenAPI 3.1.0, JSON Schema Draft 2020-12). Errors: [ERRORS.md](ERRORS.md). Live events: [websocket.md](websocket.md). Versioning: [VERSIONING.md](VERSIONING.md).

Service routes are prefixed with `/api/v1` except the two exact unprefixed admin configuration routes (`GET /admin/config` and `PUT /admin/config`). All timestamps are UTC RFC 3339 (`date-time`), IDs are opaque strings and project revisions are non-negative integers. Unrecognized fields in mutation payloads are rejected (`additionalProperties: false`).

## Complete route inventory (expanded)

| Method | Path | Auth / Role | Purpose | Max bytes / MIME |
| --- | --- | --- | --- | --- |
| `GET` | `/api/v1/health` | Public | Minimal availability check (no paths/credentials) | JSON |
| `POST` | `/api/v1/auth/register` | Public | Create non-admin account (`role: "user"`) | JSON |
| `POST` | `/api/v1/auth/login` | Public | Issue expiring bearer token + safe user summary | JSON |
| `POST` | `/api/v1/auth/logout` | Authenticated | Invalidate current session | JSON |
| `GET` | `/api/v1/auth/me` | Authenticated | Current user summary and role | JSON |
| `GET` | `/api/v1/projects` | Authenticated | List accessible projects (`scope`, `sortBy`, `sortDir`) | JSON |
| `POST` | `/api/v1/projects` | Authenticated | Create private project with initial layer | JSON |
| `GET` | `/api/v1/projects/search` | Authenticated | Scoped title lookup (excludes others' private projects) | JSON |
| `GET` | `/api/v1/projects/{id}` | Viewer / Editor / Owner | Read project metadata | JSON |
| `PATCH` | `/api/v1/projects/{id}` | Owner | Rename project | JSON |
| `DELETE` | `/api/v1/projects/{id}` | Owner | Delete project | Empty (`204`) |
| `POST` | `/api/v1/projects/{id}/assets` | Editor / Owner | Validate & import PNG/JPEG as layer | `multipart/form-data`, `image/png` or `image/jpeg`, `maxUploadBytes` (default `10485760`) |
| `GET` | `/api/v1/projects/{id}/canvas` | Viewer / Editor / Owner | Download composited revision or authorized layer | `image/png` binary |
| `POST` | `/api/v1/projects/{id}/operations` | Editor / Owner | Apply drawing, adjustment, transform or region op | JSON |
| `POST` | `/api/v1/projects/{id}/selection` | Viewer / Editor / Owner | Compute connected-region mask from seed | JSON |
| `POST` | `/api/v1/projects/{id}/undo` | Editor / Owner | Revision-aware undo | JSON |
| `POST` | `/api/v1/projects/{id}/redo` | Editor / Owner | Revision-aware redo | JSON |
| `GET` | `/api/v1/projects/{id}/layers` | Viewer / Editor / Owner | List layers and groups in panel order | JSON |
| `POST` | `/api/v1/projects/{id}/layers` | Editor / Owner | Create raster layer or group | JSON |
| `PATCH` | `/api/v1/projects/{id}/layers/{layerId}` | Editor / Owner | Update layer properties | JSON |
| `DELETE` | `/api/v1/projects/{id}/layers/{layerId}` | Editor / Owner | Delete layer (keeps final drawable layer) | Empty (`204`) |
| `POST` | `/api/v1/projects/{id}/layers/reorder` | Editor / Owner | Reorder sibling layers | JSON |
| `POST` | `/api/v1/projects/{id}/layers/merge` | Editor / Owner | Normal source-over merge down | JSON |
| `GET` | `/api/v1/projects/{id}/history` | Viewer / Editor / Owner | Paginated operation timeline | JSON |
| `GET` | `/api/v1/projects/{id}/versions` | Viewer / Editor / Owner | Browse snapshots (`from`, `to`, `at`) | JSON |
| `POST` | `/api/v1/projects/{id}/versions` | Editor / Owner | Create named Huffman-compressed snapshot | JSON |
| `POST` | `/api/v1/projects/{id}/restore` | Owner | Restore snapshot as new revision (retains later history) | JSON |
| `POST` | `/api/v1/projects/{id}/share` | Owner | Grant, update or revoke collaborator membership | JSON |
| `GET` | `/api/v1/projects/{id}/collaborators` | Viewer / Editor / Owner | List authorized participants | JSON |
| `GET` | `/api/v1/projects/{id}/changes` | Viewer / Editor / Owner | One-time catch-up (`?after=12`) | JSON |
| `POST` | `/api/v1/projects/{id}/export` | Viewer / Editor / Owner | Enqueue export job (`202 Accepted`) | JSON |
| `GET` | `/api/v1/exports/{jobId}` | Job owner / authorized | Status JSON or binary download via `Accept` header | `application/json`, `image/png` or `image/jpeg` |
| `GET` | `/admin/config` | Admin only | Read all 11 live server settings (exact unprefixed route) | JSON |
| `PUT` | `/admin/config` | Admin only | Atomic update (stays reachable when `locked: true`) | JSON |
| `GET` | `/api/v1/admin/users` | Admin only | User directory and quota counters | JSON |
| `GET` | `/api/v1/admin/metrics` | Admin only | Queue, session, WebSocket and lock metrics | JSON |

## Role permissions matrix

| Action | Viewer | Editor | Owner | Admin (non-member) |
| --- | :---: | :---: | :---: | :---: |
| Read project, layers, canvas, history, versions, collaborators, changes | Yes | Yes | Yes | No |
| Run selection preview (`POST .../selection`) | Yes | Yes | Yes | No |
| Export composite (`POST .../export`) | Yes | Yes | Yes | No |
| Mutate canvas, layers, assets, undo/redo, create version | No (`403`) | Yes | Yes | No |
| Rename/delete project, share/revoke, restore snapshot | No (`403`) | No (`403`) | Yes | No |
| `GET`/`PUT /admin/config`, `/api/v1/admin/*` | No (`403`) | No (`403`) | No (`403`) | Yes |

## Request ordering, idempotency and durability

1. Validate transport bounds and authenticate bearer token **before** enqueueing protected work.
2. Protected mutations enter the bounded student `CircularQueue` served by **one** mutation worker thread. Reads synchronize consistently without blocking writes indefinitely.
3. At execution time, the worker rechecks: identity/session validity, project membership, global `locked` state, rolling quota, `(account, project, operationId)` deduplication and `baseRevision`.
4. **Idempotency:** Same `(account, project, operationId)` with an identical request body returns the prior acknowledgement without applying the edit twice or charging quota again (even after restart). Same ID with a changed body returns `409 OPERATION_ID_CONFLICT`.
5. **Stale revision:** Submitting a different operation against an outdated `baseRevision` returns `409 REVISION_CONFLICT` with `currentRevision`.
6. **Durability:** Recovery data is persisted before returning HTTP acknowledgement or broadcasting `operation.committed` over WebSockets.
7. **Export scheduling:** Export jobs use a separate `MinHeap` priority queue over immutable project revisions; persisted job transitions serialize through the worker.

## Admin configuration defaults and quota rules

Schema: [schemas/config.schema.json](schemas/config.schema.json).

| Key | Initial default | Enforcement |
| --- | ---: | --- |
| `maxWidth` | `4000` px | Creation, upload, resize and rotation |
| `maxHeight` | `4000` px | Same operations after orientation normalization |
| `maxUploadBytes` | `10485760` bytes | Reject excessive uploads before decode (`413`) |
| `maxLayers` | `20` | Add, import and duplicate |
| `maxProjects` | `25` | Owned active documents |
| `maxCollaborators` | `5` | Non-owner grants per project |
| `maxOperations` | `100` | Successful editing mutations per account across projects |
| `windowMinutes` | `60` min | Rolling quota window length |
| `sessionHours` | `24` hr | Session issuance and validation |
| `maxQueuedExports` | `10` | Per-account outstanding export jobs |
| `locked` | `false` | Global read-only application mode (`423`) |

- Only committed editing mutations count once toward `maxOperations`. Previews, reads, heartbeats, subscriptions, deduplicated retries and rejected requests never consume quota.
- Invalid `PUT /admin/config` batches fail atomically (`422`) without changing prior settings. Shrinking limits preserves existing documents. Settings survive restart.

## Canonical shared walkthrough

- Project: `project_001` with drawable layer `layer_002`.
- Roles: owner `user_1`, editor `user_7`, viewer `user_8`.
- `user_7` posts `brightness` `+25` on `layer_002` with `operationId: "op_105"` and `baseRevision: 12` → advances project to revision `13`.
- Repeating `op_105` with the exact same body returns the prior `revision: 13` acknowledgement without reapplying or charging quota.
- Sending a different edit with `baseRevision: 12` after revision `13` fails with `409 REVISION_CONFLICT` (`currentRevision: 13`).
- Sending `op_105` with a changed body fails with `409 OPERATION_ID_CONFLICT`.
- Any mutation by viewer `user_8` fails with `403 FORBIDDEN`.
- A client subscribed with `afterRevision: 12` converges on revision `13` exactly once regardless of whether the HTTP response or WebSocket event arrives first.

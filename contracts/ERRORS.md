# PixelForge error catalog

All non-2xx JSON responses use `ErrorResponse` from [schemas/envelope.schema.json](schemas/envelope.schema.json):

```json
{
  "success": false,
  "data": null,
  "error": {
    "code": "REVISION_CONFLICT",
    "message": "Refresh the project before reapplying this edit.",
    "currentRevision": 13
  }
}
```

Internal exceptions, stack traces, filesystem paths, credentials and bearer tokens are **never** included in error responses or logs.

## HTTP status code and `ErrorCode` mapping

| HTTP | `ErrorCode` | When returned | Retry guidance |
| ---: | --- | --- | --- |
| `400` | `BAD_REQUEST` | Malformed JSON, missing required header/body or unrecognized mutation field | Do not retry unchanged |
| `401` | `UNAUTHORIZED` | Missing or invalid bearer token | Reauthenticate |
| `401` | `SESSION_EXPIRED` | Session passed `expiresAt` or was logged out | Reauthenticate; retain unsent local edits |
| `403` | `FORBIDDEN` | Viewer attempting mutation, non-owner sharing/deleting/restoring, non-admin hitting admin routes | Do not retry |
| `403` | `ACCESS_REVOKED` | Membership revoked before request executed (including queued mutations) | Clear protected view; do not retry |
| `404` | `NOT_FOUND` | Missing resource or project outside caller scope | Do not retry |
| `409` | `CONFLICT` | General resource conflict (for example duplicate username) | Fix conflict before retrying |
| `409` | `REVISION_CONFLICT` | Stale `baseRevision`; includes `currentRevision` | Refresh project and review before reapplying |
| `409` | `OPERATION_ID_CONFLICT` | Reused `operationId` with a different request body | Generate a new `operationId` after review |
| `413` | `PAYLOAD_TOO_LARGE` | Request or image upload exceeds `maxUploadBytes` | Reduce input size |
| `422` | `UNPROCESSABLE_ENTITY` | Valid JSON violating domain bounds (e.g. cycle, invalid filter param, last-layer delete, invalid admin batch); may include `fieldErrors` | Fix reported fields |
| `423` | `APPLICATION_LOCKED` | Admin read-only lock is active (`locked: true`) | Wait for admin unlock; keep unsent edits |
| `429` | `QUOTA_EXCEEDED` | Rolling mutation or export cap hit; includes `Retry-After` header, `retryAfterSeconds`, `remainingOperations`, `quotaResetAt` | Wait until reset before retrying |
| `503` | `QUEUE_SATURATED` | Bounded mutation queue full or shutting down; includes `Retry-After` header | Retry safely with the **same** `operationId` |
| `500` | `INTERNAL_ERROR` | Unexpected server failure | Safe to retry only with the same `operationId` |

## Optional `ErrorDetail` fields

- `currentRevision` (integer ≥ 0): authoritative project revision on `REVISION_CONFLICT`.
- `retryAfterSeconds` (integer ≥ 1): mirrors HTTP `Retry-After` on `429` and `503`.
- `remainingOperations` (integer ≥ 0): remaining edits in the rolling window on `429`.
- `quotaResetAt` (RFC 3339 UTC): earliest time another edit slot opens.
- `fieldErrors` (`[{ field, reason }]`): structured validation failures for `422` (including atomic `PUT /admin/config` rejections).

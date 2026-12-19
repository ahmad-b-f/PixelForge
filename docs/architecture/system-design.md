# PixelForge system design

**Status** Proposed architecture. M01 establishes repository boundaries only.

## Where state lives

| Boundary | Responsibility | Invariant |
| --- | --- | --- |
| Static browser client | Canvas rendering, input, temporary previews and unsent edits | A local preview never advances the saved revision. |
| C++17 service | Authentication, permissions, validation, pixels and revisions | Only one worker commits mutations. Reads see consistent state. |
| Private files | Binary records, pixel blocks, append-only history and rebuildable offset indexes | Recovery can reconstruct every acknowledged change. |

The browser sends commands and images over HTTPS. An authenticated WebSocket per editor tab delivers committed events and transient presence. Presence leaves the document unchanged. No periodic HTTP refresh loop is planned.

## Following one brush stroke

1. The client previews pointer movement locally and submits one completed stroke with its operation ID and base revision.
2. The service checks request bounds and identity before admission to a bounded circular queue. The worker rechecks access and current policy. A matching retry returns its prior result without a second charge. A conflicting edit requires review.
3. The worker validates the layer and revision, applies the accepted operation and makes recovery data durable before acknowledging the change.
4. Authorized subscribers receive the committed revision. A client applies it once even if the HTTP response arrives later. A revision gap triggers catch-up. Unsent edits remain available for review.

## Persistence and recovery

Plan for explicit little-endian fields, length-checked blocks and versioned headers. Keep account, permission, project and layer records separate from pixel data. Rebuild derived indexes on restart and replay committed changes once. Preserve damaged input if recovery cannot be verified. Exact byte layouts and the commit protocol remain undecided.

Student Huffman coding will compress snapshots. Image codecs handle import and export separately. Export jobs refer to immutable revisions and have their own priority order. Account quotas count committed actions across projects. A live administrative lock must also affect queued writes.

See the [deployment plan](../../deployment/README.md) and [test strategy](../../tests/README.md).

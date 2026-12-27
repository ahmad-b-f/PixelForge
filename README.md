# PixelForge

A collaborative raster editor planned for the ITU Lahore BSCS Data Structures and Algorithms final project. The goal is to let two people edit a layered image, recover earlier versions and demonstrate how each student-built data structure affects real editing behavior.

**M01 verified on Windows · 19 December 2026 · M02 provider contracts in progress locally (`p2/m02-contracts`) · 26 December 2026**

Repository configuration, team guidance and foundation checks are available. [M01 record](docs/progress/M01.md) · [M02 record](docs/progress/M02.md) · [Contracts](contracts/README.md) · [DSA interfaces](docs/architecture/interfaces.md) · [Contribution guide](CONTRIBUTING.md) · [Changes](CHANGELOG.md)

**TA approval is unconfirmed.** There is no runnable frontend, CMake target, API, storage format, deployed service or assessed implementation. M02 remains in progress awaiting external schema/OpenAPI CLI checks, P1's `contracts/examples/**` PR and combined verification.

## Planned editing workflow

- Create a private project or import PNG/JPEG. Draw on separate layers, group them and preview transforms or filters before applying.
- Select connected pixels by tolerance, fill or erase a region, then undo an edit or restore a named snapshot.
- Invite viewers or editors, see committed revisions live and recover after a dropped connection.
- Export a composite while retaining editable layers. Administrators will manage live limits, rolling account quotas and a read-only lock.

## Technology and architecture

A static HTML, CSS and JavaScript client will use ES modules and Canvas. A C++17 service built with CMake and tested with CTest will own the saved document. HTTPS carries commands and files. WebSockets carry live changes and presence.

A bounded request queue feeds one mutation worker. Binary records, an append-only log, offset indexes and compressed snapshots provide persistence without a database or browser storage. No application dependencies have been installed. Review library permissions and licenses before selecting transport, image and password libraries.

## Repository guide

| Location | Responsibility |
| --- | --- |
| [frontend](frontend/README.md) | Browser and public asset boundary |
| [backend](backend/README.md) | Service, student components and private storage |
| [contracts](contracts/README.md) | Shared interface review |
| [docs/architecture](docs/architecture/system-design.md) | Proposed edit flow and recovery |
| [docs/progress](docs/progress/M01.md) | Evidence for each started module |
| [tests](tests/README.md) | Verification strategy |
| [scripts](scripts/check-foundation.py) | Read-only repository checks |
| [deployment](deployment/README.md) | Two-machine release plan |
| [.github](.github/pull_request_template.md) | Review checklist |

## Developer setup

Open a terminal at the repository root. Use Git and Python 3.9 or newer. On a fresh checkout only, copy the blank template if local tooling needs it. Keep existing settings intact. Never serve the repository root.

### Windows PowerShell

```powershell
git --version
python --version
if (-not (Test-Path .env)) { Copy-Item .env.example .env }
python scripts/check-foundation.py
```

### Linux shell

```sh
git --version
python3 --version
test -e .env || cp .env.example .env
python3 scripts/check-foundation.py
```

### Future build and preview

Use these commands only once the corresponding entry page, CMake target and tests exist. Use python3 on Linux. The planned local service port is 8081.

```sh
python -m http.server 8080 --bind 127.0.0.1 --directory frontend
```

```sh
cmake -S backend -B backend/build
cmake --build backend/build --config Debug
ctest --test-dir backend/build -C Debug --output-on-failure
```

## Team workflow

**Person 1 (P1)** owns frontend development, browser tests, frontend deployment and seven student components with their tests. **Person 2 (P2)** owns the remaining backend, binary persistence, service tests, backend deployment and eight student components with their tests.

Both review contracts, integration results, documentation and viva preparation. After the initial commit, branch from develop using `frontend/`, `backend/`, `dsa/`, `fix/` or `release/`. Merge reviewed work into develop and promote stable releases to main. Coordinate one editor per shared change.

## Planned student components

Paths are relative to `backend/src/dsa/`. None of these files exist yet.

| # | Proposed source | Owner | Feature |
| --- | --- | --- | --- |
| 1 | `arrays/PixelMatrix.hpp` | P1 | RGBA pixel access on a non-square image |
| 2 | `stack/Stack.hpp` | P1 | Undo and redo a stroke |
| 3 | `queue/CircularQueue.hpp` | P2 | Order mutations through one worker |
| 4 | `sorting/MergeSort.hpp` | P1 | Sort project titles or modification times |
| 5 | `heap/MinHeap.hpp` | P2 | Prioritize pending exports |
| 6 | `linked-list/DoublyLinkedList.hpp` | P1 | Reorder drawable layers |
| 7 | `tree/TreeTraversal.hpp` | P1 | Render nested groups in panel order |
| 8 | `bst/BST.hpp` | P2 | Find all projects with a given title |
| 9 | `avl/AVLTree.hpp` | P2 | Look up projects by ID |
| 10 | `hashing/HashTable.hpp` | P2 | Resolve accounts and sessions |
| 11 | `graph/BFS.cpp` | P1 | Select a contiguous region with the magic wand |
| 12 | `graph/DFS.cpp` | P1 | Erase a connected region |
| 13 | `compression/Huffman.cpp` | P2 | Compress and restore snapshots |
| 14 | `bloom-filter/BloomFilter.cpp` | P2 | Reject absent assets before exact lookup |
| 15 | `skip-list/SkipList.hpp` | P2 | Jump to a version by timestamp and revision |

## Module tracker

Evidence links appear when work starts. Verification applies only to the scope of that row.

| ID | Module | Lead | State | Evidence | Next action |
| --- | --- | --- | --- | --- | --- |
| M01 | Repository foundation and private context | Both | verified | [Checks](docs/progress/M01.md) | Record TA decision |
| M02 | Shared contracts and test fixtures | Both | in progress | [Contracts](docs/progress/M02.md) | Review P2 contracts, merge P1 examples and cross-validate |
| M03 | Frontend shell and mock transport | P1 | pending | — | Exercise screen states against M02 fixtures |
| M04 | C++ service foundation | P2 | blocked | [Service](docs/progress/M04.md) | Run M04 tests in an unblocked environment and install CMake/Boost |
| M05 | Binary storage and recovery primitives | P2 | pending | — | Round-trip records and reopen a log |
| M06 | Ordered request execution | P2 | pending | — | Check FIFO wraparound and saturation |
| M07 | Accounts, sessions and access checks | P2 | pending | — | Verify expiry, logout and restart |
| M08 | Sign-in and dashboard experience | P1 | pending | — | Connect sign-in and label project mocks |
| M09 | Project lifecycle, search and sort | P2 + P1 sorting | pending | — | Test duplicate titles and account isolation |
| M10 | Pixel document and asset import | P1 + P2 | pending | — | Reopen known PNG and JPEG inputs |
| M11 | Canvas workspace and viewport | P1 | pending | — | Verify coordinates across zoom levels |
| M12 | Revisioned edit service | P2 | pending | — | Retry one edit after restart |
| M13 | Drawing and annotation tools | P1 + P2 handlers | pending | — | Verify stroke cancellation and replay |
| M14 | Layer management and compositing | P1 + P2 storage | pending | — | Check order, opacity and locks |
| M15 | Layer hierarchy and merge | P1 | pending | — | Reject cycles and compare merged pixels |
| M16 | Image geometry | Both | pending | — | Rotate a non-square image four times |
| M17 | Adjustment and filter pipeline | Both | pending | — | Compare preview, cancel and commit |
| M18 | Undo, redo and activity history | P1 stacks + P2 journal | pending | — | Check divergent edits and concurrent undo |
| M19 | Live configuration and account quotas | P2 | pending | — | Enforce eleven settings across restart |
| M20 | Administration interface | P1 | pending | — | Check lock propagation and role denial |
| M21 | Sharing and permissions | P2 + P1 dialog | pending | — | Revoke access during queued work |
| M22 | Live WebSocket collaboration and convergence | Both | pending | — | Reconnect two clients and compare revisions |
| M23 | Connected-region selection | P1 | pending | — | Select one of two equal-color islands |
| M24 | Connected-region eraser | P1 | pending | — | Compare traversal masks and undo erase |
| M25 | Export scheduling and downloads | P2 + P1 dialog | pending | — | Verify stable priority and frozen output |
| M26 | Compressed project snapshots | P2 | pending | — | Decode layered snapshots byte for byte |
| M27 | Asset membership and version navigation | P2 | pending | — | Check false positives and timestamp ties |
| M28 | Restore, replay and full restart verification | Both | pending | — | Restore into a new revision and restart |
| M29 | Integrated quality and load testing | Both | pending | — | Reconcile edits from 30 concurrent accounts |
| M30 | Two-machine release and course handoff | Both | pending | — | Verify hosts, backups and demonstration |

## Testing and deployment

Start with student unit tests and isolated browser and service checks. Follow with live integration, recovery, accessibility and simultaneous use by at least 30 authenticated accounts. Compare committed operation IDs and final revisions after restart.

The release target is one HTTPS static host and a separate HTTPS/WSS API host with private persistent storage. Neither host has been provisioned.

## Course requirements and assistance

Students must write their own assessed implementations using course-permitted primitives. Standard containers, sorting functions and libraries cannot substitute for assessed work. Items 11–15 await course coverage. Both developers must understand all fifteen. License selection remains with the owners.

AI assisted with M01 repository setup, documentation and verification script, M02 contract schemas and guides, and M04 C++17 service foundation scaffolding. No assessed algorithms were generated.

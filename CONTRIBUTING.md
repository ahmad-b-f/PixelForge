# Working together

## Start a module

1. Check the branch, local edits and recent history. Read the [tracker](README.md), the relevant progress records and affected tests. Confirm the module prerequisites and course permission.
2. Agree on one lead, the files each person will touch, observable behavior and the failure cases. Record a blocker if a required student component is missing.
3. After an authorized initial commit on `main`, create `develop` from that baseline once. Start each topic branch from current `develop`. Use `frontend/`, `backend/`, `dsa/`, `fix/` or `release/` followed by a short lowercase name such as `frontend/m03-navigation`.

## Ownership and integration

Person 1 owns browser code, browser tests and frontend deployment. Person 2 owns service code, storage, service tests and backend deployment. The [DSA table](README.md) overrides backend ownership for each listed component and its tests.

Both review shared contracts, integration evidence and architecture. Assign one editor per shared file change. Coordinate overlapping README edits before starting. Add real GitHub handles to CODEOWNERS when available, listing broad ownership before narrower exceptions.

Once contracts are agreed, Person 1 can exercise named fixtures while Person 2 runs service checks independently. Review interface changes together before either side relies on them. Check both clients and service behavior against the same examples, then repeat with live transport. Record which results used mocks.

## Naming and layout

- Use lowercase hyphenated directory names and browser filenames. Keep standard entry names such as CMakeLists.txt and README.md.
- Use PascalCase C++ types and matching .hpp and .cpp filenames. Keep templates visible in headers. Use lowerCamelCase for functions and variables.
- Use UTF-8, LF and spaces per .editorconfig. Name module records M01.md through M30.md as work starts.

## Review and release

Update only the relevant tracker row and reference sections. In the module record include owner, date, branch, status, dependencies, decisions, changed paths, interface effects, demonstration commands, actual results, remaining work and next action.

Inspect `git status --short`, stage explicit public paths only when authorized, then review `git diff --cached`. Never force-add ignored files. Use scoped messages such as `docs(repo): record foundation checks`. Push only authorized branches. Review topic changes into develop and promote verified releases to main. Never force-push shared branches.

Resolve conflicts by retaining both owners' evidence and rerunning affected checks. Keep credentials and private data out of reviews, logs and artifacts. Each student writes and tests their assigned assessed work. Both must be able to explain all fifteen components.

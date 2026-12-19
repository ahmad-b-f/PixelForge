# C++ workspace

Person 2 owns the service, binary storage and build. Person 1 owns the seven components and corresponding tests identified in the [project map](../README.md).

No CMake target exists yet. After approval, keep generated files in `backend/build/` and application state in private `backend/data/`. Use a separate temporary directory for test data. A diagnostic executable alone will establish compiler compatibility only.

Keep transport types out of student headers. Agree on lifetime, failure and ownership before connecting a component to a service.

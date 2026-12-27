# C++ workspace

Person 2 owns the service, binary storage and build. Person 1 owns the seven components and corresponding tests identified in the [project map](../README.md).

Keep generated files in `backend/build/` and application state in private `backend/data/`. Use a separate temporary directory for test data. Keep transport types out of student headers.

## M04 service foundation layout

- `CMakeLists.txt` — C++17 build defining `pixelforge_core`, `pixelforge_server` and `pixelforge_m04_tests` (optional Boost/Beast and `nlohmann/json` detection).
- `.env.example` — sanitized host, port (`8081`), allowed origins, body/header limits, timeout and lock defaults.
- [third_party/README.md](third_party/README.md) — proposed pinned dependencies and MSYS2 UCRT64 install command.
- `src/core/` — `Constants.hpp`, `Errors.hpp`, `Config.hpp/.cpp`, `Logger.hpp/.cpp`, `Application.hpp/.cpp`.
- `src/middleware/` — `CorsMiddleware.hpp/.cpp` (strict exact allowlist, no `*`), `ValidationMiddleware.hpp/.cpp` (method/path/traversal, body size, strict JSON syntax check).
- `src/server/` — `Request.hpp`, `Response.hpp`, `Router.hpp/.cpp`, `HttpServer.hpp/.cpp` (bounded Winsock2/POSIX HTTP/1.1 foundation transport).
- `src/main.cpp` — CLI entry supporting `--help`, `--check-config` and clean signal shutdown; exposes `GET /api/v1/health` only.
- `tests/api/m04_foundation_test.cpp` — unit and loopback TCP integration tests.

## Build and test commands

### Standard CMake / CTest (once CMake and CTest are installed)

```sh
cmake -S backend -B backend/build
cmake --build backend/build --config Debug
ctest --test-dir backend/build -C Debug --output-on-failure
```

### Windows MSYS2 UCRT64 `g++` fallback

On Windows machines where another `PATH` entry shadows MinGW DLLs (causing `cc1plus.exe` exit `0xC0000139`), prepend `D:\ucrt64\bin` before invoking `g++`:

```powershell
$env:PATH = "D:\ucrt64\bin;" + $env:PATH
g++ -std=c++17 -Wall -Wextra -Wpedantic -Ibackend/src `
  backend/src/core/Config.cpp backend/src/core/Logger.cpp backend/src/core/Application.cpp `
  backend/src/middleware/CorsMiddleware.cpp backend/src/middleware/ValidationMiddleware.cpp `
  backend/src/server/Router.cpp backend/src/server/HttpServer.cpp `
  backend/src/main.cpp -lws2_32 -o backend/build/pixelforge_server.exe
g++ -std=c++17 -Wall -Wextra -Wpedantic -Ibackend/src `
  backend/src/core/Config.cpp backend/src/core/Logger.cpp backend/src/core/Application.cpp `
  backend/src/middleware/CorsMiddleware.cpp backend/src/middleware/ValidationMiddleware.cpp `
  backend/src/server/Router.cpp backend/src/server/HttpServer.cpp `
  backend/tests/api/m04_foundation_test.cpp -lws2_32 -o backend/build/pixelforge_m04_tests.exe
.\backend\build\pixelforge_m04_tests.exe
```

Note: runtime tests require an environment that allows executing locally compiled unsigned binaries. On the current Windows host, Windows Application Control blocked running `backend/build/pixelforge_m04_tests.exe`. See [M04 progress record](../docs/progress/M04.md).

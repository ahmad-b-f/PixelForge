# Proposed backend dependencies

Verify course permission before bundling or relying on any external library. None of these libraries substitute for the 15 student-implemented data structures and algorithms listed in `docs/architecture/interfaces.md`.

| Library | Pinned target | License | Planned module / purpose | Current status |
| --- | --- | --- | --- | --- |
| Boost (Beast + Asio) | `1.86.0` | BSL-1.0 | M04/M22 HTTP and WebSocket transport | Not installed on current Windows machine |
| `nlohmann/json` | `3.11.3` | MIT | Message serialization/parsing | Not installed on current Windows machine |
| `libpng` / `libjpeg-turbo` (or `stb_image`) | TBD after TA review | zlib / BSD / MIT | M10/M25 image decode/encode (never Huffman credit) | Deferred to M10 |
| `libsodium` or `argon2` | TBD after TA review | ISC / CC0 / Apache-2.0 | M07 Argon2id password hashing and CSPRNG | Deferred to M07 |

## Local installation on Windows (MSYS2 UCRT64)

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-boost mingw-w64-ucrt-x86_64-nlohmann-json
```

Until Boost and `nlohmann/json` are installed, `backend/CMakeLists.txt` and the standalone `g++` build compile with the native C++17 Winsock2/POSIX HTTP/1.1 foundation transport and built-in strict JSON syntax validator. WebSocket upgrades (`/api/v1/ws`) remain deferred until Boost.Beast is available in M22.

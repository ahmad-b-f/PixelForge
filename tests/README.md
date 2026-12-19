# Verification

Run `python scripts/check-foundation.py` from the repository root with Git and Python 3.9+ available. On Linux use python3. The check reads repository metadata and public text files. It does not start a server or alter the index.

## Planned coverage

| Owner | Check | Evidence |
| --- | --- | --- |
| Component owner | Student unit tests | Empty, boundary, repeated and invalid operations, expected output and complexity |
| Person 1 | Browser interactions | Keyboard, touch, narrow layouts, focus and pixel coordinates at different zoom levels |
| Person 2 | Headless service and recovery | Authorization failures, saturation, duplicate edits, truncated logs and restart with a temporary data root |
| Both | Integrated editing | Compare pixels on small non-square images and verify two clients converge after a disconnect |
| Both | Load and release | At least 30 simultaneous authenticated accounts, unique committed operations, latency and state after restart |

Record commands and observed failures alongside successes. Label mock results explicitly. A build with zero discovered tests gives no application test evidence.

# Student C++ DSA interface agreements

**Status:** M02 header agreements only. **None of the files under `backend/src/dsa/` exist yet.** Students must write their own implementations using course-permitted primitive storage only (no STL `stack`, `queue`, `priority_queue`, `list`, `sort`, `map`, `set`, `unordered_map`, or third-party compression libraries substituting assessed work).

## Global module boundary rules

- No HTTP, WebSocket, JSON, filesystem or logging headers inside `backend/src/dsa/`.
- Use value semantics and RAII. **No raw owning pointers** cross module boundaries.
- Keep template definitions visible in `.hpp` headers. Use `.hpp`/`.cpp` pairs for non-template classes.
- Document actual call site, measured complexity, alternative considered and viva edge case as each component is integrated.
- Assessed items **11–15** are scheduled after their course coverage.
- All paths below are relative to `backend/src/dsa/`.

## Summary table (7 P1 · 8 P2)

| # | Path | Owner | Module target | Status |
| ---: | --- | :---: | --- | --- |
| 1 | `arrays/PixelMatrix.hpp` | P1 | M10 | agreed (not implemented) |
| 2 | `stack/Stack.hpp` | P1 | M18 | agreed (not implemented) |
| 3 | `queue/CircularQueue.hpp` | P2 | M06 | agreed (not implemented) |
| 4 | `sorting/MergeSort.hpp` | P1 | M09 | agreed (not implemented) |
| 5 | `heap/MinHeap.hpp` | P2 | M25 | agreed (not implemented) |
| 6 | `linked-list/DoublyLinkedList.hpp` | P1 | M14 | agreed (not implemented) |
| 7 | `tree/TreeTraversal.hpp` | P1 | M15 | agreed (not implemented) |
| 8 | `bst/BST.hpp` | P2 | M09 | agreed (not implemented) |
| 9 | `avl/AVLTree.hpp` | P2 | M09 | agreed (not implemented) |
| 10 | `hashing/HashTable.hpp` | P2 | M07 | agreed (not implemented) |
| 11 | `graph/BFS.hpp/.cpp` | P1 | M23 | agreed (after coverage) |
| 12 | `graph/DFS.hpp/.cpp` | P1 | M24 | agreed (after coverage) |
| 13 | `compression/Huffman.hpp/.cpp` | P2 | M26 | agreed (after coverage) |
| 14 | `bloom-filter/BloomFilter.hpp/.cpp` | P2 | M27 | agreed (after coverage) |
| 15 | `skip-list/SkipList.hpp` | P2 | M27 | agreed (after coverage) |

---

## 1. `arrays/PixelMatrix.hpp` (P1)
- **Public types & methods:** `struct Rgba { std::uint8_t r, g, b, a; };` · `class PixelMatrix` with `PixelMatrix(std::size_t width, std::size_t height, Rgba fill = {0,0,0,0})`, `width()`, `height()`, `inBounds(x, y)`, `at(x, y)` (checked, mutable/const), `get(x, y)` (const), `set(x, y, px)`, `fill(px)`, `rawBytes()` (read-only contiguous RGBA8 span/pointer + byte length).
- **Ownership & lifetime:** Owns contiguous row-major `width * height * 4` byte buffer (permitted dynamic array). Copyable and movable; callers never hold owning pointers.
- **Failure behavior:** Check `width * height * 4` overflow before allocation; throw `std::overflow_error` or `std::invalid_argument` on zero/overflow dimensions and `std::out_of_range` on out-of-bounds `(x, y)`.
- **Complexity target:** `O(1)` pixel access; `O(w * h)` construct/fill; `O(w * h)` bytes memory.
- **Integration call site:** Layer raster buffers, image import/export and compositing (`M10`, `M13`–`M17`, `M23`–`M24`).
- **Test edge cases:** Non-square `3 x 5` matrix, `(0, 0)` and last pixel `(w-1, h-1)`, negative/out-of-bounds coordinates, overflow guard.

## 2. `stack/Stack.hpp` (P1)
- **Public types & methods:** `template <typename T> class Stack` with `push(const T&)`, `push(T&&)`, `pop()` (returns `bool` or throws on empty — document choice; prefer `std::optional<T> pop()` or `bool tryPop(T&)`), `top()` (const/mutable), `empty()`, `size()`, `clear()`.
- **Ownership & lifetime:** Owns elements by value; supports move-only payloads if implemented with dynamic array/nodes.
- **Failure behavior:** `top()` on empty throws `std::underflow_error`; `tryPop`/`pop` on empty fails safely without UB.
- **Complexity target:** Amortized `O(1)` push, `O(1)` pop/top/empty; `O(n)` memory.
- **Integration call site:** Undo and redo stacks in `UndoRedoManager` (`M18`).
- **Test edge cases:** Empty stack pop/top, push-pop-push sequence, clearing redo stack on divergent edit, bounded memory trimming.

## 3. `queue/CircularQueue.hpp` (P2)
- **Public types & methods:** `template <typename T> class CircularQueue` with `explicit CircularQueue(std::size_t capacity)`, `bool tryPush(T&& value)`, `bool tryPop(T& out)`, `size()`, `capacity()`, `empty()`, `full()`.
- **Ownership & lifetime:** Fixed-capacity ring buffer allocated once at construction; thread safety provided externally by `RequestQueue` mutex/condition_variable.
- **Failure behavior:** Returns `false` when full (`tryPush`) or empty (`tryPop`) without dropping queued items or overflowing indices. Throws `std::invalid_argument` if `capacity == 0`.
- **Complexity target:** Strict `O(1)` push and pop; `O(capacity)` memory.
- **Integration call site:** Single mutation worker request admission (`RequestQueue`, `M06`, `M12`).
- **Test edge cases:** FIFO ordering through multiple index wraparounds, full rejection (maps to HTTP `503 QUEUE_SATURATED`), empty pop, capacity `1`, drain-on-shutdown.

## 4. `sorting/MergeSort.hpp` (P1)
- **Public types & methods:** `template <typename T, typename Compare> void mergeSort(T* data, std::size_t count, Compare less);` (or overload accepting project's `DynamicArray<T>&`).
- **Ownership & lifetime:** Operates in place on caller-owned contiguous buffer using a temporary scratch buffer released before return.
- **Failure behavior:** Handles `count == 0` and `count == 1` as no-ops; must remain **stable** when comparator reports equivalence.
- **Complexity target:** `O(n log n)` worst, average and best time; `O(n)` auxiliary memory.
- **Integration call site:** Project dashboard sorting by title or `updatedAt` with deterministic ID tie-breaker (`M09`).
- **Test edge cases:** Empty, single-element, already sorted, reverse sorted, duplicate titles and identical timestamps preserving stable deterministic ties.

## 5. `heap/MinHeap.hpp` (P2)
- **Public types & methods:** `template <typename T, typename Compare> class MinHeap` with `push(T value)`, `bool tryPop(T& out)`, `const T& peek() const`, `size()`, `empty()`, `clear()`.
- **Ownership & lifetime:** Owns binary-heap array by value.
- **Failure behavior:** `peek()` on empty throws `std::underflow_error`; `tryPop()` returns `false` on empty.
- **Complexity target:** `O(log n)` push/pop, `O(1)` peek; `O(n)` memory.
- **Integration call site:** Export priority scheduler (`ExportScheduler`, `M25`) keyed by `(priority, submissionSeq)` so equal priorities preserve FIFO order.
- **Test edge cases:** Equal-priority tie breaking by sequence number, ascending/descending insert order, single-element pop, empty peek/pop.

## 6. `linked-list/DoublyLinkedList.hpp` (P1)
- **Public types & methods:** `template <typename T> class DoublyLinkedList` with opaque `NodeId` / handle `Node*` (non-owning), `pushFront`, `pushBack`, `insertBefore`, `insertAfter`, `remove(handle)`, `moveBefore(handle, target)`, `moveAfter(handle, target)`, `front()`, `back()`, `size()`, `empty()`, forward/reverse iteration.
- **Ownership & lifetime:** List owns all nodes internally and frees them in destructor (Rule of Five). Handles become invalid only after removal of that node; moving preserves stable handles.
- **Failure behavior:** Removing/moving an invalid or null handle returns `false` without corrupting links.
- **Complexity target:** `O(1)` insert/remove/move given valid handle; `O(n)` search; `O(n)` memory.
- **Integration call site:** Stable layer ordering inside `LayerManager` (`M14`).
- **Test edge cases:** Remove first, middle, last and sole node; move head to tail and tail to head; verify `prev`/`next` symmetry after every operation.

## 7. `tree/TreeTraversal.hpp` (P1)
- **Public types & methods:** Student-built general N-ary group tree node (`GroupTreeNode` holding stable `layerId`, `kind`, `visible`, ordered child list) plus `traversePanelOrder(root, visitor)` and `traverseRenderOrder(root, visitor)` respecting hidden ancestors.
- **Ownership & lifetime:** Tree owns child nodes via RAII; visitors receive `const` references only and never mutate structure during traversal.
- **Failure behavior:** `reparent(nodeId, newParentId)` rejects self-parenting or moving a node into its own descendant (cycle guard) with `false` and leaves the tree unchanged.
- **Complexity target:** `O(V)` traversal; `O(h)` auxiliary stack (iterative or bounded depth).
- **Integration call site:** Layer panel hierarchy, nested visibility suppression and render stack ordering (`M15`).
- **Test edge cases:** Nested groups, hidden parent suppressing visible child in render pass while keeping it in panel pass, cycle rejection leaving structure intact.

## 8. `bst/BST.hpp` (P2)
- **Public types & methods:** `template <typename Key, typename Value> class BST` supporting duplicate keys (each node stores key + list/chain of values or composite `(key, uniqueId)`), `insert(key, value)`, `findAll(key)` returning dynamic array of matches, `remove(key, predicateOrId)`, `contains(key)`, `size()`.
- **Ownership & lifetime:** Owns all tree nodes with Rule of Five; returns value copies or non-owning handles valid while unmodified.
- **Failure behavior:** Removing a missing key returns `false`; duplicate titles never overwrite earlier entries.
- **Complexity target:** `O(log n)` average, `O(n)` worst (unbalanced); `O(n)` memory.
- **Integration call site:** Project search by normalized title (`ProjectSearch`, `M09`), always filtered afterward by caller authorization scope.
- **Test edge cases:** Duplicate project titles with distinct IDs, deleting one duplicate without losing others, rename (remove old key + insert new key), empty tree search.

## 9. `avl/AVLTree.hpp` (P2)
- **Public types & methods:** `template <typename Key, typename Value> class AVLTree` with `insert(key, value)`, `const Value* find(const Key&) const`, `Value* find(const Key&)`, `bool remove(const Key&)`, `int height() const`, `size()`, `empty()`, `clear()`, and test helper `isBalanced()` checking `|balanceFactor| <= 1`.
- **Ownership & lifetime:** Owns nodes with Rule of Five; `find` pointers are non-owning and invalidated by subsequent mutations.
- **Failure behavior:** Duplicate key update policy explicitly documented (reject insert or upsert); removing absent key returns `false`.
- **Complexity target:** Guaranteed `O(log n)` insert, find and remove; `O(n)` memory.
- **Integration call site:** Direct project lookup by `projectId` (`ProjectIndex`, `M09`).
- **Test edge cases:** Ascending and descending sorted inserts (all 4 rotation cases: LL, RR, LR, RL), delete causing rebalancing, height bound check after every mutation.

## 10. `hashing/HashTable.hpp` (P2)
- **Public types & methods:** `template <typename Key, typename Value> class HashTable` (explicit collision handling — chaining or open addressing with tombstones — plus automatic rehashing when load factor exceeds threshold), `insert(key, value)`, `find(key)`, `remove(key)`, `contains(key)`, `size()`, `bucketCount()`, `loadFactor()`, `rehash(newCapacity)`.
- **Ownership & lifetime:** Owns internal bucket table and entries with Rule of Five; pointers returned by `find` may invalidate on `rehash`.
- **Failure behavior:** Missing lookup returns `nullptr`; duplicate key insert either updates or returns `false` per documented policy; never logs keys or values (may hold session token digests).
- **Complexity target:** Expected `O(1)` insert/find/remove, `O(n)` worst-case or rehash; `O(n + buckets)` memory.
- **Integration call site:** Account lookup by normalized username and active session lookup by token digest (`M07`).
- **Test edge cases:** Forced hash collisions, delete-then-lookup across collision chain/tombstones, automatic rehash preserving all entries, lookup after restart rebuild.

## 11. `graph/BFS.hpp/.cpp` (P1 — after course coverage)
- **Public types & methods:** `struct RegionMask { std::size_t width, height, selectedCount; /* bounded bit/byte mask */ };` · `RegionMask selectConnectedBFS(const PixelMatrix& image, std::size_t seedX, std::size_t seedY, std::uint8_t tolerance, int connectivity);`
- **Ownership & lifetime:** Borrows `const PixelMatrix&` read-only; returns owning `RegionMask` by value. Uses student queue (no `std::queue`).
- **Failure behavior:** Rejects out-of-bounds seed or `connectivity` not in `{4, 8}` with `std::invalid_argument`. Distance measured strictly against the **original seed** RGBA value; transparent pixels handled explicitly per contract.
- **Complexity target:** `O(w * h)` time and `O(w * h)` auxiliary memory.
- **Integration call site:** Magic wand selection and flood fill preview (`M23`).
- **Test edge cases:** Two equal-color islands separated by a border, 4- vs 8-neighbor diagonal jump, corner/edge seeds, `tolerance = 0` and `255`.

## 12. `graph/DFS.hpp/.cpp` (P1 — after course coverage)
- **Public types & methods:** `RegionMask selectConnectedDFS(const PixelMatrix& image, std::size_t seedX, std::size_t seedY, std::uint8_t tolerance, int connectivity);`
- **Ownership & lifetime:** Borrows `const PixelMatrix&` read-only; returns owning `RegionMask` by value. **Must be iterative** using student `Stack` (no call-stack recursion) so large uniform images cannot overflow the thread stack.
- **Failure behavior:** Identical seed/tolerance/connectivity contract to `selectConnectedBFS`.
- **Complexity target:** `O(w * h)` time and `O(w * h)` auxiliary memory.
- **Integration call site:** Connected-region erase preview and commit (`M24`).
- **Test edge cases:** Identical membership set to BFS on shared fixtures, large uniform image (e.g. `1024 x 1024`) without stack overflow, locked/hidden layer rejection upstream.

## 13. `compression/Huffman.hpp/.cpp` (P2 — after course coverage)
- **Public types & methods:** `struct HuffmanArchive { /* serialized frequency/code metadata, originalBytes, validBitLength, packed bitstream, checksum */ };` · `HuffmanArchive encodeHuffman(const std::uint8_t* data, std::size_t len);` · `bool decodeHuffman(const HuffmanArchive& archive, /* out buffer */ std::vector<std::uint8_t>& out, std::string& error);`
- **Ownership & lifetime:** Pure value-returning byte codecs; zero file I/O inside `compression/`.
- **Failure behavior:** Must safely handle `len == 0` (empty), single unique symbol input, truncated bitstream, invalid `validBitLength`, mismatched `originalBytes` and corrupted header metadata (returns `false` with safe message, never crashes or over-allocates).
- **Complexity target:** `O(n + k log k)` encode, `O(n + k)` decode (`k <= 256` byte alphabet); `O(n + k)` memory.
- **Integration call site:** Named snapshot persistence in `archives.bin` (`M26`). PNG/JPEG codecs do **not** satisfy Huffman credit.
- **Test edge cases:** Empty input, single-symbol repeated input, skewed vs uniform bytes, byte-for-byte round trip, bit-flip/truncated archive rejection.

## 14. `bloom-filter/BloomFilter.hpp/.cpp` (P2 — after course coverage)
- **Public types & methods:** `class BloomFilter` with `BloomFilter(std::size_t bitCount, std::size_t hashCount)`, `add(const std::string& key)`, `bool mightContain(const std::string& key) const`, `clear()`, `serializeBytes()`, `deserializeBytes(...)`.
- **Ownership & lifetime:** Owns compact bit array; rebuildable from authoritative `assets.bin` on startup.
- **Failure behavior:** Rejects `bitCount == 0` or `hashCount == 0`; **false negatives are impossible** for added keys; every positive **must** be verified against exact asset index and permissions.
- **Complexity target:** `O(k)` insert and query (`k = hashCount`); `O(m / 8)` bytes memory.
- **Integration call site:** Negative asset-ID fast reject before exact index lookup (`AssetIndex`, `M27`).
- **Test edge cases:** Zero false negatives across all inserted IDs, definitely-absent rejection, forced false positive still gated by exact lookup and permissions, rebuild equality after restart.

## 15. `skip-list/SkipList.hpp` (P2 — after course coverage)
- **Public types & methods:** `struct VersionKey { std::int64_t timestampUtcMs; std::uint64_t revision; };` (total order: timestamp ascending, revision ascending tie-breaker) · `template <typename Key, typename Value> class SkipList` with `insert(key, value)`, `findExact(key)`, `findAtOrBefore(key)`, `rangeQuery(fromKey, toKey)`, `remove(key)`, `size()`, `clear()`.
- **Ownership & lifetime:** Owns forward-linked tower nodes with Rule of Five; deterministic PRNG seed optional for reproducible unit tests.
- **Failure behavior:** Empty list queries return empty/nullopt cleanly; duplicate `(timestamp, revision)` keys handled without losing versions.
- **Complexity target:** Expected `O(log n)` insert/search/remove, `O(log n + k)` range query; expected `O(n)` memory.
- **Integration call site:** Version timeline jump and range queries (`VersionManager`, `M27`–`M28`).
- **Test edge cases:** Identical timestamps broken deterministically by `revision`, exact boundary `from == to`, target before earliest / after latest version, restart rebuild order.

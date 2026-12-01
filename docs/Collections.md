# Collections

Three intrusion-free containers that store `void *` payloads: a FIFO **queue**, a **doubly linked list** and a string-keyed **hash map**. All allocate through an `snMemoryAllocator` supplied at construction (see [Memory](Memory.md)).

| Container | Header | Source | Used by |
|-----------|--------|--------|---------|
| `snQueue` | `santeria/collection/cl_queue.h` | `src/collection/cl_queue.c` | Job system |
| `snList` / `snListIterator` | `santeria/collection/cl_list.h` | `src/collection/cl_list.c` | – |
| `snHashMap` / `snHashMapIterator` | `santeria/collection/cl_hashmap.h` | `src/collection/cl_hashmap.c` | CVars |

## Shared conventions

- **Opaque types.** Structs are defined in the `.c` files; users hold pointers only.
- **Payload ownership.** Containers store the pointer you give them. They never copy, free or inspect payloads. Freeing items is the caller's job; `*Destroy` frees only the container's own nodes.
- **Allocator.** The allocator pointer is stored in the container and used for every node. It must outlive the container.
- **Errors.** Constructors return `snError` and set `*out = NULL` on failure. Arguments are checked with `SN_ASSERT` (compiled out in release builds).
- **Thread safety.** None. Wrap in a mutex (`pal_thread`) when sharing across threads.
- **Sizes.** Queue and list sizes are `snUInt16`: counts above 65535 overflow silently.
- **Naming.** Legacy `ap*` names remain for private node types and two helpers (`apQueueNode`, `apListNode`, `ap_cl_hmap*`).

---

## Queue

FIFO singly linked chain. Node `previous` pointer points toward the **rear** (the next element to be dequeued after this one). `front` is the next item out, `rear` the most recently enqueued.

```c
typedef struct snQueue snQueue;
```

Private layout:

```c
typedef struct apQueueNode { void *data; struct apQueueNode *previous; } apQueueNode;
typedef struct snQueue {
    apQueueNode *front, *rear;
    snUInt16 size;
    snMemoryAllocator *malloc;
} snQueue;
```

### Functions

| Function | Description |
|----------|-------------|
| `snError sn_cl_queueNew(snQueue **queue, snMemoryAllocator *allocator)` | Allocate an empty queue. `SN_ERR_CL_QUEUE_NEW` on allocation failure. |
| `void sn_cl_queueDestroy(snQueue *queue)` | Free all remaining nodes and the queue. Payloads are not freed. |
| `snError sn_cl_queueEnqueue(snQueue *queue, void *item)` | Append at the rear. O(1). `item` may be `NULL`. Always returns `SN_OK`. |
| `snError sn_cl_queueDequeue(snQueue *queue, void **item)` | Pop the front into `*item`. O(1). On an empty queue returns `SN_OK` with `*item == NULL`. |
| `snUInt16 sn_cl_queueSize(snQueue *queue)` | Number of queued items. |
| `snBool sn_cl_queueIsEmpty(snQueue *queue)` | `size == 0`. |

Behavior notes:
- Empty-dequeue is **not** an error. Because `NULL` is also a legal payload, use `sn_cl_queueIsEmpty` to tell the cases apart.
- `sn_cl_queueEnqueue` does not check the node allocation result. With an allocator that fails (e.g. `SN_MALLOC_TYPE_NULL`) it dereferences `NULL`.
- `sn_cl_queueDequeue` does not assert `item != NULL`.

---

## List

Doubly linked list. Items are **inserted at the head** but **read from the tail**, so `Get(0)` and iteration yield items in insertion order (oldest first).

```c
typedef struct snList snList;
typedef struct snListIterator snListIterator;
```

Private layout:

```c
typedef struct apListNode { void *data; struct apListNode *previous, *next; } apListNode;
typedef struct snList { apListNode *head, *tail; snUInt16 size; snMemoryAllocator *malloc; } snList;
typedef struct snListIterator { snList *list; apListNode *node; } snListIterator;
```

### Functions

| Function | Description |
|----------|-------------|
| `snError sn_cl_listNew(snList **list, snMemoryAllocator *allocator)` | Allocate an empty list. `SN_ERR_CL_LIST_NEW` on failure. |
| `void sn_cl_listDestroy(snList *list)` | Free all nodes and the list. Payloads and outstanding iterators are not freed. |
| `snError sn_cl_listInsert(snList *list, void *item)` | Add at head. O(1). `item` must be non-NULL (asserted). `SN_ERR_CL_LIST_INSERT` if node allocation fails. |
| `snError sn_cl_listRemove(snList *list, void *item)` | Remove the first node (searching from head) whose payload pointer equals `item`. O(n). Returns `SN_ERR_CL_LIST_REMOVE` if not found (no last-error message is set). |
| `snError sn_cl_listGet(snList *list, snUInt16 index, void **item)` | Item at `index` counted from the tail (oldest = 0). O(n). `SN_ERR_CL_LIST_GET` with `*item = NULL` if `index >= size`. |
| `snUInt16 sn_cl_listGetSize(snList *list)` | Element count. |
| `snBool sn_cl_listIsEmpty(snList *list)` | `size == 0`. |
| `snListIterator *sn_cl_listIterBegin(snList *list)` | Allocate an iterator positioned at the oldest item. Returns `NULL` on allocation failure. |
| `void sn_cl_listIterNext(snListIterator *iter)` | Advance toward newer items. Must not be called when already at the end (it dereferences the current node). |
| `snBool sn_cl_listIterEnd(snListIterator *iter)` | `true` when past the last item. |
| `void *sn_cl_listIterGet(snListIterator *iter)` | Payload at the iterator. Undefined at the end. |

Behavior notes:
- The list iterator is allocated from the list's allocator and **no API frees it**; `IterEnd` does not free it (unlike the hash map). Free it with `sn_mem_free(allocator, iter)`.
- `sn_cl_listDestroy` reads `list->head` before its assertion, so a `NULL` list crashes in release builds rather than asserting.
- Duplicate payload pointers are allowed; `Remove` removes only the newest one.

```c
for (snListIterator *it = sn_cl_listIterBegin(list); !sn_cl_listIterEnd(it);
     sn_cl_listIterNext(it)) {
    use(sn_cl_listIterGet(it));
}
```
(The loop above leaks `it`; keep the pointer in a variable and free it after the loop.)

---

## Hash map

Separate-chaining hash table keyed by C strings.

```c
typedef struct snHashMap snHashMap;
typedef struct snHashMapIterator snHashMapIterator;
```

### Implementation

```c
typedef struct snHashMapNode {
    XXH64_hash_t hash;          // full 64-bit hash of the key
    void *value;
    struct snHashMapNode *next; // chain within a bucket
} snHashMapNode;

typedef struct snHashMap {
    snHashMapNode **nodes;      // bucket array, `size` entries
    size_t size;                // bucket count = sn_math_getClosestPrime(requested)
    size_t original_size;       // capacity requested by the caller
    snMemoryAllocator *allocator;
} snHashMap;

typedef struct snHashMapIterator { size_t index; snHashMapNode *node; snHashMap *hmap; } snHashMapIterator;
```

- Hash: `XXH64(key, strlen(key), seed 0)` (xxHash, found via `find_package` in `cmake/deps.cmake`).
- Bucket index: `hash % size`. Bucket count is a prime from `sn_math_getClosestPrime` (see [Math](Math.md): it returns the next prime **strictly greater** than the request, e.g. 128 → 131).
- **The table never grows**; load factor rises with element count.
- **Keys are not stored.** Only the 64-bit hash is kept, so two keys with the same full hash are treated as the same key, and the key string cannot be recovered during iteration.
- Values are `void *`, must be non-NULL (asserted), and are not owned.

### Functions

| Function | Description |
|----------|-------------|
| `snError sn_cl_hmapNew(snHashMap **hmap, size_t size, snMemoryAllocator *allocator)` | Create with at least `size` buckets (`size > 0`, asserted). `SN_ERR_CL_HMAP_NEW` if the map or its bucket array cannot be allocated. |
| `void sn_cl_hmapDestroy(snHashMap *hmap)` | Free all nodes, bucket array and map. Values are not freed. |
| `snError sn_cl_hmapUpsert(snHashMap *hmap, const char *key, void *value)` | Insert or replace. `SN_ERR_CL_HMAP_INSERT` on node allocation failure. |
| `snError sn_cl_hmapRemove(snHashMap *hmap, const char *key)` | Remove entry. `SN_ERR_CL_HMAP_REMOVE` ("Key not found in hash map") if absent. |
| `snError sn_cl_hmapGet(snHashMap *hmap, const char *key, void **value)` | Lookup. `SN_ERR_CL_HMAP_GET` if absent; `*value` untouched in that case. |
| `size_t sn_cl_hmapGetSize(snHashMap *hmap)` | Returns `original_size`, i.e. the **capacity requested at creation**, not the number of stored entries. The map does not track an entry count. |
| `snHashMapIterator *sn_cl_hmapIterBegin(snHashMap *hmap)` | Allocate an iterator at the first entry (bucket order, then chain order). `NULL` on allocation failure. |
| `void sn_cl_hmapIterNext(snHashMapIterator *iter)` | Advance. |
| `snBool sn_cl_hmapIterEnd(snHashMapIterator *iter)` | `true` at the end **and frees the iterator** when it does so. |
| `void *sn_cl_hmapIterGet(snHashMapIterator *iter)` | Value at the iterator (no key accessor). |

Behavior notes:
- Iteration order is by bucket index, not insertion order, and is stable only while the map is unmodified.
- Because `IterEnd` frees the iterator when it reports `true`, always use it as the loop condition and never touch the iterator afterwards. Breaking out of the loop early leaks the iterator (the helper `ap_cl_hmapIterDestroy` exists in the `.c` file but is not declared in the header).
- **Upsert comparison gap:** while walking a bucket chain, `Upsert` compares hashes only for nodes that have a successor. The last node of a chain is never compared, so re-inserting a key that is the sole/last node of its bucket appends a duplicate node instead of updating; `Get` then returns the older value. Treat `Upsert` as "update" only for keys that are not last in their chain, or `Remove` first.
- Iterating an empty map: `IterBegin` succeeds and `IterEnd` immediately returns `true` (and frees it).

### Example

```c
snHashMap *map;
sn_cl_hmapNew(&map, 64, alloc);

int v = 7;
sn_cl_hmapUpsert(map, "answer", &v);

int *out;
if (sn_cl_hmapGet(map, "answer", (void **)&out) == SN_OK) { /* *out == 7 */ }

for (snHashMapIterator *it = sn_cl_hmapIterBegin(map); !sn_cl_hmapIterEnd(it);
     sn_cl_hmapIterNext(it)) {
    int *val = sn_cl_hmapIterGet(it);
}
sn_cl_hmapDestroy(map);
```

---

## Tests, example, benchmark

- Tests: `test/t_cl_queue.c`, `test/t_cl_list.c`, `test/t_cl_hashmap.c`
- Example: `examples/ex_cl_queue.c` (`build/examples/ex_cl_queue`)
- Benchmark: `bench/b_cl_queue.c`

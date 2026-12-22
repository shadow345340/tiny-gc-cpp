# tiny-gc-cpp

Header-only C++17 mark-and-sweep garbage collector that frees cyclic object graphs without manual `delete` calls.

## Build and Run

Windows (VS 2022 Developer PowerShell):
```powershell
cl /nologo /O2 /MT /EHsc /std:c++17 /Iinclude src\main.cpp /Fo:build\main.obj /Fe:build\tiny_gc_demo.exe
.\build\tiny_gc_demo.exe
```

Linux / macOS (GCC or Clang):
```bash
g++ -O2 -std=c++17 -Iinclude src/main.cpp -o tiny_gc_demo && ./tiny_gc_demo
```

## Demo Output
```text
+----------------------------------------------------------------------+

| tiny-gc-cpp | mark-and-sweep cycle & auto-threshold demo             |
+----------------------------------------------------------------------+

| after auto-alloc   [############################] live= 14 freed= 28 |
| after collect()    [####........................] live=  2 freed= 40 |
| after drop root    [............................] live=  0 freed= 42 |
+----------------------------------------------------------------------+

| Verification: PASS (cycles A <-> B reclaimed with zero manual delete)  |
+----------------------------------------------------------------------+
```

## Integration
1. Vendor the header and license file in your project's third-party directory.
2. Add that path with `-I` (GCC/Clang) or `/I` (MSVC).
3. Subclass `tiny_gc::GcObject`, report child pointers inside `trace()`, allocate via `heap.alloc<T>()`, and guard stack handles with `tiny_gc::Root<T>`.

```cpp
#include "tiny_gc.hpp"
struct Item : tiny_gc::GcObject {
    Item* link = nullptr;
    void trace(tiny_gc::Tracer& tr) override { tr.mark(link); }
};
```

## Limitations / Non-goals
- Single-threaded only; no locking or concurrent collection.
- Stop-the-world pauses while marking and sweeping.
- Precise tracing requires implementing `trace()` by hand on each managed type.
- Non-moving collector: addresses stay fixed and memory is not compacted.

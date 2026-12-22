# tiny-gc-cpp

Header-only C++17 stop-the-world **mark-and-sweep** garbage collector (`include/tiny_gc.hpp`) that reclaims reference cycles (`A <-> B`) without manual `delete` calls.

## Project Structure
```text
tiny-gc-cpp/
├── include/
│   └── tiny_gc.hpp
├── src/
│   └── main.cpp
├── build/          # gitignored binaries and object files
├── .gitignore
└── README.md
```

## Build & Run (VS 2022 Developer PowerShell)
```powershell
cl /nologo /O2 /MT /EHsc /std:c++17 /Iinclude src\main.cpp /Fo:build\main.obj /Fe:build\tiny_gc_demo.exe
.\build\tiny_gc_demo.exe
```

## Step-by-Step Integration
1. Copy `include/tiny_gc.hpp` into your project's `third_party/tiny_gc/` folder.
2. Add `-Ithird_party/tiny_gc` (GCC/Clang) or `/Ithird_party\tiny_gc` (MSVC) to your build command.
3. Inherit managed types from `tiny_gc::GcObject` and report every outgoing managed pointer inside `trace(tiny_gc::Tracer&)`.
4. Allocate instances with `heap.alloc<T>(args...)` instead of raw `new`/`delete`.
5. Keep active stack pointers inside `tiny_gc::Root<T>` while in scope; unreachable graphs and cycles are swept automatically when the threshold is hit or when `heap.collect()` is called.

```cpp
#include "tiny_gc.hpp"

struct Node : tiny_gc::GcObject {
    Node* next = nullptr;
    void trace(tiny_gc::Tracer& t) override { t.mark(next); }
};

int main() {
    tiny_gc::Heap heap(64);
    tiny_gc::Root<Node> a(heap, heap.alloc<Node>());
    Node* b = heap.alloc<Node>();
    a->next = b;
    b->next = a.get();  // Cycle A <-> B

    a.reset(nullptr);   // Drop root
    heap.collect();     // Frees both A and B automatically
}
```
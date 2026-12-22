// Copyright (c) 2026 shadow345340
// Licensed under the MIT License. See LICENSE file in the project root.

#pragma once

#include <cstddef>
#include <utility>
#include <vector>

namespace tiny_gc {

class GcObject;

// Passed to GcObject::trace so each object reports its outgoing pointers.
class Tracer {
public:
    void mark(GcObject* obj);

private:
    friend class Heap;
    std::vector<GcObject*> worklist_;
};

// Base class for any garbage-collected object.
class GcObject {
public:
    virtual ~GcObject() = default;
    virtual void trace(Tracer& tracer) = 0;

private:
    friend class Heap;
    friend class Tracer;
    bool marked_ = false;
};

inline void Tracer::mark(GcObject* obj) {
    if (obj != nullptr && !obj->marked_) {
        obj->marked_ = true;
        worklist_.push_back(obj);
    }
}

struct Stats {
    std::size_t live_objects = 0;
    std::size_t total_allocated = 0;
    std::size_t total_freed = 0;
    std::size_t collections = 0;
};

// Minimal stop-the-world mark-and-sweep heap.
class Heap {
public:
    explicit Heap(std::size_t auto_threshold = 64)
        : threshold_(auto_threshold) {}

    ~Heap() {
        for (GcObject* obj : objects_) {
            delete obj;
        }
    }

    Heap(const Heap&) = delete;
    Heap& operator=(const Heap&) = delete;

    template <typename T, typename... Args>
    T* alloc(Args&&... args) {
        if (objects_.size() >= threshold_) {
            collect();
            threshold_ = objects_.size() * 2 + 16;
        }
        T* ptr = new T(std::forward<Args>(args)...);
        objects_.push_back(ptr);
        ++total_allocated_;
        return ptr;
    }

    void add_root(GcObject** slot) {
        roots_.push_back(slot);
    }

    void remove_root(GcObject** slot) {
        for (std::size_t i = 0; i < roots_.size(); ++i) {
            if (roots_[i] == slot) {
                roots_[i] = roots_.back();
                roots_.pop_back();
                return;
            }
        }
    }

    std::size_t collect() {
        Tracer tracer;
        for (GcObject** slot : roots_) {
            if (slot != nullptr && *slot != nullptr) {
                tracer.mark(*slot);
            }
        }

        while (!tracer.worklist_.empty()) {
            GcObject* current = tracer.worklist_.back();
            tracer.worklist_.pop_back();
            current->trace(tracer);
        }

        std::size_t freed_now = 0;
        std::size_t write = 0;
        for (std::size_t read = 0; read < objects_.size(); ++read) {
            GcObject* obj = objects_[read];
            if (obj->marked_) {
                obj->marked_ = false;
                objects_[write++] = obj;
            } else {
                delete obj;
                ++freed_now;
                ++total_freed_;
            }
        }
        objects_.resize(write);
        ++collections_;
        return freed_now;
    }

    Stats stats() const {
        return {objects_.size(), total_allocated_, total_freed_, collections_};
    }

private:
    std::vector<GcObject*> objects_;
    std::vector<GcObject**> roots_;
    std::size_t threshold_ = 64;
    std::size_t total_allocated_ = 0;
    std::size_t total_freed_ = 0;
    std::size_t collections_ = 0;
};

// RAII handle that keeps a pointer rooted while it stays in scope.
template <typename T>
class Root {
public:
    Root(Heap& heap, T* ptr = nullptr)
        : heap_(&heap), slot_(ptr) {
        heap_->add_root(&slot_);
    }

    ~Root() {
        heap_->remove_root(&slot_);
    }

    Root(const Root&) = delete;
    Root& operator=(const Root&) = delete;

    T* get() const { return static_cast<T*>(slot_); }
    T* operator->() const { return get(); }
    void reset(T* ptr = nullptr) { slot_ = ptr; }

private:
    Heap* heap_;
    GcObject* slot_;
};

}  // namespace tiny_gc
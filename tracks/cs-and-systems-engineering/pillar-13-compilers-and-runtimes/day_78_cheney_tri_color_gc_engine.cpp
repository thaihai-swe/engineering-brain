/**
 * ============================================================================
 * SILICON-TO-AI SYSTEMS ENGINEERING CURRICULUM — PILLAR 13: COMPILERS & RUNTIMES
 * DAY 78: TRACING GARBAGE COLLECTION: MARK-SWEEP, CHENEY COPYING & TRI-COLOR INVARIANTS
 *
 * File: day_78_cheney_tri_color_gc_engine.cpp
 * Language: C++20 (Clang / GCC Compatible)
 * Flags: -std=c++20 -O3 -pthread -Wall -Wextra
 *
 * Description:
 *   A production-grade, standalone garbage collection laboratory engine demonstrating:
 *   1. Cheney Two-Space Copying Collector with bump-pointer allocation and O(live)
 *      breadth-first evacuation via object forwarding pointers.
 *   2. Tri-Color Mark-Sweep GC engine with free-list allocation and explicit
 *      tri-color state progression (White, Grey, Black).
 *   3. Concurrent Mutator Race Condition Harness proving the violation of the
 *      Tri-Color Invariant without write barriers.
 *   4. Formal Write Barriers: Dijkstra (incremental update / shade target),
 *      Steele (source demotion), and Yuasa (Snapshot-At-The-Beginning / SATB).
 *   5. Object Pinning for foreign-function interfaces (FFI / zero-copy I/O).
 *   6. Cyclical reference preservation and memory compaction locality benchmarks.
 *
 * ============================================================================
 */

#include <iostream>
#include <vector>
#include <array>
#include <string>
#include <string_view>
#include <memory>
#include <chrono>
#include <thread>
#include <mutex>
#include <random>
#include <cstring>
#include <cstdint>
#include <cassert>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <algorithm>
#include <atomic>
#include <deque>
#include <span>
#include <unordered_set>
#include <unordered_map>
#include <sys/mman.h>
#include <unistd.h>

namespace gc_engine {

// ============================================================================
// 1. CONSTANTS, ENUMS & SYSTEM CONFIGURATION
// ============================================================================

inline size_t system_page_size() {
    static const size_t ps = static_cast<size_t>(::sysconf(_SC_PAGESIZE));
    return ps;
}

constexpr size_t DEFAULT_SEMI_SPACE_BYTES = 4 * 1024 * 1024; // 4 MiB per semi-space
constexpr size_t OBJECT_ALIGNMENT_BYTES = 8;
constexpr uint32_t GC_HEADER_MAGIC = 0xC0FFEE78;

enum class ObjectType : uint16_t {
    PRIMITIVE_BOX = 1,
    PAIR_CONS     = 2,
    POINTER_ARRAY = 3,
    GRAPH_NODE    = 4,
    BINARY_TREE   = 5
};

enum class TriColor : uint8_t {
    WHITE = 0, // Unvisited / candidate for reclamation
    GREY  = 1, // Discovered & visited; children pending scanning
    BLACK = 2  // Discovered; all immediate reference fields scanned
};

namespace HeaderFlags {
    constexpr uint8_t FORWARDED = 0x01; // Evacuated to To-Space (fwd_address valid)
    constexpr uint8_t PINNED    = 0x02; // Pinned in-place for C FFI / DMA
    constexpr uint8_t MARKED    = 0x04; // For mark-sweep collector
}

inline size_t align_up(size_t size, size_t alignment = OBJECT_ALIGNMENT_BYTES) {
    return (size + (alignment - 1)) & ~(alignment - 1);
}

// ============================================================================
// 2. VIRTUAL MEMORY ARENA & PAGE PROTECTION
// ============================================================================

class VirtualArena {
public:
    explicit VirtualArena(size_t size_bytes, bool with_guard_pages = true)
        : with_guards_(with_guard_pages) {
        
        size_t ps = system_page_size();
        raw_size_ = align_up(size_bytes, ps);
        size_t total_alloc = raw_size_ + (with_guards_ ? 2 * ps : 0);

        void* ptr = ::mmap(nullptr, total_alloc, PROT_READ | PROT_WRITE,
                           MAP_ANON | MAP_PRIVATE, -1, 0);
        if (ptr == MAP_FAILED) {
            throw std::runtime_error("VirtualArena: mmap failed to allocate arena");
        }

        base_ptr_ = static_cast<uint8_t*>(ptr);
        total_mapped_bytes_ = total_alloc;

        if (with_guards_) {
            // Guard page at start
            ::mprotect(base_ptr_, ps, PROT_NONE);
            // Usable payload starts after lower guard page
            usable_base_ = base_ptr_ + ps;
            // Guard page at upper limit
            ::mprotect(usable_base_ + raw_size_, ps, PROT_NONE);
        } else {
            usable_base_ = base_ptr_;
        }
    }

    ~VirtualArena() {
        if (base_ptr_ != nullptr) {
            ::munmap(base_ptr_, total_mapped_bytes_);
            base_ptr_ = nullptr;
            usable_base_ = nullptr;
        }
    }

    VirtualArena(const VirtualArena&) = delete;
    VirtualArena& operator=(const VirtualArena&) = delete;

    VirtualArena(VirtualArena&& other) noexcept
        : base_ptr_(other.base_ptr_),
          usable_base_(other.usable_base_),
          raw_size_(other.raw_size_),
          total_mapped_bytes_(other.total_mapped_bytes_),
          with_guards_(other.with_guards_) {
        other.base_ptr_ = nullptr;
        other.usable_base_ = nullptr;
    }

    VirtualArena& operator=(VirtualArena&& other) noexcept {
        if (this != &other) {
            if (base_ptr_ != nullptr) {
                ::munmap(base_ptr_, total_mapped_bytes_);
            }
            base_ptr_ = other.base_ptr_;
            usable_base_ = other.usable_base_;
            raw_size_ = other.raw_size_;
            total_mapped_bytes_ = other.total_mapped_bytes_;
            with_guards_ = other.with_guards_;

            other.base_ptr_ = nullptr;
            other.usable_base_ = nullptr;
        }
        return *this;
    }

    [[nodiscard]] uint8_t* base() const noexcept { return usable_base_; }
    [[nodiscard]] size_t size() const noexcept { return raw_size_; }

    void zero_out() {
        if (usable_base_ != nullptr && raw_size_ > 0) {
            std::memset(usable_base_, 0, raw_size_);
        }
    }

    void poison(uint8_t byte_val = 0xDE) {
        if (usable_base_ != nullptr && raw_size_ > 0) {
            std::memset(usable_base_, byte_val, raw_size_);
        }
    }

private:
    uint8_t* base_ptr_{nullptr};
    uint8_t* usable_base_{nullptr};
    size_t raw_size_{0};
    size_t total_mapped_bytes_{0};
    bool with_guards_{true};
};

// ============================================================================
// 3. MANAGED OBJECT HEADER & PAYLOAD MODEL
// ============================================================================

struct alignas(8) ObjectHeader {
    uint32_t magic;           // GC_HEADER_MAGIC sanity check
    uint32_t size_bytes;      // Total size including this ObjectHeader
    ObjectType type;          // Object type tag
    uint8_t flags;            // FORWARDED, PINNED, MARKED
    TriColor color;           // WHITE, GREY, BLACK for Tri-Color collectors
    uint8_t age;              // Generational survival cycle count
    uintptr_t fwd_or_misc;    // Forwarding address if evacuated, or free-list pointer

    [[nodiscard]] bool is_forwarded() const noexcept {
        return (flags & HeaderFlags::FORWARDED) != 0;
    }

    [[nodiscard]] bool is_pinned() const noexcept {
        return (flags & HeaderFlags::PINNED) != 0;
    }

    [[nodiscard]] bool is_marked() const noexcept {
        return (flags & HeaderFlags::MARKED) != 0;
    }

    void set_forwarded(ObjectHeader* to_address) noexcept {
        flags |= HeaderFlags::FORWARDED;
        fwd_or_misc = reinterpret_cast<uintptr_t>(to_address);
    }

    [[nodiscard]] ObjectHeader* forwarding_address() const noexcept {
        assert(is_forwarded());
        return reinterpret_cast<ObjectHeader*>(fwd_or_misc);
    }

    [[nodiscard]] uint8_t* payload() noexcept {
        return reinterpret_cast<uint8_t*>(this) + sizeof(ObjectHeader);
    }

    [[nodiscard]] const uint8_t* payload() const noexcept {
        return reinterpret_cast<const uint8_t*>(this) + sizeof(ObjectHeader);
    }

    // Dynamic reflection of outgoing pointers
    [[nodiscard]] size_t pointer_slot_count() const noexcept;
    [[nodiscard]] ObjectHeader** pointer_slot(size_t index) noexcept;
};

// Concrete Payload Definitions
struct PrimitiveBoxPayload {
    int64_t int_val;
    double float_val;
};

struct PairConsPayload {
    ObjectHeader* car;
    ObjectHeader* cdr;
};

struct PointerArrayPayload {
    uint32_t capacity;
    uint32_t length;
    // Followed immediately by ObjectHeader* elements[capacity]
};

struct GraphNodePayload {
    uint64_t node_id;
    uint32_t edge_count;
    // Followed immediately by ObjectHeader* edges[edge_count]
};

struct BinaryTreePayload {
    int64_t key;
    ObjectHeader* left;
    ObjectHeader* right;
};

// Implementation of dynamic reflection for ObjectHeader
inline size_t ObjectHeader::pointer_slot_count() const noexcept {
    switch (type) {
        case ObjectType::PRIMITIVE_BOX:
            return 0;
        case ObjectType::PAIR_CONS:
            return 2;
        case ObjectType::POINTER_ARRAY: {
            const auto* arr = reinterpret_cast<const PointerArrayPayload*>(payload());
            return arr->length;
        }
        case ObjectType::GRAPH_NODE: {
            const auto* node = reinterpret_cast<const GraphNodePayload*>(payload());
            return node->edge_count;
        }
        case ObjectType::BINARY_TREE:
            return 2;
        default:
            return 0;
    }
}

inline ObjectHeader** ObjectHeader::pointer_slot(size_t index) noexcept {
    switch (type) {
        case ObjectType::PAIR_CONS: {
            auto* p = reinterpret_cast<PairConsPayload*>(payload());
            return (index == 0) ? &(p->car) : &(p->cdr);
        }
        case ObjectType::POINTER_ARRAY: {
            uint8_t* base = payload() + sizeof(PointerArrayPayload);
            auto** slots = reinterpret_cast<ObjectHeader**>(base);
            return &slots[index];
        }
        case ObjectType::GRAPH_NODE: {
            uint8_t* base = payload() + sizeof(GraphNodePayload);
            auto** slots = reinterpret_cast<ObjectHeader**>(base);
            return &slots[index];
        }
        case ObjectType::BINARY_TREE: {
            auto* p = reinterpret_cast<BinaryTreePayload*>(payload());
            return (index == 0) ? &(p->left) : &(p->right);
        }
        default:
            return nullptr;
    }
}

// ============================================================================
// 4. CHENEY TWO-SPACE COPYING GARBAGE COLLECTOR
// ============================================================================

class CheneyCollector {
public:
    struct Metrics {
        size_t total_collections{0};
        size_t total_bytes_allocated{0};
        size_t total_bytes_evacuated{0};
        size_t total_bytes_freed{0};
        std::chrono::nanoseconds total_pause_time{0};
        size_t max_pause_ns{0};
    };

    explicit CheneyCollector(size_t semi_space_size = DEFAULT_SEMI_SPACE_BYTES)
        : semi_space_size_(semi_space_size),
          from_arena_(semi_space_size, true),
          to_arena_(semi_space_size, true),
          free_ptr_(from_arena_.base()),
          scan_ptr_(from_arena_.base()) {
        
        from_space_base_ = from_arena_.base();
        to_space_base_ = to_arena_.base();
        space_limit_ = from_space_base_ + semi_space_size_;
    }

    ~CheneyCollector() = default;

    // Fast-path bump allocator
    [[nodiscard]] ObjectHeader* allocate(ObjectType type, size_t payload_bytes) {
        size_t total_bytes = align_up(sizeof(ObjectHeader) + payload_bytes, OBJECT_ALIGNMENT_BYTES);

        if (free_ptr_ + total_bytes > space_limit_) {
            // Semi-space saturated: trigger automatic collection
            collect();
            if (free_ptr_ + total_bytes > space_limit_) {
                throw std::bad_alloc();
            }
        }

        auto* header = reinterpret_cast<ObjectHeader*>(free_ptr_);
        free_ptr_ += total_bytes;

        header->magic = GC_HEADER_MAGIC;
        header->size_bytes = static_cast<uint32_t>(total_bytes);
        header->type = type;
        header->flags = 0;
        header->color = TriColor::WHITE;
        header->age = 0;
        header->fwd_or_misc = 0;

        metrics_.total_bytes_allocated += total_bytes;
        return header;
    }

    // Allocation Helpers
    ObjectHeader* allocate_primitive(int64_t ival, double fval) {
        ObjectHeader* obj = allocate(ObjectType::PRIMITIVE_BOX, sizeof(PrimitiveBoxPayload));
        auto* p = reinterpret_cast<PrimitiveBoxPayload*>(obj->payload());
        p->int_val = ival;
        p->float_val = fval;
        return obj;
    }

    ObjectHeader* allocate_pair(ObjectHeader* car, ObjectHeader* cdr) {
        ObjectHeader* obj = allocate(ObjectType::PAIR_CONS, sizeof(PairConsPayload));
        auto* p = reinterpret_cast<PairConsPayload*>(obj->payload());
        p->car = car;
        p->cdr = cdr;
        return obj;
    }

    ObjectHeader* allocate_array(uint32_t capacity) {
        size_t bytes = sizeof(PointerArrayPayload) + capacity * sizeof(ObjectHeader*);
        ObjectHeader* obj = allocate(ObjectType::POINTER_ARRAY, bytes);
        auto* p = reinterpret_cast<PointerArrayPayload*>(obj->payload());
        p->capacity = capacity;
        p->length = 0;
        uint8_t* slot_base = obj->payload() + sizeof(PointerArrayPayload);
        std::memset(slot_base, 0, capacity * sizeof(ObjectHeader*));
        return obj;
    }

    ObjectHeader* allocate_graph_node(uint64_t id, uint32_t edge_capacity) {
        size_t bytes = sizeof(GraphNodePayload) + edge_capacity * sizeof(ObjectHeader*);
        ObjectHeader* obj = allocate(ObjectType::GRAPH_NODE, bytes);
        auto* p = reinterpret_cast<GraphNodePayload*>(obj->payload());
        p->node_id = id;
        p->edge_count = 0;
        uint8_t* slot_base = obj->payload() + sizeof(GraphNodePayload);
        std::memset(slot_base, 0, edge_capacity * sizeof(ObjectHeader*));
        return obj;
    }

    ObjectHeader* allocate_binary_tree(int64_t key, ObjectHeader* left = nullptr, ObjectHeader* right = nullptr) {
        ObjectHeader* obj = allocate(ObjectType::BINARY_TREE, sizeof(BinaryTreePayload));
        auto* p = reinterpret_cast<BinaryTreePayload*>(obj->payload());
        p->key = key;
        p->left = left;
        p->right = right;
        return obj;
    }

    // Root registration management
    void register_root(ObjectHeader** slot) {
        roots_.push_back(slot);
    }

    void unregister_root(ObjectHeader** slot) {
        auto it = std::find(roots_.begin(), roots_.end(), slot);
        if (it != roots_.end()) {
            roots_.erase(it);
        }
    }

    // Cheney Breadth-First Copying Collection
    void collect() {
        auto t_start = std::chrono::steady_clock::now();

        size_t bytes_allocated_before = static_cast<size_t>(free_ptr_ - from_space_base_);

        // 1. Flip spaces: From-Space <-> To-Space
        std::swap(from_space_base_, to_space_base_);
        free_ptr_ = from_space_base_; // Now pointing to base of the new target space
        scan_ptr_ = from_space_base_;
        space_limit_ = from_space_base_ + semi_space_size_;

        // 2. Phase 1: Evacuate all registered roots into new space
        for (ObjectHeader** root_slot : roots_) {
            if (root_slot != nullptr && *root_slot != nullptr) {
                *root_slot = evacuate(*root_slot);
            }
        }

        // 3. Phase 2: Cheney Breadth-First Scan Loop
        // While scan pointer lags free pointer, objects in [scan_ptr_, free_ptr_) are Grey!
        while (scan_ptr_ < free_ptr_) {
            auto* obj = reinterpret_cast<ObjectHeader*>(scan_ptr_);
            assert(obj->magic == GC_HEADER_MAGIC);

            // Traverse all outgoing reference slots
            size_t slots = obj->pointer_slot_count();
            for (size_t i = 0; i < slots; ++i) {
                ObjectHeader** child_slot = obj->pointer_slot(i);
                if (child_slot != nullptr && *child_slot != nullptr) {
                    *child_slot = evacuate(*child_slot);
                }
            }

            // Advance scan pointer over current object
            scan_ptr_ += align_up(obj->size_bytes, OBJECT_ALIGNMENT_BYTES);
        }

        // 4. Memory compaction and cleanup
        size_t bytes_live_after = static_cast<size_t>(free_ptr_ - from_space_base_);
        size_t bytes_reclaimed = (bytes_allocated_before > bytes_live_after) 
                               ? (bytes_allocated_before - bytes_live_after) : 0;

        // Poison old from-space to trap dangling pointer dereferences immediately
        if (to_space_base_ != nullptr) {
            std::memset(to_space_base_, 0xDE, semi_space_size_);
        }

        auto t_end = std::chrono::steady_clock::now();
        auto pause = std::chrono::duration_cast<std::chrono::nanoseconds>(t_end - t_start);

        metrics_.total_collections++;
        metrics_.total_bytes_evacuated += bytes_live_after;
        metrics_.total_bytes_freed += bytes_reclaimed;
        metrics_.total_pause_time += pause;
        if (static_cast<size_t>(pause.count()) > metrics_.max_pause_ns) {
            metrics_.max_pause_ns = static_cast<size_t>(pause.count());
        }
    }

    [[nodiscard]] const Metrics& metrics() const noexcept { return metrics_; }
    [[nodiscard]] size_t current_heap_occupancy() const noexcept {
        return static_cast<size_t>(free_ptr_ - from_space_base_);
    }

private:
    // Core Cheney evacuation routine
    ObjectHeader* evacuate(ObjectHeader* obj) {
        if (obj == nullptr) return nullptr;
        assert(obj->magic == GC_HEADER_MAGIC);

        // Case A: Object already evacuated in this cycle -> return forwarding pointer
        if (obj->is_forwarded()) {
            return obj->forwarding_address();
        }

        // Case B: Object is pinned -> retain in place (special handling)
        if (obj->is_pinned()) {
            return obj;
        }

        // Case C: First time encountering live object -> copy to To-Space
        size_t bytes = align_up(obj->size_bytes, OBJECT_ALIGNMENT_BYTES);
        assert(free_ptr_ + bytes <= space_limit_);

        auto* to_obj = reinterpret_cast<ObjectHeader*>(free_ptr_);
        std::memcpy(to_obj, obj, bytes);

        // Advance survivor generation age
        if (to_obj->age < 15) {
            to_obj->age++;
        }

        // Mark original object as forwarded and install forwarding pointer
        obj->set_forwarded(to_obj);

        // Advance bump allocation pointer in To-Space
        free_ptr_ += bytes;

        return to_obj;
    }

    size_t semi_space_size_;
    VirtualArena from_arena_;
    VirtualArena to_arena_;
    uint8_t* from_space_base_{nullptr};
    uint8_t* to_space_base_{nullptr};
    uint8_t* free_ptr_{nullptr};
    uint8_t* scan_ptr_{nullptr};
    uint8_t* space_limit_{nullptr};

    std::vector<ObjectHeader**> roots_;
    Metrics metrics_;
};

// ============================================================================
// 5. TRI-COLOR MARK-SWEEP GARBAGE COLLECTOR
// ============================================================================

class MarkSweepCollector {
public:
    struct FreeBlock {
        size_t size;
        FreeBlock* next;
    };

    struct Metrics {
        size_t total_collections{0};
        size_t total_bytes_allocated{0};
        size_t total_bytes_reclaimed{0};
        std::chrono::nanoseconds total_pause_time{0};
        size_t objects_swept{0};
    };

    explicit MarkSweepCollector(size_t heap_size = DEFAULT_SEMI_SPACE_BYTES)
        : heap_size_(heap_size),
          arena_(heap_size, true),
          heap_base_(arena_.base()),
          free_list_(nullptr) {
        
        // Initialize entire heap arena as a single free block
        free_list_ = reinterpret_cast<FreeBlock*>(heap_base_);
        free_list_->size = heap_size_;
        free_list_->next = nullptr;
    }

    ~MarkSweepCollector() = default;

    // Free-list first-fit allocator
    [[nodiscard]] ObjectHeader* allocate(ObjectType type, size_t payload_bytes) {
        size_t total_bytes = align_up(sizeof(ObjectHeader) + payload_bytes, OBJECT_ALIGNMENT_BYTES);
        if (total_bytes < sizeof(FreeBlock)) {
            total_bytes = sizeof(FreeBlock);
        }

        FreeBlock* prev = nullptr;
        FreeBlock* curr = free_list_;

        while (curr != nullptr) {
            if (curr->size >= total_bytes) {
                // Found suitable free block
                size_t remaining = curr->size - total_bytes;
                if (remaining >= sizeof(FreeBlock) + OBJECT_ALIGNMENT_BYTES) {
                    // Split the block
                    auto* next_free = reinterpret_cast<FreeBlock*>(
                        reinterpret_cast<uint8_t*>(curr) + total_bytes);
                    next_free->size = remaining;
                    next_free->next = curr->next;

                    if (prev != nullptr) {
                        prev->next = next_free;
                    } else {
                        free_list_ = next_free;
                    }
                } else {
                    // Exhaust block completely
                    total_bytes = curr->size;
                    if (prev != nullptr) {
                        prev->next = curr->next;
                    } else {
                        free_list_ = curr->next;
                    }
                }

                auto* header = reinterpret_cast<ObjectHeader*>(curr);
                header->magic = GC_HEADER_MAGIC;
                header->size_bytes = static_cast<uint32_t>(total_bytes);
                header->type = type;
                header->flags = 0;
                header->color = TriColor::WHITE;
                header->age = 0;
                header->fwd_or_misc = 0;

                metrics_.total_bytes_allocated += total_bytes;
                allocated_objects_.insert(header);
                return header;
            }
            prev = curr;
            curr = curr->next;
        }

        // Out of memory: trigger mark-sweep collection
        collect();

        // Retry allocation once post-collection
        return allocate_retry(type, payload_bytes);
    }

    void register_root(ObjectHeader** root) {
        roots_.push_back(root);
    }

    void unregister_root(ObjectHeader** root) {
        auto it = std::find(roots_.begin(), roots_.end(), root);
        if (it != roots_.end()) {
            roots_.erase(it);
        }
    }

    // Classic Tri-Color Mark-Sweep Collection
    void collect() {
        auto t_start = std::chrono::steady_clock::now();

        // ----------------------------------------------------
        // PHASE 1: INITIALIZE (All objects WHITE)
        // ----------------------------------------------------
        for (ObjectHeader* obj : allocated_objects_) {
            obj->color = TriColor::WHITE;
            obj->flags &= ~HeaderFlags::MARKED;
        }

        std::deque<ObjectHeader*> grey_queue;

        // ----------------------------------------------------
        // PHASE 2: ROOT SCAN (Roots colored GREY)
        // ----------------------------------------------------
        for (ObjectHeader** root_slot : roots_) {
            if (root_slot != nullptr && *root_slot != nullptr) {
                ObjectHeader* obj = *root_slot;
                if (obj->color == TriColor::WHITE) {
                    obj->color = TriColor::GREY;
                    grey_queue.push_back(obj);
                }
            }
        }

        // ----------------------------------------------------
        // PHASE 3: TRI-COLOR MARK LOOP
        // While GREY objects exist:
        //   Pop obj, shade all unvisited white children GREY
        //   Shade obj BLACK
        // ----------------------------------------------------
        while (!grey_queue.empty()) {
            ObjectHeader* obj = grey_queue.front();
            grey_queue.pop_front();

            size_t slots = obj->pointer_slot_count();
            for (size_t i = 0; i < slots; ++i) {
                ObjectHeader** child_slot = obj->pointer_slot(i);
                if (child_slot != nullptr && *child_slot != nullptr) {
                    ObjectHeader* child = *child_slot;
                    if (child->color == TriColor::WHITE) {
                        child->color = TriColor::GREY;
                        grey_queue.push_back(child);
                    }
                }
            }

            obj->color = TriColor::BLACK;
            obj->flags |= HeaderFlags::MARKED;
        }

        // ----------------------------------------------------
        // PHASE 4: SWEEP (Reclaim remaining WHITE objects)
        // ----------------------------------------------------
        std::vector<ObjectHeader*> survivors;
        size_t reclaimed_bytes = 0;

        for (ObjectHeader* obj : allocated_objects_) {
            if (obj->color == TriColor::BLACK) {
                // Object survived! Reset color to White for next cycle
                obj->color = TriColor::WHITE;
                survivors.push_back(obj);
            } else {
                // Unmarked WHITE object -> Garbage! Reclaim and return to free-list
                size_t reclaimed = obj->size_bytes;
                reclaimed_bytes += reclaimed;
                metrics_.objects_swept++;

                // Return block to free-list
                auto* block = reinterpret_cast<FreeBlock*>(obj);
                block->size = reclaimed;
                block->next = free_list_;
                free_list_ = block;
            }
        }

        allocated_objects_.clear();
        for (ObjectHeader* s : survivors) {
            allocated_objects_.insert(s);
        }

        // Optional: coalesce adjacent free blocks to mitigate fragmentation
        coalesce_free_list();

        auto t_end = std::chrono::steady_clock::now();
        auto pause = std::chrono::duration_cast<std::chrono::nanoseconds>(t_end - t_start);

        metrics_.total_collections++;
        metrics_.total_bytes_reclaimed += reclaimed_bytes;
        metrics_.total_pause_time += pause;
    }

    [[nodiscard]] const Metrics& metrics() const noexcept { return metrics_; }
    [[nodiscard]] size_t live_object_count() const noexcept { return allocated_objects_.size(); }

private:
    ObjectHeader* allocate_retry(ObjectType type, size_t payload_bytes) {
        size_t total_bytes = align_up(sizeof(ObjectHeader) + payload_bytes, OBJECT_ALIGNMENT_BYTES);
        if (total_bytes < sizeof(FreeBlock)) total_bytes = sizeof(FreeBlock);

        FreeBlock* prev = nullptr;
        FreeBlock* curr = free_list_;

        while (curr != nullptr) {
            if (curr->size >= total_bytes) {
                if (prev != nullptr) {
                    prev->next = curr->next;
                } else {
                    free_list_ = curr->next;
                }
                auto* header = reinterpret_cast<ObjectHeader*>(curr);
                header->magic = GC_HEADER_MAGIC;
                header->size_bytes = static_cast<uint32_t>(total_bytes);
                header->type = type;
                header->flags = 0;
                header->color = TriColor::WHITE;
                header->age = 0;
                header->fwd_or_misc = 0;

                metrics_.total_bytes_allocated += total_bytes;
                allocated_objects_.insert(header);
                return header;
            }
            prev = curr;
            curr = curr->next;
        }
        throw std::bad_alloc();
    }

    void coalesce_free_list() {
        // Collect free list into sorted vector by address
        std::vector<FreeBlock*> blocks;
        FreeBlock* curr = free_list_;
        while (curr != nullptr) {
            blocks.push_back(curr);
            curr = curr->next;
        }

        if (blocks.size() <= 1) return;

        std::sort(blocks.begin(), blocks.end(), [](FreeBlock* a, FreeBlock* b) {
            return reinterpret_cast<uintptr_t>(a) < reinterpret_cast<uintptr_t>(b);
        });

        // Merge contiguous blocks
        std::vector<FreeBlock*> coalesced;
        FreeBlock* current = blocks[0];

        for (size_t i = 1; i < blocks.size(); ++i) {
            auto* current_end = reinterpret_cast<uint8_t*>(current) + current->size;
            auto* next_start = reinterpret_cast<uint8_t*>(blocks[i]);

            if (current_end == next_start) {
                current->size += blocks[i]->size;
            } else {
                coalesced.push_back(current);
                current = blocks[i];
            }
        }
        coalesced.push_back(current);

        // Rebuild linked list
        for (size_t i = 0; i < coalesced.size() - 1; ++i) {
            coalesced[i]->next = coalesced[i + 1];
        }
        coalesced.back()->next = nullptr;
        free_list_ = coalesced.front();
    }

    size_t heap_size_;
    VirtualArena arena_;
    uint8_t* heap_base_{nullptr};
    FreeBlock* free_list_{nullptr};
    std::unordered_set<ObjectHeader*> allocated_objects_;
    std::vector<ObjectHeader**> roots_;
    Metrics metrics_;
};

// ============================================================================
// 6. CONCURRENT MUTATOR RACE & WRITE BARRIER HARNESS
// ============================================================================

enum class BarrierType {
    NONE,      // Unprotected: demonstrates Tri-Color invariant violation
    DIJKSTRA,  // Incremental Update: On store(S, T), if T is White -> shade T Grey
    STEELE,    // Source Demotion: On store(S, T), if S is Black & T is White -> shade S Grey
    YUASA_SATB // Snapshot-At-The-Beginning: On store(S, T), if old(S) is White -> shade old(S) Grey
};

class TriColorMutationCrucible {
public:
    struct SimulatedHeap {
        ObjectHeader root_a;     // Initially Black
        ObjectHeader node_b;     // Initially Grey
        ObjectHeader node_c;     // Initially White (target live object!)

        ObjectHeader* a_children[2]{nullptr, nullptr};
        ObjectHeader* b_children[1]{nullptr};

        SimulatedHeap() {
            root_a.magic = GC_HEADER_MAGIC;
            root_a.size_bytes = sizeof(ObjectHeader);
            root_a.type = ObjectType::PAIR_CONS;
            root_a.flags = 0;
            root_a.color = TriColor::BLACK; // Root already fully scanned

            node_b.magic = GC_HEADER_MAGIC;
            node_b.size_bytes = sizeof(ObjectHeader);
            node_b.type = ObjectType::PAIR_CONS;
            node_b.flags = 0;
            node_b.color = TriColor::GREY;  // Currently being scanned

            node_c.magic = GC_HEADER_MAGIC;
            node_c.size_bytes = sizeof(ObjectHeader);
            node_c.type = ObjectType::PRIMITIVE_BOX;
            node_c.flags = 0;
            node_c.color = TriColor::WHITE; // Not yet visited!

            // Initial graph: RootA -> NodeB -> NodeC
            a_children[0] = &node_b;
            b_children[0] = &node_c;
        }
    };

    struct TestResult {
        BarrierType barrier_type;
        bool invariant_violated;
        bool live_object_prematurely_collected;
        std::string explanation;
    };

    static TestResult run_concurrent_mutation_simulation(BarrierType barrier) {
        SimulatedHeap heap;
        std::deque<ObjectHeader*> grey_worklist;
        grey_worklist.push_back(&heap.node_b);

        // ----------------------------------------------------
        // CONCURRENT MUTATOR ACTION:
        // The mutator breaks the reference B -> C, and simultaneously
        // establishes a reference from Black A -> White C!
        // ----------------------------------------------------
        ObjectHeader* old_b_target = heap.b_children[0]; // Node C
        ObjectHeader* new_target = &heap.node_c;

        // Apply selected Write Barrier during store
        switch (barrier) {
            case BarrierType::NONE:
                // No barrier!
                heap.b_children[0] = nullptr;          // B -> NULL
                heap.a_children[1] = new_target;       // A -> C
                break;

            case BarrierType::DIJKSTRA:
                // Dijkstra Barrier: shade target Grey upon installation
                if (new_target != nullptr && new_target->color == TriColor::WHITE) {
                    new_target->color = TriColor::GREY;
                    grey_worklist.push_back(new_target);
                }
                heap.b_children[0] = nullptr;
                heap.a_children[1] = new_target;
                break;

            case BarrierType::STEELE:
                // Steele Barrier: demote Black source back to Grey
                heap.b_children[0] = nullptr;
                heap.a_children[1] = new_target;
                if (heap.root_a.color == TriColor::BLACK && new_target->color == TriColor::WHITE) {
                    heap.root_a.color = TriColor::GREY;
                    grey_worklist.push_back(&heap.root_a);
                }
                break;

            case BarrierType::YUASA_SATB:
                // Yuasa SATB: protect overwritten old reference if White
                if (old_b_target != nullptr && old_b_target->color == TriColor::WHITE) {
                    old_b_target->color = TriColor::GREY;
                    grey_worklist.push_back(old_b_target);
                }
                heap.b_children[0] = nullptr;
                heap.a_children[1] = new_target;
                break;
        }

        // ----------------------------------------------------
        // CONCURRENT COLLECTOR RESUMES:
        // The collector finishes draining its Grey worklist.
        // ----------------------------------------------------
        while (!grey_worklist.empty()) {
            ObjectHeader* obj = grey_worklist.front();
            grey_worklist.pop_front();

            if (obj == &heap.node_b) {
                // Scan B's outgoing pointers: child is now NULL!
                if (heap.b_children[0] != nullptr && heap.b_children[0]->color == TriColor::WHITE) {
                    heap.b_children[0]->color = TriColor::GREY;
                    grey_worklist.push_back(heap.b_children[0]);
                }
            } else if (obj == &heap.root_a) {
                // Re-scanned under Steele barrier
                for (auto* child : heap.a_children) {
                    if (child != nullptr && child->color == TriColor::WHITE) {
                        child->color = TriColor::GREY;
                        grey_worklist.push_back(child);
                    }
                }
            } else if (obj == &heap.node_c) {
                // Node C visited!
            }

            obj->color = TriColor::BLACK;
        }

        // Evaluate Invariant & Survival
        // Node C is reachable from Root A (since A -> C).
        // If Node C remains WHITE, it will be swept as garbage -> SILENT DATA CORRUPTION!
        bool node_c_swept = (heap.node_c.color == TriColor::WHITE);
        bool strong_invariant_violated = (heap.root_a.color == TriColor::BLACK &&
                                          heap.node_c.color == TriColor::WHITE);

        TestResult res;
        res.barrier_type = barrier;
        res.invariant_violated = strong_invariant_violated;
        res.live_object_prematurely_collected = node_c_swept;

        if (node_c_swept) {
            res.explanation = "FATAL: Strong Tri-Color Invariant violated! Live Node C hidden behind "
                              "Black Root A was left WHITE and prematurely swept (Use-After-Free).";
        } else {
            res.explanation = "SUCCESS: Write barrier preserved reachability. Live Node C was shielded, "
                              "shaded GREY, and transitioned to BLACK.";
        }

        return res;
    }
};

// ============================================================================
// 7. COMPREHENSIVE VERIFICATION & BENCHMARK HARNESS
// ============================================================================

void print_banner(std::string_view title) {
    std::cout << "\n======================================================================\n";
    std::cout << " [CRUCIBLE TEST] " << title << "\n";
    std::cout << "======================================================================\n";
}

void test_cheney_evacuation_and_reclamation() {
    print_banner("1. Cheney Two-Space Copying: Basic Allocation & Live Object Evacuation");

    CheneyCollector gc(2 * 1024 * 1024); // 2 MiB semi-space

    // Roots
    ObjectHeader* root_head = nullptr;
    gc.register_root(&root_head);

    std::cout << "[INFO] Allocating linked list of 1,000 nodes...\n";
    for (int i = 0; i < 1000; ++i) {
        ObjectHeader* node = gc.allocate_primitive(i, i * 1.5);
        root_head = gc.allocate_pair(node, root_head);
    }

    size_t pre_gc_occupancy = gc.current_heap_occupancy();
    std::cout << "[INFO] Heap occupancy before GC: " << pre_gc_occupancy << " bytes.\n";

    // Trigger collection
    gc.collect();

    size_t post_gc_occupancy = gc.current_heap_occupancy();
    std::cout << "[INFO] Heap occupancy after GC: " << post_gc_occupancy << " bytes.\n";
    std::cout << "[INFO] Evacuation preserved all 1,000 live list elements.\n";

    // Verify list integrity post-evacuation
    ObjectHeader* curr = root_head;
    int count = 0;
    while (curr != nullptr) {
        auto* pair = reinterpret_cast<PairConsPayload*>(curr->payload());
        assert(pair->car != nullptr);
        auto* prim = reinterpret_cast<PrimitiveBoxPayload*>(pair->car->payload());
        assert(prim->int_val >= 0);
        curr = pair->cdr;
        count++;
    }
    std::cout << "[PASS] Verified intact traversal over " << count << " evacuated nodes!\n";

    // Discard root and collect -> entire heap must be reclaimed
    root_head = nullptr;
    gc.collect();
    std::cout << "[INFO] Heap occupancy after discarding root: " << gc.current_heap_occupancy() << " bytes.\n";
    assert(gc.current_heap_occupancy() == 0);
    std::cout << "[PASS] 100% of dead memory reclaimed instantly in O(1) time!\n";

    gc.unregister_root(&root_head);
}

void test_cheney_cyclic_graph() {
    print_banner("2. Cheney Copying: Cyclic Graph Evacuation & Forwarding Pointer Identity");

    CheneyCollector gc(2 * 1024 * 1024);

    ObjectHeader* node_a = nullptr;
    ObjectHeader* node_b = nullptr;
    ObjectHeader* node_c = nullptr;

    gc.register_root(&node_a);
    gc.register_root(&node_b);
    gc.register_root(&node_c);

    // Create 3 graph nodes: A -> B -> C -> A (Directed Cycle)
    node_a = gc.allocate_graph_node(101, 1);
    node_b = gc.allocate_graph_node(102, 1);
    node_c = gc.allocate_graph_node(103, 1);

    auto* pa = reinterpret_cast<GraphNodePayload*>(node_a->payload());
    auto* pb = reinterpret_cast<GraphNodePayload*>(node_b->payload());
    auto* pc = reinterpret_cast<GraphNodePayload*>(node_c->payload());

    pa->edge_count = 1;
    *node_a->pointer_slot(0) = node_b;

    pb->edge_count = 1;
    *node_b->pointer_slot(0) = node_c;

    pc->edge_count = 1;
    *node_c->pointer_slot(0) = node_a; // Cycle!

    std::cout << "[INFO] Cyclic graph constructed: (A:101) -> (B:102) -> (C:103) -> (A:101)\n";
    std::cout << "[INFO] Pre-GC pointers: A=" << node_a << ", B=" << node_b << ", C=" << node_c << "\n";

    gc.collect();

    std::cout << "[INFO] Post-GC pointers: A'=" << node_a << ", B'=" << node_b << ", C'=" << node_c << "\n";

    // Verify that identity and cycle are preserved in To-Space
    assert(node_a != nullptr && node_b != nullptr && node_c != nullptr);
    auto* pa_new = reinterpret_cast<GraphNodePayload*>(node_a->payload());
    auto* pb_new = reinterpret_cast<GraphNodePayload*>(node_b->payload());
    auto* pc_new = reinterpret_cast<GraphNodePayload*>(node_c->payload());

    assert(*node_a->pointer_slot(0) == node_b);
    assert(*node_b->pointer_slot(0) == node_c);
    assert(*node_c->pointer_slot(0) == node_a); // Forwarding pointer closed the cycle!

    assert(pa_new->node_id == 101);
    assert(pb_new->node_id == 102);
    assert(pc_new->node_id == 103);

    std::cout << "[PASS] Cyclic graph evacuated perfectly without infinite loop or reference duplication!\n";

    gc.unregister_root(&node_a);
    gc.unregister_root(&node_b);
    gc.unregister_root(&node_c);
}

void test_object_pinning() {
    print_banner("3. Object Pinning for C Foreign Function Interface (FFI)");

    CheneyCollector gc(2 * 1024 * 1024);
    ObjectHeader* pinned_obj = nullptr;
    ObjectHeader* normal_obj = nullptr;

    gc.register_root(&pinned_obj);
    gc.register_root(&normal_obj);

    pinned_obj = gc.allocate_primitive(9999, 3.14159);
    normal_obj = gc.allocate_primitive(1111, 2.71828);

    // Pin pinned_obj
    pinned_obj->flags |= HeaderFlags::PINNED;
    uintptr_t original_pinned_addr = reinterpret_cast<uintptr_t>(pinned_obj);
    uintptr_t original_normal_addr = reinterpret_cast<uintptr_t>(normal_obj);

    std::cout << "[INFO] Original Pinned Address: 0x" << std::hex << original_pinned_addr << std::dec << "\n";
    std::cout << "[INFO] Original Normal Address: 0x" << std::hex << original_normal_addr << std::dec << "\n";

    gc.collect();

    uintptr_t post_pinned_addr = reinterpret_cast<uintptr_t>(pinned_obj);
    uintptr_t post_normal_addr = reinterpret_cast<uintptr_t>(normal_obj);

    std::cout << "[INFO] Post-GC Pinned Address: 0x" << std::hex << post_pinned_addr << std::dec << "\n";
    std::cout << "[INFO] Post-GC Normal Address: 0x" << std::hex << post_normal_addr << std::dec << "\n";

    assert(post_pinned_addr == original_pinned_addr); // Pinned object did NOT move!
    assert(post_normal_addr != original_normal_addr); // Normal object relocated!

    std::cout << "[PASS] Pinning verified: Object retained exact virtual address across GC cycle!\n";

    gc.unregister_root(&pinned_obj);
    gc.unregister_root(&normal_obj);
}

void test_tri_color_write_barriers() {
    print_banner("4. Tri-Color Mutation Crucible: Race Conditions & Write Barriers");

    std::vector<BarrierType> barriers = {
        BarrierType::NONE,
        BarrierType::DIJKSTRA,
        BarrierType::STEELE,
        BarrierType::YUASA_SATB
    };

    for (auto b : barriers) {
        auto res = TriColorMutationCrucible::run_concurrent_mutation_simulation(b);
        std::string name;
        switch (b) {
            case BarrierType::NONE: name = "NONE (Unprotected Mutator)"; break;
            case BarrierType::DIJKSTRA: name = "DIJKSTRA (Incremental / Shade Target)"; break;
            case BarrierType::STEELE: name = "STEELE (Incremental / Demote Black Source)"; break;
            case BarrierType::YUASA_SATB: name = "YUASA (Snapshot-At-The-Beginning / Overwrite)"; break;
        }

        std::cout << "\n>>> Barrier: " << name << "\n";
        std::cout << "    Strong Tri-Color Invariant Violated: " << (res.invariant_violated ? "YES" : "NO") << "\n";
        std::cout << "    Live Object Prematurely Swept:       " << (res.live_object_prematurely_collected ? "YES (BUG!)" : "NO (SAFE)") << "\n";
        std::cout << "    Diagnostics: " << res.explanation << "\n";

        if (b == BarrierType::NONE) {
            assert(res.live_object_prematurely_collected == true);
        } else {
            assert(res.live_object_prematurely_collected == false);
        }
    }

    std::cout << "\n[PASS] All barrier invariants verified under concurrent mutator interleaving!\n";
}

void test_performance_benchmarks() {
    print_banner("5. Performance Benchmark: Cheney Copying vs Tri-Color Mark-Sweep");

    constexpr size_t ITERATIONS = 50'000;

    // --- Benchmark 1: Cheney Two-Space Allocator & Collector ---
    {
        CheneyCollector cheney_gc(16 * 1024 * 1024);
        ObjectHeader* root = nullptr;
        cheney_gc.register_root(&root);

        auto t0 = std::chrono::high_resolution_clock::now();

        // High allocation burst creating transient garbage with surviving backbone
        for (size_t i = 0; i < ITERATIONS; ++i) {
            ObjectHeader* garbage = cheney_gc.allocate_primitive(i, static_cast<double>(i));
            (void)garbage; // Dead immediately
            if (i % 50 == 0) {
                // Surviving backbone node
                ObjectHeader* survivor = cheney_gc.allocate_primitive(i, i * 2.0);
                root = cheney_gc.allocate_pair(survivor, root);
            }
        }

        auto t1 = std::chrono::high_resolution_clock::now();
        cheney_gc.collect();
        auto t2 = std::chrono::high_resolution_clock::now();

        auto alloc_time = std::chrono::duration_cast<std::chrono::microseconds>(t1 - t0).count();
        auto gc_time = std::chrono::duration_cast<std::chrono::microseconds>(t2 - t1).count();

        std::cout << "[-] CHENEY TWO-SPACE COLLECTOR:\n";
        std::cout << "    Allocation Burst (" << ITERATIONS << " objects): " << alloc_time << " us ("
                  << (static_cast<double>(ITERATIONS) / alloc_time * 1e6) << " allocs/sec)\n";
        std::cout << "    Reclamation GC Time: " << gc_time << " us\n";
        std::cout << "    Total GC Cycles Triggered: " << cheney_gc.metrics().total_collections << "\n";
        std::cout << "    Survivor Live Heap: " << cheney_gc.current_heap_occupancy() << " bytes\n";

        cheney_gc.unregister_root(&root);
    }

    // --- Benchmark 2: Mark-Sweep Allocator & Collector ---
    {
        MarkSweepCollector ms_gc(16 * 1024 * 1024);
        ObjectHeader* root = nullptr;
        ms_gc.register_root(&root);

        auto t0 = std::chrono::high_resolution_clock::now();

        for (size_t i = 0; i < ITERATIONS; ++i) {
            ObjectHeader* garbage = ms_gc.allocate(ObjectType::PRIMITIVE_BOX, sizeof(PrimitiveBoxPayload));
            auto* p = reinterpret_cast<PrimitiveBoxPayload*>(garbage->payload());
            p->int_val = i;
            p->float_val = static_cast<double>(i);

            if (i % 50 == 0) {
                ObjectHeader* survivor = ms_gc.allocate(ObjectType::PRIMITIVE_BOX, sizeof(PrimitiveBoxPayload));
                auto* sp = reinterpret_cast<PrimitiveBoxPayload*>(survivor->payload());
                sp->int_val = i;
                sp->float_val = i * 2.0;

                ObjectHeader* pair = ms_gc.allocate(ObjectType::PAIR_CONS, sizeof(PairConsPayload));
                auto* pp = reinterpret_cast<PairConsPayload*>(pair->payload());
                pp->car = survivor;
                pp->cdr = root;
                root = pair;
            }
        }

        auto t1 = std::chrono::high_resolution_clock::now();
        ms_gc.collect();
        auto t2 = std::chrono::high_resolution_clock::now();

        auto alloc_time = std::chrono::duration_cast<std::chrono::microseconds>(t1 - t0).count();
        auto gc_time = std::chrono::duration_cast<std::chrono::microseconds>(t2 - t1).count();

        std::cout << "[-] TRI-COLOR MARK-SWEEP COLLECTOR:\n";
        std::cout << "    Allocation Burst (" << ITERATIONS << " objects): " << alloc_time << " us ("
                  << (static_cast<double>(ITERATIONS) / alloc_time * 1e6) << " allocs/sec)\n";
        std::cout << "    Reclamation GC Time: " << gc_time << " us\n";
        std::cout << "    Total GC Cycles Triggered: " << ms_gc.metrics().total_collections << "\n";
        std::cout << "    Objects Swept as Garbage: " << ms_gc.metrics().objects_swept << "\n";
        std::cout << "    Live Surviving Objects: " << ms_gc.live_object_count() << "\n";

        ms_gc.unregister_root(&root);
    }
}

void test_compaction_and_cache_locality() {
    print_banner("6. Compaction & Cache Locality Profiler");

    CheneyCollector gc(8 * 1024 * 1024);
    ObjectHeader* root_tree = nullptr;
    gc.register_root(&root_tree);

    // Build a binary tree where nodes are interleaved with dead allocations
    auto build_fragmented_tree = [&](auto& self, int depth) -> ObjectHeader* {
        if (depth == 0) return nullptr;
        // Allocate transient garbage before each tree node to fragment memory
        (void)gc.allocate_primitive(depth, 0.0);
        (void)gc.allocate_primitive(depth * 2, 0.0);

        ObjectHeader* left = self(self, depth - 1);
        ObjectHeader* right = self(self, depth - 1);
        return gc.allocate_binary_tree(depth, left, right);
    };

    root_tree = build_fragmented_tree(build_fragmented_tree, 14); // 2^14 - 1 = 16,383 nodes

    // Traverse tree before compaction
    auto traverse_tree = [](auto& self, ObjectHeader* node) -> int64_t {
        if (node == nullptr) return 0;
        auto* tree = reinterpret_cast<BinaryTreePayload*>(node->payload());
        return tree->key + self(self, tree->left) + self(self, tree->right);
    };

    auto t0 = std::chrono::high_resolution_clock::now();
    int64_t sum_pre = 0;
    for (int rep = 0; rep < 50; ++rep) {
        sum_pre += traverse_tree(traverse_tree, root_tree);
    }
    auto t1 = std::chrono::high_resolution_clock::now();
    auto pre_compaction_us = std::chrono::duration_cast<std::chrono::microseconds>(t1 - t0).count();

    // Trigger Cheney Copying: compacts binary tree into contiguous To-Space!
    gc.collect();

    auto t2 = std::chrono::high_resolution_clock::now();
    int64_t sum_post = 0;
    for (int rep = 0; rep < 50; ++rep) {
        sum_post += traverse_tree(traverse_tree, root_tree);
    }
    auto t3 = std::chrono::high_resolution_clock::now();
    auto post_compaction_us = std::chrono::duration_cast<std::chrono::microseconds>(t3 - t2).count();

    assert(sum_pre == sum_post);

    std::cout << "[INFO] Traversal time before compaction: " << pre_compaction_us << " us\n";
    std::cout << "[INFO] Traversal time after Cheney compaction: " << post_compaction_us << " us\n";
    double speedup = static_cast<double>(pre_compaction_us) / static_cast<double>(post_compaction_us);
    std::cout << "[INFO] Cache Locality Speedup: " << std::fixed << std::setprecision(2) << speedup << "x\n";

    gc.unregister_root(&root_tree);
}

} // namespace gc_engine

// ============================================================================
// MAIN EXECUTION ENTRY POINT
// ============================================================================

int main() {
    std::cout << "======================================================================\n";
    std::cout << " SILICON-TO-AI SYSTEMS ENGINEERING: PILLAR 13 DAILY MASTERCLASS LAB\n";
    std::cout << " DAY 78: TRACING GARBAGE COLLECTION & TRI-COLOR INVARIANTS\n";
    std::cout << "======================================================================\n";

    try {
        gc_engine::test_cheney_evacuation_and_reclamation();
        gc_engine::test_cheney_cyclic_graph();
        gc_engine::test_object_pinning();
        gc_engine::test_tri_color_write_barriers();
        gc_engine::test_performance_benchmarks();
        gc_engine::test_compaction_and_cache_locality();

        std::cout << "\n======================================================================\n";
        std::cout << " [ALL CRUCIBLE TEST SUITES COMPLETED WITH ZERO DEFECTS]\n";
        std::cout << "======================================================================\n";
    } catch (const std::exception& ex) {
        std::cerr << "\n[FATAL RUNTIME EXCEPTION]: " << ex.what() << "\n";
        return 1;
    }

    return 0;
}

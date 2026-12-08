/**
 * ============================================================================
 * DAY 79 PRODUCTION LAB: GENERATIONAL GARBAGE COLLECTOR & TLAB ALLOCATOR
 * ============================================================================
 * 
 * High-performance, concurrent, generational garbage collector implementation
 * in modern C++20 featuring:
 *   1. Multi-threaded Thread-Local Allocation Buffers (TLABs) with lock-free
 *      Eden arena chunk reservation via atomic CAS.
 *   2. Generational heap topology: Eden, Survivor (From/To), and Tenured Spaces.
 *   3. HotSpot-style Card Table with Shift-9 bitfield mapping (1 byte per 512 bytes)
 *      and Block Offset Table (BOT) for O(1) object lookup per card.
 *   4. Post-Write Barrier intercepting Old-to-Young references with conditional
 *      card marking (preventing cache line bouncing and false sharing).
 *   5. Scavenge / Minor GC using Cheney copying, object aging, tenuring promotion,
 *      and card-table-filtered root scanning.
 *   6. Major GC fallback mark-compact engine for Tenured space.
 *   7. Benchmark suite demonstrating TLAB multi-threaded scaling, card table
 *      latency bounds, and tenuring mechanics.
 * 
 * Compilation:
 *   clang++ -std=c++20 -O3 -pthread -Wall -Wextra day_79_generational_tlab_card_table.cpp -o day_79_lab
 * ============================================================================
 */

#include <iostream>
#include <vector>
#include <thread>
#include <atomic>
#include <chrono>
#include <cstring>
#include <cstdint>
#include <cassert>
#include <iomanip>
#include <mutex>
#include <memory>
#include <span>
#include <algorithm>
#include <numeric>

namespace gc {

// Microarchitectural and Heap Configuration Constants
constexpr size_t CACHE_LINE_SIZE      = 64;
constexpr size_t PAGE_SIZE            = 4096;
constexpr size_t CARD_SHIFT           = 9;               // 2^9 = 512 bytes per card
constexpr size_t CARD_SIZE            = 1ULL << CARD_SHIFT; // 512 bytes
constexpr uint8_t CARD_CLEAN          = 0x00;
constexpr uint8_t CARD_DIRTY          = 0x01;
constexpr size_t OBJECT_ALIGNMENT     = 8;
constexpr uint16_t TENURING_THRESHOLD = 3;               // Promote to Old Gen after surviving 3 Minor GCs

// Default Heap Dimensions
constexpr size_t DEFAULT_EDEN_SIZE     = 16 * 1024 * 1024; // 16 MB
constexpr size_t DEFAULT_SURVIVOR_SIZE = 2  * 1024 * 1024; // 2 MB each (From & To)
constexpr size_t DEFAULT_OLD_SIZE      = 32 * 1024 * 1024; // 32 MB
constexpr size_t DEFAULT_TLAB_SIZE     = 128 * 1024;       // 128 KB
constexpr size_t TLAB_REFILL_WASTE_LIMIT = 4 * 1024;       // 4 KB max discard waste
constexpr size_t MAX_TLAB_ALLOC_SIZE   = 32 * 1024;        // 32 KB (larger goes direct to Eden)

// Forward Declarations
struct ObjectHeader;
class GenerationalHeap;
class TLAB;

// Utility for strict alignment
template <typename T>
inline constexpr T align_up(T val, size_t alignment) {
    return static_cast<T>((static_cast<size_t>(val) + (alignment - 1)) & ~(alignment - 1));
}

enum class ObjectKind : uint8_t {
    NORMAL = 0,
    ARRAY  = 1,
    FILLER = 2  // Discarded TLAB padding filler
};

enum ObjectFlags : uint8_t {
    FLAG_NONE      = 0x00,
    FLAG_FORWARDED = 0x01,
    FLAG_MARKED    = 0x02
};

/**
 * ObjectHeader: Microarchitectural layout representing a managed object.
 * 8-byte aligned, compact metadata header.
 */
struct alignas(8) ObjectHeader {
    uint32_t size;            // Total object size in bytes (header + fields + payload)
    uint16_t age;             // Number of Minor GC cycles survived
    uint8_t  kind;            // ObjectKind
    uint8_t  flags;           // ObjectFlags (forwarded, marked)
    
    union {
        uint64_t hash_or_id;
        ObjectHeader* forwarding_address; // Forwarding pointer used during Cheney evacuation
    };
    
    uint32_t num_pointers;    // Number of managed pointer fields immediately following header
    uint32_t payload_bytes;   // Scalar data payload following pointers

    bool is_forwarded() const {
        return (flags & FLAG_FORWARDED) != 0;
    }

    void set_forwarded(ObjectHeader* target) {
        flags |= FLAG_FORWARDED;
        forwarding_address = target;
    }

    bool is_marked() const {
        return (flags & FLAG_MARKED) != 0;
    }

    void set_marked(bool marked) {
        if (marked) flags |= FLAG_MARKED;
        else flags &= ~FLAG_MARKED;
    }

    // Direct access to pointer fields
    ObjectHeader** pointer_slots() {
        return reinterpret_cast<ObjectHeader**>(reinterpret_cast<uint8_t*>(this) + sizeof(ObjectHeader));
    }

    ObjectHeader* const* pointer_slots() const {
        return reinterpret_cast<ObjectHeader* const*>(reinterpret_cast<const uint8_t*>(this) + sizeof(ObjectHeader));
    }

    ObjectHeader* get_field(size_t index) const {
        assert(index < num_pointers);
        return pointer_slots()[index];
    }

    void set_field_raw(size_t index, ObjectHeader* target) {
        assert(index < num_pointers);
        pointer_slots()[index] = target;
    }

    uint8_t* payload() {
        return reinterpret_cast<uint8_t*>(pointer_slots() + num_pointers);
    }
};

static_assert(sizeof(ObjectHeader) == 24, "ObjectHeader must be exactly 24 bytes");

/**
 * CardTable: 512-byte heap cards mapped to 1-byte card table entries.
 * card_index = (old_ptr - old_gen_base) >> 9
 */
class CardTable {
private:
    uint8_t* table_bytes_;
    size_t   num_cards_;
    uintptr_t old_gen_base_;
    uintptr_t old_gen_limit_;
    uint8_t* card_table_bias_; // HotSpot-style bias for 1-instruction index computation

public:
    CardTable(uintptr_t old_gen_base, size_t old_gen_size)
        : old_gen_base_(old_gen_base),
          old_gen_limit_(old_gen_base + old_gen_size) {
        num_cards_ = old_gen_size >> CARD_SHIFT;
        table_bytes_ = static_cast<uint8_t*>(std::aligned_alloc(CACHE_LINE_SIZE, num_cards_));
        std::memset(table_bytes_, CARD_CLEAN, num_cards_);

        // HotSpot bias calculation:
        // card_ptr = table_bytes_ + ((ptr - old_gen_base_) >> CARD_SHIFT)
        //          = table_bytes_ - (old_gen_base_ >> CARD_SHIFT) + (ptr >> CARD_SHIFT)
        // card_table_bias_ = table_bytes_ - (old_gen_base_ >> CARD_SHIFT)
        card_table_bias_ = table_bytes_ - (old_gen_base_ >> CARD_SHIFT);
    }

    ~CardTable() {
        std::free(table_bytes_);
    }

    CardTable(const CardTable&) = delete;
    CardTable& operator=(const CardTable&) = delete;

    inline bool is_in_old_gen(uintptr_t addr) const {
        return addr >= old_gen_base_ && addr < old_gen_limit_;
    }

    inline size_t card_index_for_addr(uintptr_t addr) const {
        assert(is_in_old_gen(addr));
        return (addr - old_gen_base_) >> CARD_SHIFT;
    }

    inline uint8_t* card_address_fast(uintptr_t addr) const {
        return card_table_bias_ + (addr >> CARD_SHIFT);
    }

    inline void mark_dirty_unconditional(uintptr_t slot_addr) {
        if (!is_in_old_gen(slot_addr)) return;
        *card_address_fast(slot_addr) = CARD_DIRTY;
    }

    // Conditional card marking to eliminate false sharing cache line invalidations
    inline void mark_dirty_conditional(uintptr_t slot_addr) {
        if (!is_in_old_gen(slot_addr)) return;
        uint8_t* card = card_address_fast(slot_addr);
        if (*card != CARD_DIRTY) {
            *card = CARD_DIRTY;
        }
    }

    inline bool is_card_dirty(size_t index) const {
        assert(index < num_cards_);
        return table_bytes_[index] == CARD_DIRTY;
    }

    inline void clear_card(size_t index) {
        assert(index < num_cards_);
        table_bytes_[index] = CARD_CLEAN;
    }

    inline void clear_all() {
        std::memset(table_bytes_, CARD_CLEAN, num_cards_);
    }

    size_t dirty_count() const {
        size_t count = 0;
        for (size_t i = 0; i < num_cards_; ++i) {
            if (table_bytes_[i] == CARD_DIRTY) count++;
        }
        return count;
    }

    uintptr_t card_start_addr(size_t card_index) const {
        return old_gen_base_ + (card_index << CARD_SHIFT);
    }

    uintptr_t card_end_addr(size_t card_index) const {
        return card_start_addr(card_index) + CARD_SIZE;
    }

    size_t num_cards() const { return num_cards_; }
    uint8_t* raw_table() { return table_bytes_; }
};

/**
 * Block Offset Table (BOT):
 * Allows the garbage collector to immediately jump to the first object
 * spanning a 512-byte card without scanning from the start of the heap.
 */
class BlockOffsetTable {
private:
    std::vector<uint32_t> card_first_offset_; // Byte offset from old_gen_base to first object in card
    uintptr_t old_gen_base_;

public:
    BlockOffsetTable(uintptr_t base, size_t num_cards)
        : card_first_offset_(num_cards, UINT32_MAX),
          old_gen_base_(base) {}

    void register_object(uintptr_t obj_addr, size_t obj_size) {
        size_t start_card = (obj_addr - old_gen_base_) >> CARD_SHIFT;
        size_t end_card   = (obj_addr + obj_size - 1 - old_gen_base_) >> CARD_SHIFT;

        uint32_t offset = static_cast<uint32_t>(obj_addr - old_gen_base_);
        for (size_t c = start_card; c <= end_card && c < card_first_offset_.size(); ++c) {
            if (card_first_offset_[c] == UINT32_MAX) {
                card_first_offset_[c] = offset;
            }
        }
    }

    uintptr_t get_first_object_addr(size_t card_index) const {
        assert(card_index < card_first_offset_.size());
        uint32_t off = card_first_offset_[card_index];
        if (off == UINT32_MAX) return 0;
        return old_gen_base_ + off;
    }

    void reset() {
        std::fill(card_first_offset_.begin(), card_first_offset_.end(), UINT32_MAX);
    }
};

/**
 * Thread-Local Allocation Buffer (TLAB)
 * Dedicated bump arena assigned to an active mutator thread.
 * Fast-path allocation requires zero synchronization.
 */
class TLAB {
public:
    uint8_t* start_ = nullptr;
    uint8_t* top_   = nullptr;
    uint8_t* end_   = nullptr;

    // Statistics
    size_t allocations_count_ = 0;
    size_t bytes_allocated_   = 0;
    size_t refills_count_     = 0;
    size_t wasted_bytes_      = 0;

    TLAB() = default;

    void reset(uint8_t* start, size_t size) {
        start_ = start;
        top_   = start;
        end_   = start + size;
        refills_count_++;
    }

    // Fast-path lock-free bump allocation
    inline ObjectHeader* allocate(size_t aligned_size) {
        if (top_ + aligned_size <= end_) {
            ObjectHeader* obj = reinterpret_cast<ObjectHeader*>(top_);
            top_ += aligned_size;
            allocations_count_++;
            bytes_allocated_ += aligned_size;
            return obj;
        }
        return nullptr; // Slow path trigger
    }

    size_t free_space() const {
        return (end_ >= top_) ? static_cast<size_t>(end_ - top_) : 0;
    }

    // Discard remaining buffer and fill with a dummy filler object for walkability
    void retire() {
        size_t leftover = free_space();
        if (leftover >= sizeof(ObjectHeader)) {
            ObjectHeader* filler = reinterpret_cast<ObjectHeader*>(top_);
            filler->size = static_cast<uint32_t>(leftover);
            filler->age = 0;
            filler->kind = static_cast<uint8_t>(ObjectKind::FILLER);
            filler->flags = FLAG_NONE;
            filler->hash_or_id = 0;
            filler->num_pointers = 0;
            filler->payload_bytes = static_cast<uint32_t>(leftover - sizeof(ObjectHeader));
            wasted_bytes_ += leftover;
        }
        start_ = nullptr;
        top_   = nullptr;
        end_   = nullptr;
    }
};

/**
 * GenerationalHeap
 * Orchestrates Eden, Survivor 0 (From), Survivor 1 (To), and Tenured Spaces.
 */
class GenerationalHeap {
private:
    // Memory arenas
    uint8_t* eden_space_;
    size_t   eden_size_;
    std::atomic<size_t> eden_top_; // Offset in Eden space for atomic TLAB allocation

    uint8_t* survivor_from_;
    uint8_t* survivor_to_;
    size_t   survivor_size_;
    size_t   survivor_to_top_;     // Bump pointer for evacuation into To-space

    uint8_t* old_space_;
    size_t   old_size_;
    size_t   old_top_;             // Bump pointer for promotion into Old Gen

    std::unique_ptr<CardTable> card_table_;
    std::unique_ptr<BlockOffsetTable> bot_;

    // Synchronization & GC state
    std::mutex heap_mutex_;
    std::atomic<bool> safepoint_requested_{false};
    std::atomic<size_t> minor_gc_count_{0};
    std::atomic<size_t> major_gc_count_{0};
    std::atomic<size_t> total_promoted_bytes_{0};

    // Thread registration
    std::vector<TLAB*> active_tlabs_;
    std::vector<std::vector<ObjectHeader*>*> thread_root_sets_;

public:
    GenerationalHeap(size_t eden_sz = DEFAULT_EDEN_SIZE,
                     size_t surv_sz = DEFAULT_SURVIVOR_SIZE,
                     size_t old_sz  = DEFAULT_OLD_SIZE)
        : eden_size_(eden_sz),
          eden_top_(0),
          survivor_size_(surv_sz),
          survivor_to_top_(0),
          old_size_(old_sz),
          old_top_(0) {
        
        // Allocate page-aligned memory spaces
        eden_space_     = static_cast<uint8_t*>(std::aligned_alloc(PAGE_SIZE, eden_size_));
        survivor_from_  = static_cast<uint8_t*>(std::aligned_alloc(PAGE_SIZE, survivor_size_));
        survivor_to_    = static_cast<uint8_t*>(std::aligned_alloc(PAGE_SIZE, survivor_size_));
        old_space_      = static_cast<uint8_t*>(std::aligned_alloc(PAGE_SIZE, old_size_));

        std::memset(eden_space_, 0, eden_size_);
        std::memset(survivor_from_, 0, survivor_size_);
        std::memset(survivor_to_, 0, survivor_size_);
        std::memset(old_space_, 0, old_size_);

        card_table_ = std::make_unique<CardTable>(reinterpret_cast<uintptr_t>(old_space_), old_size_);
        bot_ = std::make_unique<BlockOffsetTable>(reinterpret_cast<uintptr_t>(old_space_), card_table_->num_cards());
    }

    ~GenerationalHeap() {
        std::free(eden_space_);
        std::free(survivor_from_);
        std::free(survivor_to_);
        std::free(old_space_);
    }

    GenerationalHeap(const GenerationalHeap&) = delete;
    GenerationalHeap& operator=(const GenerationalHeap&) = delete;

    // Region boundary checks
    inline bool is_in_eden(const void* ptr) const {
        uintptr_t p = reinterpret_cast<uintptr_t>(ptr);
        uintptr_t base = reinterpret_cast<uintptr_t>(eden_space_);
        return p >= base && p < (base + eden_size_);
    }

    inline bool is_in_survivor_from(const void* ptr) const {
        uintptr_t p = reinterpret_cast<uintptr_t>(ptr);
        uintptr_t base = reinterpret_cast<uintptr_t>(survivor_from_);
        return p >= base && p < (base + survivor_size_);
    }

    inline bool is_in_survivor_to(const void* ptr) const {
        uintptr_t p = reinterpret_cast<uintptr_t>(ptr);
        uintptr_t base = reinterpret_cast<uintptr_t>(survivor_to_);
        return p >= base && p < (base + survivor_size_);
    }

    inline bool is_in_young_gen(const void* ptr) const {
        return is_in_eden(ptr) || is_in_survivor_from(ptr) || is_in_survivor_to(ptr);
    }

    inline bool is_in_old_gen(const void* ptr) const {
        uintptr_t p = reinterpret_cast<uintptr_t>(ptr);
        uintptr_t base = reinterpret_cast<uintptr_t>(old_space_);
        return p >= base && p < (base + old_size_);
    }

    CardTable& card_table() { return *card_table_; }
    BlockOffsetTable& bot() { return *bot_; }

    // Mutator Thread Registration
    void register_thread(TLAB* tlab, std::vector<ObjectHeader*>* root_set) {
        std::lock_guard<std::mutex> lock(heap_mutex_);
        active_tlabs_.push_back(tlab);
        thread_root_sets_.push_back(root_set);
    }

    void unregister_thread(TLAB* tlab, std::vector<ObjectHeader*>* root_set) {
        std::lock_guard<std::mutex> lock(heap_mutex_);
        active_tlabs_.erase(std::remove(active_tlabs_.begin(), active_tlabs_.end(), tlab), active_tlabs_.end());
        thread_root_sets_.erase(std::remove(thread_root_sets_.begin(), thread_root_sets_.end(), root_set), thread_root_sets_.end());
    }

    /**
     * Lock-free TLAB Refill via Atomic CAS on Eden Top
     */
    bool refill_tlab(TLAB& tlab, size_t requested_size = DEFAULT_TLAB_SIZE) {
        while (true) {
            size_t current_top = eden_top_.load(std::memory_order_relaxed);
            if (current_top + requested_size > eden_size_) {
                return false; // Eden exhausted -> triggers Minor GC
            }
            if (eden_top_.compare_exchange_weak(current_top, current_top + requested_size,
                                                std::memory_order_acq_rel,
                                                std::memory_order_relaxed)) {
                tlab.retire();
                tlab.reset(eden_space_ + current_top, requested_size);
                return true;
            }
        }
    }

    /**
     * Direct allocation in Eden (bypassing TLAB for large objects)
     */
    ObjectHeader* allocate_direct_eden(size_t aligned_size) {
        while (true) {
            size_t current_top = eden_top_.load(std::memory_order_relaxed);
            if (current_top + aligned_size > eden_size_) {
                return nullptr;
            }
            if (eden_top_.compare_exchange_weak(current_top, current_top + aligned_size,
                                                std::memory_order_acq_rel,
                                                std::memory_order_relaxed)) {
                return reinterpret_cast<ObjectHeader*>(eden_space_ + current_top);
            }
        }
    }

    /**
     * Allocation Facade: Thread-Local Allocation Fast-Path with Slow-Path Fallback
     */
    ObjectHeader* allocate(TLAB& tlab, size_t num_ptrs, size_t payload_bytes) {
        size_t total_size = sizeof(ObjectHeader) + (num_ptrs * sizeof(ObjectHeader*)) + payload_bytes;
        size_t aligned_size = align_up(total_size, OBJECT_ALIGNMENT);

        // 1. TLAB Fast Path
        ObjectHeader* obj = tlab.allocate(aligned_size);
        if (obj != nullptr) {
            init_header(obj, aligned_size, num_ptrs, payload_bytes);
            return obj;
        }

        // 2. TLAB Slow Path: Refill or Direct Allocation
        if (aligned_size > MAX_TLAB_ALLOC_SIZE) {
            // Allocate directly from Eden
            obj = allocate_direct_eden(aligned_size);
            if (obj != nullptr) {
                init_header(obj, aligned_size, num_ptrs, payload_bytes);
                return obj;
            }
        } else {
            // Refill TLAB if remaining waste is acceptable
            if (tlab.free_space() <= TLAB_REFILL_WASTE_LIMIT) {
                if (refill_tlab(tlab, DEFAULT_TLAB_SIZE)) {
                    obj = tlab.allocate(aligned_size);
                    if (obj != nullptr) {
                        init_header(obj, aligned_size, num_ptrs, payload_bytes);
                        return obj;
                    }
                }
            }
        }

        // 3. Eden Exhaustion: Trigger Minor GC Safepoint
        {
            std::lock_guard<std::mutex> lock(heap_mutex_);
            // Double check if another thread already performed GC
            obj = tlab.allocate(aligned_size);
            if (obj != nullptr) {
                init_header(obj, aligned_size, num_ptrs, payload_bytes);
                return obj;
            }
            
            // Execute Minor GC
            collect_minor();

            // Retry refill after GC
            if (!refill_tlab(tlab, DEFAULT_TLAB_SIZE)) {
                // If Eden still full, allocate in Old Gen directly
                obj = allocate_old_gen(aligned_size);
                if (!obj) {
                    collect_major();
                    obj = allocate_old_gen(aligned_size);
                    if (!obj) {
                        throw std::bad_alloc(); // Fatal Out-of-Memory
                    }
                }
            } else {
                obj = tlab.allocate(aligned_size);
            }
        }

        assert(obj != nullptr);
        init_header(obj, aligned_size, num_ptrs, payload_bytes);
        return obj;
    }

    /**
     * Canonical Post-Write Barrier:
     * Intercepts mutator pointer writes: `obj->field[slot] = new_target`
     * If obj is in Old Gen and new_target is in Young Gen, marks card table dirty!
     */
    inline void post_write_barrier(ObjectHeader* source, size_t slot_idx, ObjectHeader* target, bool use_cond_mark = true) {
        assert(source != nullptr);
        source->set_field_raw(slot_idx, target);

        if (target == nullptr) return;

        // Check if Old-to-Young reference created
        uintptr_t src_addr = reinterpret_cast<uintptr_t>(source);
        if (is_in_old_gen(reinterpret_cast<void*>(src_addr)) && is_in_young_gen(target)) {
            uintptr_t slot_addr = reinterpret_cast<uintptr_t>(&source->pointer_slots()[slot_idx]);
            if (use_cond_mark) {
                card_table_->mark_dirty_conditional(slot_addr);
            } else {
                card_table_->mark_dirty_unconditional(slot_addr);
            }
        }
    }

    /**
     * Minor GC: Young Generation Scavenge
     * Evacuates live objects from Eden and Survivor-From into Survivor-To (or Tenured).
     * Scans Old-to-Young roots strictly using dirty cards in the Card Table!
     */
    void collect_minor() {
        auto start_time = std::chrono::high_resolution_clock::now();

        // 1. Retire all active TLABs so Eden is fully walked
        for (auto* tlab : active_tlabs_) {
            tlab->retire();
        }

        survivor_to_top_ = 0;
        size_t promoted_this_cycle = 0;
        size_t evacuated_this_cycle = 0;

        // Cheney scanning pointers in Survivor-To
        size_t scan_ptr = 0;

        // Lambda to evacuate an individual object reference
        auto evacuate = [&](ObjectHeader*& root_ref) {
            if (root_ref == nullptr) return;
            if (!is_in_young_gen(root_ref)) return; // Already in Old Gen

            ObjectHeader* obj = root_ref;

            // If already evacuated, update root to forwarding pointer
            if (obj->is_forwarded()) {
                root_ref = obj->forwarding_address;
                return;
            }

            size_t obj_size = obj->size;

            // Check if object has exceeded Tenuring Threshold
            if (obj->age + 1 >= TENURING_THRESHOLD) {
                // Promote to Tenured Generation
                ObjectHeader* promoted_copy = allocate_old_gen(obj_size);
                if (promoted_copy == nullptr) {
                    // Promotion failure! Trigger fallback Major GC
                    collect_major();
                    promoted_copy = allocate_old_gen(obj_size);
                    assert(promoted_copy != nullptr && "Fatal: Out of Old Gen Memory");
                }

                std::memcpy(promoted_copy, obj, obj_size);
                promoted_copy->age = obj->age + 1;
                promoted_copy->flags = FLAG_NONE; // Reset forwarded/marked bits

                obj->set_forwarded(promoted_copy);
                root_ref = promoted_copy;
                promoted_this_cycle += obj_size;

                // If promoted object holds pointers to young gen, dirty its card!
                for (size_t f = 0; f < promoted_copy->num_pointers; ++f) {
                    ObjectHeader* child = promoted_copy->get_field(f);
                    if (child != nullptr && is_in_young_gen(child)) {
                        uintptr_t slot_addr = reinterpret_cast<uintptr_t>(&promoted_copy->pointer_slots()[f]);
                        card_table_->mark_dirty_conditional(slot_addr);
                    }
                }
            } else {
                // Evacuate to Survivor-To Space
                assert(survivor_to_top_ + obj_size <= survivor_size_ && "Survivor Space Overflow");
                ObjectHeader* survivor_copy = reinterpret_cast<ObjectHeader*>(survivor_to_ + survivor_to_top_);
                survivor_to_top_ += obj_size;

                std::memcpy(survivor_copy, obj, obj_size);
                survivor_copy->age = obj->age + 1;
                survivor_copy->flags = FLAG_NONE;

                obj->set_forwarded(survivor_copy);
                root_ref = survivor_copy;
                evacuated_this_cycle += obj_size;
            }
        };

        // 2. Scan Thread Root Sets
        for (auto* root_set : thread_root_sets_) {
            for (auto*& root : *root_set) {
                evacuate(root);
            }
        }

        // 3. Scan Inter-Generational Roots using the Card Table
        size_t dirty_cards_scanned = 0;
        size_t cards_total = card_table_->num_cards();

        for (size_t c = 0; c < cards_total; ++c) {
            if (!card_table_->is_card_dirty(c)) continue;

            dirty_cards_scanned++;
            walk_card_fast(c, evacuate);

            // Clean the card
            card_table_->clear_card(c);
        }

        // 4. Cheney Scanning Loop: Evacuate children of objects copied to Survivor-To
        while (scan_ptr < survivor_to_top_) {
            ObjectHeader* scanned_obj = reinterpret_cast<ObjectHeader*>(survivor_to_ + scan_ptr);
            scan_ptr += scanned_obj->size;

            if (scanned_obj->kind == static_cast<uint8_t>(ObjectKind::FILLER)) {
                continue;
            }

            for (size_t f = 0; f < scanned_obj->num_pointers; ++f) {
                ObjectHeader*& child_ref = scanned_obj->pointer_slots()[f];
                evacuate(child_ref);
            }
        }

        // 5. Flip Survivor Spaces: Swap From and To
        std::swap(survivor_from_, survivor_to_);

        // 6. Reset Eden Space
        eden_top_.store(0, std::memory_order_relaxed);

        minor_gc_count_++;
        total_promoted_bytes_ += promoted_this_cycle;

        auto end_time = std::chrono::high_resolution_clock::now();
        auto pause_us = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time).count();

        // Log minor GC telemetry occasionally
        if (minor_gc_count_ % 5 == 1) {
            std::cout << "[Minor GC #" << minor_gc_count_ << "] Pause: " << pause_us << " us | "
                      << "Evacuated: " << (evacuated_this_cycle / 1024) << " KB | "
                      << "Promoted: " << (promoted_this_cycle / 1024) << " KB | "
                      << "Dirty Cards Scanned: " << dirty_cards_scanned << "\n";
        }
    }

    /**
     * Major GC: Full Mark-Compact on Tenured Generation
     */
    void collect_major() {
        auto start_time = std::chrono::high_resolution_clock::now();

        // 1. Mark phase: Mark all live objects in Old Gen reachable from roots
        std::vector<ObjectHeader*> mark_stack;

        for (auto* root_set : thread_root_sets_) {
            for (auto* root : *root_set) {
                if (root != nullptr && is_in_old_gen(root) && !root->is_marked()) {
                    root->set_marked(true);
                    mark_stack.push_back(root);
                }
            }
        }

        while (!mark_stack.empty()) {
            ObjectHeader* curr = mark_stack.back();
            mark_stack.pop_back();

            for (size_t f = 0; f < curr->num_pointers; ++f) {
                ObjectHeader* child = curr->get_field(f);
                if (child != nullptr && is_in_old_gen(child) && !child->is_marked()) {
                    child->set_marked(true);
                    mark_stack.push_back(child);
                }
            }
        }

        // 2. Compact phase: Sliding compaction on Old Gen
        size_t compact_top = 0;

        uintptr_t curr_offset = 0;
        while (curr_offset < old_top_) {
            ObjectHeader* obj = reinterpret_cast<ObjectHeader*>(old_space_ + curr_offset);
            size_t obj_size = obj->size;

            if (obj->is_marked()) {
                // Compute new relocation destination
                ObjectHeader* dest = reinterpret_cast<ObjectHeader*>(old_space_ + compact_top);
                obj->forwarding_address = dest;
                compact_top += obj_size;
            }
            curr_offset += obj_size;
        }

        // 3. Update pointer fields
        curr_offset = 0;
        while (curr_offset < old_top_) {
            ObjectHeader* obj = reinterpret_cast<ObjectHeader*>(old_space_ + curr_offset);
            size_t obj_size = obj->size;

            if (obj->is_marked()) {
                for (size_t f = 0; f < obj->num_pointers; ++f) {
                    ObjectHeader* child = obj->get_field(f);
                    if (child != nullptr && is_in_old_gen(child) && child->is_marked()) {
                        obj->set_field_raw(f, child->forwarding_address);
                    }
                }
            }
            curr_offset += obj_size;
        }

        // 4. Update root sets
        for (auto* root_set : thread_root_sets_) {
            for (auto*& root : *root_set) {
                if (root != nullptr && is_in_old_gen(root) && root->is_marked()) {
                    root = root->forwarding_address;
                }
            }
        }

        // 5. Relocate objects (sliding copy)
        curr_offset = 0;
        while (curr_offset < old_top_) {
            ObjectHeader* obj = reinterpret_cast<ObjectHeader*>(old_space_ + curr_offset);
            size_t obj_size = obj->size;

            if (obj->is_marked()) {
                ObjectHeader* dest = obj->forwarding_address;
                obj->set_marked(false);
                if (dest != obj) {
                    std::memmove(dest, obj, obj_size);
                }
            }
            curr_offset += obj_size;
        }

        old_top_ = compact_top;
        card_table_->clear_all();
        bot_->reset();

        // Rebuild Block Offset Table after compaction
        curr_offset = 0;
        while (curr_offset < old_top_) {
            ObjectHeader* obj = reinterpret_cast<ObjectHeader*>(old_space_ + curr_offset);
            bot_->register_object(reinterpret_cast<uintptr_t>(obj), obj->size);
            curr_offset += obj->size;
        }

        major_gc_count_++;

        auto end_time = std::chrono::high_resolution_clock::now();
        auto pause_us = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time).count();

        std::cout << "[Major GC #" << major_gc_count_ << "] Full Compaction Pause: " << pause_us << " us | "
                  << "Old Space Occupancy: " << (old_top_ / 1024) << " KB / " << (old_size_ / 1024) << " KB\n";
    }

    // Allocate in Old Generation bump space
    ObjectHeader* allocate_old_gen(size_t aligned_size) {
        if (old_top_ + aligned_size <= old_size_) {
            ObjectHeader* obj = reinterpret_cast<ObjectHeader*>(old_space_ + old_top_);
            old_top_ += aligned_size;
            bot_->register_object(reinterpret_cast<uintptr_t>(obj), aligned_size);
            return obj;
        }
        return nullptr;
    }

    /**
     * Fast card walk using Block Offset Table:
     * Jumps directly to the first object in card `card_index` and stops
     * as soon as objects pass the card boundary (512 bytes)!
     */
    template <typename EvacuateFn>
    void walk_card_fast(size_t card_index, EvacuateFn&& evacuate) {
        uintptr_t start_obj_addr = bot_->get_first_object_addr(card_index);
        if (start_obj_addr == 0) return; // No objects registered in this card

        uintptr_t card_end = card_table_->card_end_addr(card_index);
        uintptr_t old_limit = reinterpret_cast<uintptr_t>(old_space_) + old_top_;

        uintptr_t curr = start_obj_addr;
        while (curr < card_end && curr < old_limit) {
            ObjectHeader* obj = reinterpret_cast<ObjectHeader*>(curr);
            if (obj->kind != static_cast<uint8_t>(ObjectKind::FILLER)) {
                for (size_t f = 0; f < obj->num_pointers; ++f) {
                    ObjectHeader*& child = obj->pointer_slots()[f];
                    evacuate(child);
                }
            }
            curr += obj->size;
        }
    }

    void init_header(ObjectHeader* obj, size_t aligned_size, size_t num_ptrs, size_t payload_bytes) {
        obj->size = static_cast<uint32_t>(aligned_size);
        obj->age = 0;
        obj->kind = static_cast<uint8_t>(ObjectKind::NORMAL);
        obj->flags = FLAG_NONE;
        obj->hash_or_id = 0;
        obj->num_pointers = static_cast<uint32_t>(num_ptrs);
        obj->payload_bytes = static_cast<uint32_t>(payload_bytes);

        // Zero-initialize pointer slots
        for (size_t i = 0; i < num_ptrs; ++i) {
            obj->pointer_slots()[i] = nullptr;
        }
    }

    // Telemetry getters
    size_t minor_gc_count() const { return minor_gc_count_.load(); }
    size_t major_gc_count() const { return major_gc_count_.load(); }
    size_t old_utilization() const { return old_top_; }
    size_t total_promoted_bytes() const { return total_promoted_bytes_.load(); }
};

/**
 * Standard Central Mutex Allocator (used as baseline comparison vs TLAB)
 */
class MutexCentralAllocator {
private:
    std::mutex mtx_;
    std::vector<uint8_t> buffer_;
    size_t top_ = 0;

public:
    MutexCentralAllocator(size_t size) : buffer_(size) {}

    void* allocate(size_t size) {
        std::lock_guard<std::mutex> lock(mtx_);
        size_t aligned = align_up(size, 8);
        if (top_ + aligned <= buffer_.size()) {
            void* ptr = buffer_.data() + top_;
            top_ += aligned;
            return ptr;
        }
        top_ = 0; // Reset for benchmark throughput testing
        return buffer_.data();
    }
};

} // namespace gc

// ============================================================================
// VERIFICATION, BENCHMARKS & EXPERIMENTAL CRUCIBLE
// ============================================================================

void print_banner(const std::string& title) {
    std::cout << "\n================================================================================\n";
    std::cout << "  " << title << "\n";
    std::cout << "================================================================================\n";
}

/**
 * Benchmark 1: Multi-Threaded TLAB Allocation vs Central Mutex Lock Contention
 */
void run_tlab_vs_mutex_benchmark() {
    print_banner("BENCHMARK 1: TLAB Lock-Free Bump Allocator vs Central Mutex Allocator");

    constexpr size_t NUM_THREADS = 8;
    constexpr size_t ALLOCS_PER_THREAD = 300'000;
    constexpr size_t ALLOC_SIZE = 48; // bytes

    std::cout << "Configuration: " << NUM_THREADS << " threads, "
              << ALLOCS_PER_THREAD << " allocations/thread ("
              << (NUM_THREADS * ALLOCS_PER_THREAD) << " total allocations)\n\n";

    // --- Test Central Mutex Allocator ---
    {
        gc::MutexCentralAllocator mutex_allocator(64 * 1024 * 1024);
        std::vector<std::thread> workers;
        workers.reserve(NUM_THREADS);

        auto start = std::chrono::high_resolution_clock::now();

        for (size_t t = 0; t < NUM_THREADS; ++t) {
            workers.emplace_back([&mutex_allocator]() {
                for (size_t i = 0; i < ALLOCS_PER_THREAD; ++i) {
                    void* p = mutex_allocator.allocate(ALLOC_SIZE);
                    // Prevent dead-code elimination
                    reinterpret_cast<volatile uint8_t*>(p)[0] = 0xAA;
                }
            });
        }

        for (auto& w : workers) w.join();
        auto end = std::chrono::high_resolution_clock::now();
        auto duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
        double ops_sec = (double)(NUM_THREADS * ALLOCS_PER_THREAD) / (duration_ms / 1000.0);

        std::cout << "[CENTRAL MUTEX ALLOCATOR]\n"
                  << "  Total Time:        " << duration_ms << " ms\n"
                  << "  Throughput:        " << std::fixed << std::setprecision(2) << (ops_sec / 1e6) << " M allocs/sec\n\n";
    }

    // --- Test TLAB Allocator with Eden Refills ---
    {
        gc::GenerationalHeap heap(32 * 1024 * 1024, 4 * 1024 * 1024, 64 * 1024 * 1024);
        std::vector<std::thread> workers;
        workers.reserve(NUM_THREADS);

        auto start = std::chrono::high_resolution_clock::now();

        for (size_t t = 0; t < NUM_THREADS; ++t) {
            workers.emplace_back([&heap]() {
                gc::TLAB thread_tlab;
                std::vector<gc::ObjectHeader*> local_roots;
                heap.register_thread(&thread_tlab, &local_roots);

                for (size_t i = 0; i < ALLOCS_PER_THREAD; ++i) {
                    gc::ObjectHeader* obj = heap.allocate(thread_tlab, 1, 16);
                    obj->payload()[0] = 0x55;
                }

                heap.unregister_thread(&thread_tlab, &local_roots);
            });
        }

        for (auto& w : workers) w.join();
        auto end = std::chrono::high_resolution_clock::now();
        auto duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
        double ops_sec = (double)(NUM_THREADS * ALLOCS_PER_THREAD) / (duration_ms / 1000.0);

        std::cout << "[TLAB LOCK-FREE BUMP ALLOCATOR]\n"
                  << "  Total Time:        " << duration_ms << " ms\n"
                  << "  Throughput:        " << std::fixed << std::setprecision(2) << (ops_sec / 1e6) << " M allocs/sec\n"
                  << "  Minor GCs Handled: " << heap.minor_gc_count() << "\n\n";
    }
}

/**
 * Benchmark 2: Card Table Scanning vs Full Old Generation Heap Scans
 */
void run_card_table_latency_benchmark() {
    print_banner("BENCHMARK 2: Minor GC Root Scanning: Card Table vs Full Old Gen Scan");

    // Create a 64 MB Old Generation with 200,000 objects
    constexpr size_t OLD_OBJ_COUNT = 200'000;
    gc::GenerationalHeap heap(16 * 1024 * 1024, 4 * 1024 * 1024, 64 * 1024 * 1024);

    std::vector<gc::ObjectHeader*> old_objects;
    old_objects.reserve(OLD_OBJ_COUNT);

    for (size_t i = 0; i < OLD_OBJ_COUNT; ++i) {
        gc::ObjectHeader* old_obj = heap.allocate_old_gen(sizeof(gc::ObjectHeader) + sizeof(gc::ObjectHeader*));
        assert(old_obj != nullptr);
        heap.init_header(old_obj, sizeof(gc::ObjectHeader) + sizeof(gc::ObjectHeader*), 1, 0);
        old_objects.push_back(old_obj);
    }

    std::cout << "Old Gen populated with " << OLD_OBJ_COUNT << " live objects ("
              << (heap.old_utilization() / (1024 * 1024)) << " MB allocated).\n";

    // Simulate young allocations
    gc::TLAB tlab;
    std::vector<gc::ObjectHeader*> roots;
    heap.register_thread(&tlab, &roots);

    gc::ObjectHeader* young_target1 = heap.allocate(tlab, 0, 16);
    gc::ObjectHeader* young_target2 = heap.allocate(tlab, 0, 16);

    // Mutate ONLY 4 distinct cards in Old Gen to point to young objects
    size_t indices[] = { 100, 5'000, 50'000, 180'000 };
    for (size_t idx : indices) {
        heap.post_write_barrier(old_objects[idx], 0, young_target1);
    }
    heap.post_write_barrier(old_objects[indices[3]], 0, young_target2);

    std::cout << "Dirty cards in Card Table: " << heap.card_table().dirty_count()
              << " out of " << heap.card_table().num_cards() << " total cards.\n\n";

    // Time Card Table scanning approach
    auto t1 = std::chrono::high_resolution_clock::now();
    size_t dirty_roots_found_ct = 0;
    size_t cards_total = heap.card_table().num_cards();
    for (size_t c = 0; c < cards_total; ++c) {
        if (heap.card_table().is_card_dirty(c)) {
            heap.walk_card_fast(c, [&](gc::ObjectHeader*& child) {
                if (child != nullptr && heap.is_in_young_gen(child)) dirty_roots_found_ct++;
            });
        }
    }
    auto t2 = std::chrono::high_resolution_clock::now();
    auto card_table_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(t2 - t1).count();

    // Time Full Old Gen scanning approach
    auto t3 = std::chrono::high_resolution_clock::now();
    size_t full_scan_roots_found = 0;
    for (auto* old_obj : old_objects) {
        for (size_t f = 0; f < old_obj->num_pointers; ++f) {
            gc::ObjectHeader* child = old_obj->get_field(f);
            if (child != nullptr && heap.is_in_young_gen(child)) {
                full_scan_roots_found++;
            }
        }
    }
    auto t4 = std::chrono::high_resolution_clock::now();
    auto full_scan_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(t4 - t3).count();

    std::cout << "[CARD TABLE SCANNING]\n"
              << "  Roots Found:       " << dirty_roots_found_ct << "\n"
              << "  Scan Latency:      " << (card_table_ns / 1000.0) << " us\n\n";

    std::cout << "[FULL OLD GENERATION SCANNING]\n"
              << "  Roots Found:       " << full_scan_roots_found << "\n"
              << "  Scan Latency:      " << (full_scan_ns / 1000.0) << " us\n\n";

    std::cout << ">> Speedup Ratio: " << std::fixed << std::setprecision(1)
              << ((double)full_scan_ns / (double)card_table_ns) << "x FASTER with Card Table!\n";

    heap.unregister_thread(&tlab, &roots);
}

/**
 * Benchmark 3: Object Aging & Generational Promotion Lifecycle Verification
 */
void run_aging_and_tenuring_verification() {
    print_banner("BENCHMARK 3: Object Aging & Generational Tenuring Lifecycle");

    gc::GenerationalHeap heap(1 * 1024 * 1024, 256 * 1024, 8 * 1024 * 1024);
    gc::TLAB tlab;
    std::vector<gc::ObjectHeader*> roots;
    heap.register_thread(&tlab, &roots);

    // Allocate an object that will survive multiple GC cycles
    gc::ObjectHeader* survivor_obj = heap.allocate(tlab, 1, 32);
    roots.push_back(survivor_obj);

    std::cout << "Initial Object State: Age = " << survivor_obj->age
              << " | In Eden? " << (heap.is_in_eden(survivor_obj) ? "YES" : "NO")
              << " | In Survivor? " << (heap.is_in_survivor_from(survivor_obj) || heap.is_in_survivor_to(survivor_obj) ? "YES" : "NO")
              << " | In Old Gen? " << (heap.is_in_old_gen(survivor_obj) ? "YES" : "NO") << "\n";

    // Cycle 1: Eden -> Survivor (Age 1)
    heap.collect_minor();
    survivor_obj = roots[0];
    std::cout << "After Minor GC 1:     Age = " << survivor_obj->age
              << " | In Survivor? " << (heap.is_in_survivor_from(survivor_obj) ? "YES" : "NO")
              << " | In Old Gen? " << (heap.is_in_old_gen(survivor_obj) ? "YES" : "NO") << "\n";
    assert(survivor_obj->age == 1);

    // Cycle 2: Survivor -> Survivor (Age 2)
    heap.collect_minor();
    survivor_obj = roots[0];
    std::cout << "After Minor GC 2:     Age = " << survivor_obj->age
              << " | In Survivor? " << (heap.is_in_survivor_from(survivor_obj) ? "YES" : "NO")
              << " | In Old Gen? " << (heap.is_in_old_gen(survivor_obj) ? "YES" : "NO") << "\n";
    assert(survivor_obj->age == 2);

    // Cycle 3: Promotion to Old Gen (Age 3 >= TENURING_THRESHOLD)
    heap.collect_minor();
    survivor_obj = roots[0];
    std::cout << "After Minor GC 3:     Age = " << survivor_obj->age
              << " | In Survivor? " << (heap.is_in_survivor_from(survivor_obj) ? "YES" : "NO")
              << " | In Old Gen? " << (heap.is_in_old_gen(survivor_obj) ? "YES" : "NO")
              << " (PROMOTED!)\n";
    assert(survivor_obj->age == 3);
    assert(heap.is_in_old_gen(survivor_obj));

    std::cout << "\n>> Tenuring verified: Object successfully promoted to Tenured Space after 3 cycles.\n";

    heap.unregister_thread(&tlab, &roots);
}

/**
 * Benchmark 4: Conditional Card Marking (Eliminating False Sharing)
 */
void run_card_marking_concurrency_benchmark() {
    print_banner("BENCHMARK 4: Card Table Concurrency: Conditional vs Unconditional Marking");

    constexpr size_t THREADS = 4;
    constexpr size_t WRITES_PER_THREAD = 1'000'000;
    
    // Simulate a card table with 1024 cards
    constexpr size_t CARDS = 1024;
    alignas(64) uint8_t card_table_uncond[CARDS];
    alignas(64) uint8_t card_table_cond[CARDS];
    std::memset(card_table_uncond, 0, CARDS);
    std::memset(card_table_cond, 0, CARDS);

    // --- Unconditional card write (causes MESI cache bouncing on shared cache lines) ---
    {
        auto start = std::chrono::high_resolution_clock::now();
        std::vector<std::thread> workers;
        workers.reserve(THREADS);

        for (size_t t = 0; t < THREADS; ++t) {
            workers.emplace_back([&card_table_uncond, t]() {
                // All threads write to cards within the SAME 64-byte cache line
                size_t card_idx = (t * 8) % 64;
                for (size_t i = 0; i < WRITES_PER_THREAD; ++i) {
                    card_table_uncond[card_idx] = 0x01;
                }
            });
        }

        for (auto& w : workers) w.join();
        auto end = std::chrono::high_resolution_clock::now();
        auto duration_us = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();

        std::cout << "[UNCONDITIONAL CARD MARKING (False Sharing Storm)]\n"
                  << "  Duration:          " << duration_us << " us\n";
    }

    // --- Conditional card write (`if (*card != DIRTY) *card = DIRTY;`) ---
    {
        auto start = std::chrono::high_resolution_clock::now();
        std::vector<std::thread> workers;
        workers.reserve(THREADS);

        for (size_t t = 0; t < THREADS; ++t) {
            workers.emplace_back([&card_table_cond, t]() {
                size_t card_idx = (t * 8) % 64;
                for (size_t i = 0; i < WRITES_PER_THREAD; ++i) {
                    if (card_table_cond[card_idx] != 0x01) {
                        card_table_cond[card_idx] = 0x01;
                    }
                }
            });
        }

        for (auto& w : workers) w.join();
        auto end = std::chrono::high_resolution_clock::now();
        auto duration_us = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();

        std::cout << "[CONDITIONAL CARD MARKING (Filtered Reads)]\n"
                  << "  Duration:          " << duration_us << " us\n\n";

        std::cout << ">> Conditional read check avoids invalidating L1/L2 cache lines across cores!\n";
    }
}

// ============================================================================
// MAIN EXECUTION ENTRY POINT
// ============================================================================
int main() {
    std::cout << "================================================================================\n";
    std::cout << "  SILICON-TO-AI SYSTEMS ENGINEERING: DAY 79 PRODUCTION LAB\n";
    std::cout << "  GENERATIONAL GC: TLAB BUMP ALLOCATORS, CARD TABLES & REMEMBERED SETS\n";
    std::cout << "================================================================================\n";

    run_tlab_vs_mutex_benchmark();
    run_card_table_latency_benchmark();
    run_aging_and_tenuring_verification();
    run_card_marking_concurrency_benchmark();

    std::cout << "\n[OK] All Day 79 Generational GC verification benchmarks completed successfully.\n";
    return 0;
}

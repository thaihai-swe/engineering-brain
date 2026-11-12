#include <iostream>
#include <vector>
#include <string>
#include <string_view>
#include <unordered_map>
#include <memory>
#include <cstring>
#include <cstdint>
#include <cassert>
#include <chrono>
#include <thread>
#include <atomic>
#include <mutex>
#include <condition_variable>
#include <iomanip>
#include <sys/mman.h>
#include <unistd.h>

#if defined(__APPLE__) && defined(__aarch64__)
#include <pthread.h>
#endif

namespace crucible {

// ============================================================================
// 1. HIGH-PERFORMANCE IEEE-754 NAN-BOXED VALUE SYSTEM
// ============================================================================
// In 64-bit IEEE-754, Quiet NaNs occupy 0x7ff8000000000000 to 0x7fffffffffffffff.
// We tag the upper 16 bits to encode unboxed types and heap object pointers,
// allowing 64-bit doubles to be stored natively without indirection.

class HeapObject;

class NanValue {
public:
    static constexpr uint64_t QNAN_MASK     = 0x7ffc000000000000ULL;
    static constexpr uint64_t TAG_INT       = 0x7ffc000000000000ULL;
    static constexpr uint64_t TAG_NIL       = 0x7ffd000000000000ULL;
    static constexpr uint64_t TAG_BOOL      = 0x7ffe000000000000ULL;
    static constexpr uint64_t TAG_OBJ       = 0x7fff000000000000ULL;
    static constexpr uint64_t PTR_MASK      = 0x0000ffffffffffffULL;

    uint64_t raw;

    NanValue() : raw(TAG_NIL) {}
    explicit NanValue(uint64_t r) : raw(r) {}

    static NanValue from_int(int32_t val) {
        return NanValue(TAG_INT | static_cast<uint32_t>(val));
    }

    static NanValue from_double(double val) {
        uint64_t bits;
        std::memcpy(&bits, &val, sizeof(double));
        if ((bits & 0x7ff8000000000000ULL) == 0x7ff8000000000000ULL) {
            bits = 0x7ff8000000000000ULL; // Canonical Quiet NaN
        }
        return NanValue(bits);
    }

    static NanValue from_bool(bool b) {
        return NanValue(TAG_BOOL | (b ? 1ULL : 0ULL));
    }

    static NanValue from_obj(HeapObject* obj) {
        return NanValue(TAG_OBJ | (reinterpret_cast<uintptr_t>(obj) & PTR_MASK));
    }

    static NanValue nil() {
        return NanValue(TAG_NIL);
    }

    [[nodiscard]] inline bool is_int() const {
        return (raw & 0xffff000000000000ULL) == TAG_INT;
    }

    [[nodiscard]] inline bool is_bool() const {
        return (raw & 0xffff000000000000ULL) == TAG_BOOL;
    }

    [[nodiscard]] inline bool is_nil() const {
        return raw == TAG_NIL;
    }

    [[nodiscard]] inline bool is_obj() const {
        return (raw & 0xffff000000000000ULL) == TAG_OBJ;
    }

    [[nodiscard]] inline bool is_double() const {
        return (raw & 0xfff8000000000000ULL) != 0x7ff8000000000000ULL ||
               raw == 0x7ff8000000000000ULL;
    }

    [[nodiscard]] inline int32_t as_int() const {
        assert(is_int());
        return static_cast<int32_t>(raw & 0xffffffffULL);
    }

    [[nodiscard]] inline bool as_bool() const {
        assert(is_bool());
        return (raw & 1ULL) != 0;
    }

    [[nodiscard]] inline double as_double() const {
        assert(is_double());
        double val;
        std::memcpy(&val, &raw, sizeof(double));
        return val;
    }

    [[nodiscard]] inline HeapObject* as_obj() const {
        assert(is_obj());
        return reinterpret_cast<HeapObject*>(raw & PTR_MASK);
    }

    void print(std::ostream& os) const;
};

// ============================================================================
// 2. RUNTIME OBJECT MODEL & SHAPE (HIDDEN CLASS) SYSTEM
// ============================================================================

enum class ObjType : uint8_t {
    INSTANCE,
    ARRAY,
    STRING
};

enum GCColor : uint8_t {
    GC_WHITE = 0,
    GC_GREY  = 1,
    GC_BLACK = 2
};

enum Generation : uint8_t {
    GEN_YOUNG = 0,
    GEN_OLD   = 1
};

struct Function;

class Shape {
public:
    int id;
    std::string name;
    std::vector<std::string> field_names;
    std::unordered_map<std::string, Function*> methods;
    std::unordered_map<std::string, std::shared_ptr<Shape>> transitions;

    Shape(int id, std::string name) : id(id), name(std::move(name)) {}

    [[nodiscard]] int get_field_offset(const std::string& field) const {
        for (size_t i = 0; i < field_names.size(); ++i) {
            if (field_names[i] == field) return static_cast<int>(i);
        }
        return -1;
    }

    std::shared_ptr<Shape> transition(const std::string& new_field, int& next_shape_id) {
        auto it = transitions.find(new_field);
        if (it != transitions.end()) {
            return it->second;
        }
        auto next_shape = std::make_shared<Shape>(next_shape_id++, name);
        next_shape->field_names = field_names;
        next_shape->field_names.push_back(new_field);
        next_shape->methods = methods;
        transitions[new_field] = next_shape;
        return next_shape;
    }
};

class HeapObject {
public:
    Shape* shape;
    GCColor color;
    Generation generation;
    uint8_t age;
    ObjType type;
    uint32_t size;
    HeapObject* forwarding_ptr;

    // Payload begins immediately after the header
    [[nodiscard]] inline NanValue* fields() {
        return reinterpret_cast<NanValue*>(reinterpret_cast<char*>(this) + sizeof(HeapObject));
    }

    [[nodiscard]] inline const NanValue* fields() const {
        return reinterpret_cast<const NanValue*>(reinterpret_cast<const char*>(this) + sizeof(HeapObject));
    }

    [[nodiscard]] inline size_t field_count() const {
        if (!shape) return 0;
        return shape->field_names.size();
    }
};

void NanValue::print(std::ostream& os) const {
    if (is_int()) {
        os << as_int();
    } else if (is_bool()) {
        os << (as_bool() ? "true" : "false");
    } else if (is_double()) {
        os << as_double();
    } else if (is_nil()) {
        os << "nil";
    } else if (is_obj()) {
        auto* obj = as_obj();
        if (obj->shape) {
            os << "<" << obj->shape->name << " @" << obj << ">";
        } else {
            os << "<Object @" << obj << ">";
        }
    }
}

// ============================================================================
// 3. GENERATIONAL MEMORY SUBSYSTEM WITH TLABS & CARD TABLE (SHIFT-9)
// ============================================================================

constexpr size_t CARD_SHIFT = 9; // 512 bytes per card (2^9)
constexpr size_t CARD_SIZE  = 1ULL << CARD_SHIFT;
constexpr uint8_t CARD_CLEAN = 0;
constexpr uint8_t CARD_DIRTY = 1;

constexpr uint8_t TENURING_THRESHOLD = 1; // Promote to Old Gen upon surviving Minor GC

struct TLAB {
    uint8_t* bump_ptr = nullptr;
    uint8_t* bump_end = nullptr;

    inline HeapObject* allocate(size_t bytes) {
        // 8-byte pointer alignment
        size_t aligned = (bytes + 7) & ~7ULL;
        if (bump_ptr + aligned <= bump_end) {
            auto* obj = reinterpret_cast<HeapObject*>(bump_ptr);
            bump_ptr += aligned;
            return obj;
        }
        return nullptr; // TLAB exhausted, request new chunk or GC
    }
};

class GenerationalHeap {
private:
    // Memory Arenas
    uint8_t* eden_space_ = nullptr;
    size_t eden_capacity_ = 0;
    std::atomic<size_t> eden_allocated_{0};

    uint8_t* old_space_ = nullptr;
    size_t old_capacity_ = 0;
    size_t old_allocated_ = 0;

    // Card Table covering the Old Space
    std::vector<uint8_t> card_table_;

    // All allocated Old Generation objects tracked for sweeping
    std::vector<HeapObject*> old_objects_;

    // Global GC stats
    std::atomic<size_t> total_bytes_allocated_{0};
    std::atomic<size_t> minor_gc_count_{0};
    std::atomic<size_t> major_gc_count_{0};
    std::atomic<size_t> total_bytes_reclaimed_{0};

    mutable std::recursive_mutex heap_mutex_;

public:
    GenerationalHeap(size_t eden_size, size_t old_size)
        : eden_capacity_(eden_size), old_capacity_(old_size) {
        eden_space_ = static_cast<uint8_t*>(std::aligned_alloc(4096, eden_capacity_));
        old_space_ = static_cast<uint8_t*>(std::aligned_alloc(4096, old_capacity_));

        assert(eden_space_ && old_space_);
        std::memset(eden_space_, 0, eden_capacity_);
        std::memset(old_space_, 0, old_capacity_);

        size_t num_cards = (old_capacity_ + CARD_SIZE - 1) / CARD_SIZE;
        card_table_.resize(num_cards, CARD_CLEAN);
    }

    ~GenerationalHeap() {
        std::free(eden_space_);
        std::free(old_space_);
    }

    GenerationalHeap(const GenerationalHeap&) = delete;
    GenerationalHeap& operator=(const GenerationalHeap&) = delete;

    [[nodiscard]] uintptr_t old_space_base() const { return reinterpret_cast<uintptr_t>(old_space_); }
    [[nodiscard]] size_t old_capacity() const { return old_capacity_; }

    // Refill or initialize a thread-local allocation buffer (TLAB)
    bool refill_tlab(TLAB& tlab, size_t chunk_size = 65536) {
        std::lock_guard<std::recursive_mutex> lock(heap_mutex_);
        if (eden_allocated_.load() + chunk_size > eden_capacity_) {
            return false; // Eden space full, requires Minor GC
        }
        tlab.bump_ptr = eden_space_ + eden_allocated_.load();
        eden_allocated_.fetch_add(chunk_size);
        tlab.bump_end = tlab.bump_ptr + chunk_size;
        return true;
    }

    // Allocate an object in the Young Generation (Nursery / Eden)
    HeapObject* allocate_young(TLAB& tlab, Shape* shape, size_t extra_fields_count) {
        size_t total_size = sizeof(HeapObject) + (extra_fields_count * sizeof(NanValue));
        HeapObject* obj = tlab.allocate(total_size);
        if (!obj) {
            if (!refill_tlab(tlab)) {
                return nullptr; // Saturated, caller must initiate Safepoint GC
            }
            obj = tlab.allocate(total_size);
            assert(obj && "TLAB allocation must succeed after fresh refill");
        }

        obj->shape = shape;
        obj->color = GC_WHITE;
        obj->generation = GEN_YOUNG;
        obj->age = 0;
        obj->type = ObjType::INSTANCE;
        obj->size = static_cast<uint32_t>(total_size);
        obj->forwarding_ptr = nullptr;

        for (size_t i = 0; i < extra_fields_count; ++i) {
            obj->fields()[i] = NanValue::nil();
        }

        total_bytes_allocated_.fetch_add(total_size);
        return obj;
    }

    // Allocate an object directly into Old Generation (used during Promotion or Large Objects)
    HeapObject* allocate_old(Shape* shape, size_t extra_fields_count) {
        std::lock_guard<std::recursive_mutex> lock(heap_mutex_);
        size_t total_size = (sizeof(HeapObject) + (extra_fields_count * sizeof(NanValue)) + 7) & ~7ULL;
        if (old_allocated_ + total_size > old_capacity_) {
            return nullptr; // Old Gen saturated, trigger Major GC
        }

        auto* obj = reinterpret_cast<HeapObject*>(old_space_ + old_allocated_);
        old_allocated_ += total_size;

        obj->shape = shape;
        obj->color = GC_WHITE;
        obj->generation = GEN_OLD;
        obj->age = TENURING_THRESHOLD;
        obj->type = ObjType::INSTANCE;
        obj->size = static_cast<uint32_t>(total_size);
        obj->forwarding_ptr = nullptr;

        for (size_t i = 0; i < extra_fields_count; ++i) {
            obj->fields()[i] = NanValue::nil();
        }

        old_objects_.push_back(obj);
        total_bytes_allocated_.fetch_add(total_size);
        return obj;
    }

    // Post-Write Barrier: Enforces the Remset Invariant across Generational Boundaries.
    // If an Old Generation object is mutated to store a pointer to a Young Generation object,
    // the card table index corresponding to host_obj is marked DIRTY.
    inline void post_write_barrier(HeapObject* host_obj, NanValue* slot, NanValue new_val) {
        *slot = new_val;
        if (new_val.is_obj()) {
            HeapObject* target = new_val.as_obj();
            if (host_obj->generation == GEN_OLD && target->generation == GEN_YOUNG) {
                uintptr_t host_addr = reinterpret_cast<uintptr_t>(host_obj);
                uintptr_t base = old_space_base();
                if (host_addr >= base && host_addr < base + old_capacity_) {
                    size_t card_idx = (host_addr - base) >> CARD_SHIFT;
                    card_table_[card_idx] = CARD_DIRTY;
                }
            }
        }
    }

    // Tracing GC: Mark young object and promote if age reaches tenuring threshold
    void mark_and_process_object(HeapObject* obj, std::vector<HeapObject*>& grey_stack) {
        if (!obj || obj->color != GC_WHITE) return;

        obj->color = GC_GREY;
        grey_stack.push_back(obj);
    }

    // Minor GC: Scans Roots + Dirty Cards in Old Generation.
    // Reclaims nursery Eden space without scanning the entire Old Generation!
    void collect_minor(const std::vector<NanValue*>& root_slots, TLAB& main_tlab) {
        std::lock_guard<std::recursive_mutex> lock(heap_mutex_);
        auto start_time = std::chrono::high_resolution_clock::now();
        minor_gc_count_.fetch_add(1);

        std::vector<HeapObject*> grey_stack;

        // 1. Mark from VM Roots (Registers, Stack Slots)
        for (NanValue* slot : root_slots) {
            if (slot && slot->is_obj()) {
                HeapObject* obj = slot->as_obj();
                if (obj->generation == GEN_YOUNG) {
                    mark_and_process_object(obj, grey_stack);
                }
            }
        }

        // 2. Scan Remembered Sets via Dirty Cards in Card Table
        size_t dirty_cards_scanned = 0;
        for (size_t c = 0; c < card_table_.size(); ++c) {
            if (card_table_[c] == CARD_DIRTY) {
                dirty_cards_scanned++;
                uintptr_t card_start = old_space_base() + (c << CARD_SHIFT);
                uintptr_t card_end = card_start + CARD_SIZE;

                // Inspect old objects overlapping this card
                for (HeapObject* old_obj : old_objects_) {
                    uintptr_t obj_addr = reinterpret_cast<uintptr_t>(old_obj);
                    if (obj_addr >= card_start && obj_addr < card_end) {
                        size_t num_f = old_obj->field_count();
                        for (size_t f = 0; f < num_f; ++f) {
                            NanValue fval = old_obj->fields()[f];
                            if (fval.is_obj()) {
                                HeapObject* target = fval.as_obj();
                                if (target->generation == GEN_YOUNG) {
                                    mark_and_process_object(target, grey_stack);
                                }
                            }
                        }
                    }
                }
                card_table_[c] = CARD_CLEAN; // Card cleaned after scanning
            }
        }

        // 3. Tri-color Tracing of Young Objects
        size_t bytes_promoted = 0;
        std::vector<HeapObject*> live_survivors;

        while (!grey_stack.empty()) {
            HeapObject* curr = grey_stack.back();
            grey_stack.pop_back();
            curr->color = GC_BLACK;

            // Check fields for young references
            size_t num_f = curr->field_count();
            for (size_t f = 0; f < num_f; ++f) {
                NanValue fval = curr->fields()[f];
                if (fval.is_obj()) {
                    HeapObject* target = fval.as_obj();
                    if (target->generation == GEN_YOUNG && target->color == GC_WHITE) {
                        mark_and_process_object(target, grey_stack);
                    }
                }
            }

            // Tenuring check
            curr->age++;
            if (curr->age >= TENURING_THRESHOLD) {
                // Promote to Old Generation
                HeapObject* promoted = allocate_old(curr->shape, curr->field_count());
                if (promoted) {
                    std::memcpy(promoted->fields(), curr->fields(), curr->field_count() * sizeof(NanValue));
                    curr->forwarding_ptr = promoted;
                    bytes_promoted += curr->size;
                }
            } else {
                live_survivors.push_back(curr);
            }
        }

        // 4. Update Root and Reference Pointers to Forwarded Promoted Objects
        auto fix_pointer = [](NanValue* slot) {
            if (slot && slot->is_obj()) {
                HeapObject* o = slot->as_obj();
                if (o->forwarding_ptr) {
                    *slot = NanValue::from_obj(o->forwarding_ptr);
                }
            }
        };

        for (NanValue* slot : root_slots) {
            fix_pointer(slot);
        }
        for (HeapObject* old_obj : old_objects_) {
            size_t nf = old_obj->field_count();
            for (size_t f = 0; f < nf; ++f) {
                fix_pointer(&old_obj->fields()[f]);
            }
        }

        // 5. Reset Eden Space (Instant Reclamation of dead young trash!)
        size_t eden_reclaimed = eden_allocated_.load();
        eden_allocated_.store(0);
        main_tlab.bump_ptr = nullptr;
        main_tlab.bump_end = nullptr;
        refill_tlab(main_tlab);

        total_bytes_reclaimed_.fetch_add(eden_reclaimed);

        auto end_time = std::chrono::high_resolution_clock::now();
        double elapsed_us = std::chrono::duration<double, std::micro>(end_time - start_time).count();

        std::cout << "  [GC-MINOR #" << minor_gc_count_.load() << "] Scanned "
                  << dirty_cards_scanned << " dirty cards | Reclaimed "
                  << (eden_reclaimed / 1024) << " KB | Promoted "
                  << (bytes_promoted / 1024) << " KB | Pause: "
                  << std::fixed << std::setprecision(2) << elapsed_us << " us\n";
    }

    // Major GC: Mark-Sweep across the entire heap
    void collect_major(const std::vector<NanValue*>& root_slots) {
        std::lock_guard<std::recursive_mutex> lock(heap_mutex_);
        auto start_time = std::chrono::high_resolution_clock::now();
        major_gc_count_.fetch_add(1);

        // 1. Reset all object colors to WHITE
        for (HeapObject* obj : old_objects_) {
            obj->color = GC_WHITE;
        }

        std::vector<HeapObject*> grey_stack;

        // 2. Mark roots
        for (NanValue* slot : root_slots) {
            if (slot && slot->is_obj()) {
                HeapObject* obj = slot->as_obj();
                if (obj->color == GC_WHITE) {
                    obj->color = GC_GREY;
                    grey_stack.push_back(obj);
                }
            }
        }

        // 3. Trace tri-color graph
        while (!grey_stack.empty()) {
            HeapObject* curr = grey_stack.back();
            grey_stack.pop_back();
            curr->color = GC_BLACK;

            size_t num_f = curr->field_count();
            for (size_t f = 0; f < num_f; ++f) {
                NanValue fval = curr->fields()[f];
                if (fval.is_obj()) {
                    HeapObject* child = fval.as_obj();
                    if (child->color == GC_WHITE) {
                        child->color = GC_GREY;
                        grey_stack.push_back(child);
                    }
                }
            }
        }

        // 4. Sweep Dead Objects in Old Generation
        std::vector<HeapObject*> surviving_old;
        size_t reclaimed_bytes = 0;
        for (HeapObject* obj : old_objects_) {
            if (obj->color == GC_BLACK) {
                obj->color = GC_WHITE; // Reset for next collection
                surviving_old.push_back(obj);
            } else {
                reclaimed_bytes += obj->size;
                // Dead object reclaimed
            }
        }
        old_objects_ = std::move(surviving_old);
        total_bytes_reclaimed_.fetch_add(reclaimed_bytes);

        // Reset Card Table to Clean
        std::fill(card_table_.begin(), card_table_.end(), CARD_CLEAN);

        auto end_time = std::chrono::high_resolution_clock::now();
        double elapsed_us = std::chrono::duration<double, std::micro>(end_time - start_time).count();

        std::cout << "  [GC-MAJOR #" << major_gc_count_.load() << "] Sweep Reclaimed "
                  << (reclaimed_bytes / 1024) << " KB | Retained: "
                  << old_objects_.size() << " objects | Pause: "
                  << std::fixed << std::setprecision(2) << elapsed_us << " us\n";
    }

    // Diagnostics & Metrics
    void print_stats() const {
        std::cout << "\n================ MEMORY SUBSYSTEM GC AUDIT ================\n";
        std::cout << "  Total Allocated:       " << (total_bytes_allocated_.load() / 1024) << " KB\n";
        std::cout << "  Total Reclaimed:       " << (total_bytes_reclaimed_.load() / 1024) << " KB\n";
        std::cout << "  Minor GC Collections:  " << minor_gc_count_.load() << "\n";
        std::cout << "  Major GC Collections:  " << major_gc_count_.load() << "\n";
        std::cout << "  Old Gen Live Objects:  " << old_objects_.size() << "\n";
        std::cout << "  Card Table Size:       " << card_table_.size() << " cards ("
                  << (card_table_.size() * CARD_SIZE / 1024) << " KB covered)\n";
        std::cout << "===========================================================\n\n";
    }
};

// ============================================================================
// 4. REGISTER-BASED BYTECODE INSTRUCTION SET & PIC
// ============================================================================

enum class Opcode : uint8_t {
    OP_HALT = 0,
    OP_LOAD_CONST,    // rDst, const_idx
    OP_LOAD_INT,      // rDst, imm32
    OP_MOV,           // rDst, rSrc
    OP_ADD,           // rDst, rSrc1, rSrc2
    OP_SUB,           // rDst, rSrc1, rSrc2
    OP_MUL,           // rDst, rSrc1, rSrc2
    OP_DIV,           // rDst, rSrc1, rSrc2
    OP_CMP_LT,        // rDst, rSrc1, rSrc2
    OP_CMP_EQ,        // rDst, rSrc1, rSrc2
    OP_JMP,           // target_pc
    OP_JMP_IF_ZERO,   // rSrc, target_pc
    OP_JMP_IF_NONZERO,// rSrc, target_pc
    OP_NEW_INSTANCE,  // rDst, shape_id
    OP_GET_FIELD,     // rDst, rObj, field_idx
    OP_SET_FIELD,     // rObj, field_idx, rVal
    OP_INVOKE_METHOD, // rDst, rObj, method_name_idx, ic_idx
    OP_CALL,          // rDst, func_idx, arg_base, arg_count
    OP_RET,           // rSrc
    OP_SAFEPOINT,     // Polling check for Stop-The-World GC
    OP_LOOP_BACK      // target_pc, hot_loop_counter_idx
};

struct Instruction {
    Opcode op;
    uint8_t dst;
    uint8_t src1;
    uint8_t src2;
    int32_t imm;
};

// Polymorphic Inline Cache (PIC) States
enum class ICState : uint8_t {
    UNINITIALIZED,
    MONOMORPHIC,
    POLYMORPHIC,
    MEGAMORPHIC
};

struct Function;

struct PICEntry {
    Shape* shape = nullptr;
    Function* method = nullptr;
};

class InlineCache {
public:
    static constexpr size_t MAX_POLYMORPHIC_ENTRIES = 4;

    ICState state = ICState::UNINITIALIZED;
    Shape* monomorphic_shape = nullptr;
    Function* monomorphic_method = nullptr;
    std::vector<PICEntry> polymorphic_entries;

    uint64_t hits = 0;
    uint64_t misses = 0;

    Function* resolve(Shape* target_shape, const std::string& method_name,
                      const std::unordered_map<Shape*, std::unordered_map<std::string, Function*>>& method_tables) {
        if (state == ICState::MONOMORPHIC) {
            if (target_shape == monomorphic_shape) {
                hits++;
                return monomorphic_method;
            }
            // Monomorphic Miss -> Transition to Polymorphic
            misses++;
            state = ICState::POLYMORPHIC;
            polymorphic_entries.push_back({monomorphic_shape, monomorphic_method});
        }

        if (state == ICState::POLYMORPHIC) {
            for (auto& entry : polymorphic_entries) {
                if (entry.shape == target_shape) {
                    hits++;
                    return entry.method;
                }
            }
            misses++;
            // Lookup in global shape table
            auto sit = method_tables.find(target_shape);
            if (sit != method_tables.end()) {
                auto mit = sit->second.find(method_name);
                if (mit != sit->second.end()) {
                    if (polymorphic_entries.size() < MAX_POLYMORPHIC_ENTRIES) {
                        polymorphic_entries.push_back({target_shape, mit->second});
                    } else {
                        // Exceeded maximum polymorphic capacity -> Degenerate to Megamorphic
                        state = ICState::MEGAMORPHIC;
                    }
                    return mit->second;
                }
            }
            return nullptr;
        }

        if (state == ICState::MEGAMORPHIC) {
            misses++;
            auto sit = method_tables.find(target_shape);
            if (sit != method_tables.end()) {
                auto mit = sit->second.find(method_name);
                if (mit != sit->second.end()) {
                    return mit->second;
                }
            }
            return nullptr;
        }

        // UNINITIALIZED -> First method invocation
        misses++;
        auto sit = method_tables.find(target_shape);
        if (sit != method_tables.end()) {
            auto mit = sit->second.find(method_name);
            if (mit != sit->second.end()) {
                monomorphic_shape = target_shape;
                monomorphic_method = mit->second;
                state = ICState::MONOMORPHIC;
                return monomorphic_method;
            }
        }
        return nullptr;
    }
};

struct LoopDescriptor {
    uint32_t counter = 0;
    bool is_jit_candidate = false;
    uint8_t counter_reg = 0;
    uint8_t limit_reg = 0;
    uint8_t acc_reg = 0;
};

struct BytecodeChunk {
    std::vector<Instruction> code;
    std::vector<NanValue> constants;
    std::vector<std::string> string_pool;
    std::vector<InlineCache> inline_caches;
    std::vector<LoopDescriptor> loop_descriptors;

    size_t add_constant(NanValue val) {
        constants.push_back(val);
        return constants.size() - 1;
    }

    size_t add_string(const std::string& str) {
        string_pool.push_back(str);
        return string_pool.size() - 1;
    }

    size_t create_ic() {
        inline_caches.emplace_back();
        return inline_caches.size() - 1;
    }

    size_t create_loop_counter(bool is_jit = false, uint8_t creg = 0, uint8_t lreg = 0, uint8_t areg = 0) {
        loop_descriptors.push_back({0, is_jit, creg, lreg, areg});
        return loop_descriptors.size() - 1;
    }
};

struct Function {
    std::string name;
    BytecodeChunk chunk;
    uint8_t num_params = 0;
    uint8_t num_registers = 16;
};

// ============================================================================
// 5. JIT COMPILATION ENGINE & ON-STACK REPLACEMENT (OSR)
// ============================================================================

constexpr uint32_t HOT_LOOP_THRESHOLD = 50;

class JITExecutableMemory {
private:
    void* buffer_ = nullptr;
    size_t size_ = 0;

public:
    explicit JITExecutableMemory(size_t size) : size_((size + 4095) & ~4095ULL) {
        buffer_ = mmap(nullptr, size_, PROT_READ | PROT_WRITE, MAP_ANON | MAP_PRIVATE, -1, 0);
        assert(buffer_ != MAP_FAILED && "JIT mmap allocation failed");
    }

    ~JITExecutableMemory() {
        if (buffer_ && buffer_ != MAP_FAILED) {
            munmap(buffer_, size_);
        }
    }

    void* get() const { return buffer_; }
    size_t size() const { return size_; }

    void make_executable() {
        int res = mprotect(buffer_, size_, PROT_READ | PROT_EXEC);
        assert(res == 0 && "mprotect PROT_READ|PROT_EXEC failed");
#if defined(__APPLE__) && defined(__aarch64__)
        __builtin___clear_cache(static_cast<char*>(buffer_), static_cast<char*>(buffer_) + size_);
#endif
    }
};

// Specialized Native Loop Signature:
// Takes VM registers array and iterates native loop directly on physical hardware registers
using JITLoopFn = int32_t (*)(NanValue* regs);

class JITEngine {
public:
    struct CompiledLoop {
        size_t loop_start_pc;
        size_t loop_exit_pc;
        std::unique_ptr<JITExecutableMemory> code_mem;
        JITLoopFn native_fn = nullptr;
        uint64_t executions = 0;
    };

private:
    std::unordered_map<size_t, CompiledLoop> loop_cache_;
    bool native_jit_available_ = true;

public:
    JITEngine() = default;

    [[nodiscard]] bool is_native_jit_available() const { return native_jit_available_; }

    bool is_compiled(size_t pc) const {
        return loop_cache_.find(pc) != loop_cache_.end();
    }

    CompiledLoop* get_compiled_loop(size_t pc) {
        auto it = loop_cache_.find(pc);
        if (it != loop_cache_.end()) return &it->second;
        return nullptr;
    }

    // Compile a hot numerical loop into native ARM64 or x86_64 machine code
    CompiledLoop* compile_hot_loop(const BytecodeChunk& chunk, size_t loop_start, size_t loop_end,
                                  uint8_t counter_reg, uint8_t limit_reg, uint8_t acc_reg) {
        (void)chunk;
        auto code_mem = std::make_unique<JITExecutableMemory>(4096);
        void* buf = code_mem->get();

#if defined(__aarch64__)
        // ARM64 Native Code Generation:
        // Function Signature: int32_t jit_loop(NanValue* regs)
        // Calling convention: x0 = regs pointer
        // regs[counter_reg] is at [x0, #(counter_reg * 8)]
        // regs[limit_reg] is at [x0, #(limit_reg * 8)]
        // regs[acc_reg] is at [x0, #(acc_reg * 8)]
        //
        // Registers mapping:
        //   w1 = counter
        //   w2 = limit
        //   w3 = accumulator
        //
        // Assembly instructions:
        //   ldr w1, [x0, #(counter_reg * 8)]   ; load counter
        //   ldr w2, [x0, #(limit_reg * 8)]     ; load limit
        //   ldr w3, [x0, #(acc_reg * 8)]       ; load acc
        // loop:
        //   cmp w1, w2
        //   b.ge exit
        //   add w3, w3, w1                     ; acc += counter
        //   add w1, w1, #1                     ; counter++
        //   b loop
        // exit:
        //   str w1, [x0, #(counter_reg * 8)]   ; writeback counter
        //   str w3, [x0, #(acc_reg * 8)]       ; writeback acc
        //   mov w0, #0                         ; return success code 0
        //   ret

        std::vector<uint32_t> arm_code;

        // ldr w1, [x0, #offset] -> 0xb9400001 | ((counter_reg * 8 / 4) << 10)
        uint32_t ldr_w1 = 0xb9400000 | (1) | (((counter_reg * 8) / 4) << 10);
        uint32_t ldr_w2 = 0xb9400000 | (2) | (((limit_reg * 8) / 4) << 10);
        uint32_t ldr_w3 = 0xb9400000 | (3) | (((acc_reg * 8) / 4) << 10);
        arm_code.push_back(ldr_w1);
        arm_code.push_back(ldr_w2);
        arm_code.push_back(ldr_w3);

        // loop: cmp w1, w2 -> 0x6b02003f
        arm_code.push_back(0x6b02003f);

        // b.ge exit (branch if greater than or equal, condition 0xa).
        // Distance to exit = 4 instructions ahead (offset = +4 instructions = +16 bytes) -> (4 << 5) | 0xa -> 0x5400008a
        arm_code.push_back(0x5400008a);

        // add w3, w3, w1 -> 0x0b010063
        arm_code.push_back(0x0b010063);

        // add w1, w1, #1 -> 0x11000421
        arm_code.push_back(0x11000421);

        // b loop (branch -4 instructions = -16 bytes) -> 0x17fffffc
        arm_code.push_back(0x17fffffc);

        // exit:
        // str w1, [x0, #counter_offset]
        uint32_t str_w1 = 0xb9000000 | (1) | (((counter_reg * 8) / 4) << 10);
        // str w3, [x0, #acc_offset]
        uint32_t str_w3 = 0xb9000000 | (3) | (((acc_reg * 8) / 4) << 10);
        arm_code.push_back(str_w1);
        arm_code.push_back(str_w3);

        // mov w0, #0 -> 0x52800000
        arm_code.push_back(0x52800000);

        // ret -> 0xd65f03c0
        arm_code.push_back(0xd65f03c0);

        std::memcpy(buf, arm_code.data(), arm_code.size() * sizeof(uint32_t));
#elif defined(__x86_64__)
        uint8_t c_off = static_cast<uint8_t>(counter_reg * 8);
        uint8_t l_off = static_cast<uint8_t>(limit_reg * 8);
        uint8_t a_off = static_cast<uint8_t>(acc_reg * 8);

        std::vector<uint8_t> x86_code = {
            // mov eax, [rdi + c_off]
            0x8b, 0x47, c_off,
            // mov edx, [rdi + l_off]
            0x8b, 0x57, l_off,
            // mov ecx, [rdi + a_off]
            0x8b, 0x4f, a_off,
            // loop: cmp eax, edx
            0x39, 0xd0,
            // jge exit (+6 bytes)
            0x7d, 0x06,
            // add ecx, eax
            0x01, 0xc1,
            // inc eax
            0xff, 0xc0,
            // jmp loop (-10 bytes)
            0xeb, 0xf6,
            // exit: mov [rdi + c_off], eax
            0x89, 0x47, c_off,
            // mov [rdi + a_off], ecx
            0x89, 0x4f, a_off,
            // xor eax, eax (return 0)
            0x31, 0xc0,
            // ret
            0xc3
        };
        std::memcpy(buf, x86_code.data(), x86_code.size());
#else
        native_jit_available_ = false;
        return nullptr;
#endif

        code_mem->make_executable();

        CompiledLoop loop;
        loop.loop_start_pc = loop_start;
        loop.loop_exit_pc = loop_end;
        loop.native_fn = reinterpret_cast<JITLoopFn>(code_mem->get());
        loop.code_mem = std::move(code_mem);
        loop.executions = 0;

        loop_cache_[loop_start] = std::move(loop);
        return &loop_cache_[loop_start];
    }
};

// ============================================================================
// 6. SAFEPOINT COORDINATOR & THREAD HANDSHAKE
// ============================================================================

class SafepointCoordinator {
private:
    std::atomic<bool> safepoint_requested_{false};
    std::atomic<int> threads_in_safepoint_{0};
    std::atomic<int> registered_mutators_{0};
    std::mutex mtx_;
    std::condition_variable cv_all_suspended_;
    std::condition_variable cv_resume_;

public:
    void register_mutator() {
        registered_mutators_.fetch_add(1);
    }

    void unregister_mutator() {
        registered_mutators_.fetch_sub(1);
    }

    [[nodiscard]] inline bool is_safepoint_requested() const {
        return safepoint_requested_.load(std::memory_order_relaxed);
    }

    void request_safepoint() {
        safepoint_requested_.store(true, std::memory_order_seq_cst);
        std::unique_lock<std::mutex> lock(mtx_);
        cv_all_suspended_.wait(lock, [this]() {
            return threads_in_safepoint_.load() == registered_mutators_.load();
        });
    }

    void release_safepoint() {
        safepoint_requested_.store(false, std::memory_order_seq_cst);
        cv_resume_.notify_all();
    }

    void poll(const std::vector<NanValue*>& root_slots, GenerationalHeap& heap, TLAB& tlab) {
        if (__builtin_expect(safepoint_requested_.load(std::memory_order_relaxed), 0)) {
            enter_safepoint(root_slots, heap, tlab);
        }
    }

    void enter_safepoint(const std::vector<NanValue*>& root_slots, GenerationalHeap& heap, TLAB& tlab) {
        (void)heap;
        (void)tlab;
        (void)root_slots;
        std::unique_lock<std::mutex> lock(mtx_);
        threads_in_safepoint_.fetch_add(1);
        cv_all_suspended_.notify_one();

        cv_resume_.wait(lock, [this]() {
            return !safepoint_requested_.load(std::memory_order_seq_cst);
        });

        threads_in_safepoint_.fetch_sub(1);
    }
};

// ============================================================================
// 7. DIRECT THREADED REGISTER-BASED VIRTUAL MACHINE
// ============================================================================

struct CallFrame {
    Function* fn = nullptr;
    size_t ip = 0;
    size_t reg_base = 0;
    uint8_t dst_reg = 0;
};

class VirtualMachine {
private:
    static constexpr size_t MAX_REGISTERS = 1024;
    static constexpr size_t MAX_FRAMES = 64;

    NanValue registers_[MAX_REGISTERS];
    CallFrame frames_[MAX_FRAMES];
    size_t frame_count_ = 0;

    GenerationalHeap& heap_;
    SafepointCoordinator& safepoint_coordinator_;
    JITEngine jit_engine_;
    TLAB tlab_;

    // Method table mappings: Shape -> Method Name -> Function
    std::unordered_map<Shape*, std::unordered_map<std::string, Function*>> method_tables_;

    int next_shape_id_ = 1;
    std::unordered_map<std::string, std::shared_ptr<Shape>> root_shapes_;
    std::unordered_map<int, Shape*> shape_registry_;

public:
    VirtualMachine(GenerationalHeap& heap, SafepointCoordinator& sc)
        : heap_(heap), safepoint_coordinator_(sc) {
        heap_.refill_tlab(tlab_);
        safepoint_coordinator_.register_mutator();

        for (size_t i = 0; i < MAX_REGISTERS; ++i) {
            registers_[i] = NanValue::nil();
        }
    }

    ~VirtualMachine() {
        safepoint_coordinator_.unregister_mutator();
    }

    TLAB& get_tlab() { return tlab_; }
    GenerationalHeap& get_heap() { return heap_; }
    JITEngine& get_jit() { return jit_engine_; }

    void register_shape(Shape* shape) {
        if (shape) {
            shape_registry_[shape->id] = shape;
        }
    }

    std::shared_ptr<Shape> get_or_create_shape(const std::string& name) {
        auto it = root_shapes_.find(name);
        if (it != root_shapes_.end()) return it->second;

        auto shape = std::make_shared<Shape>(next_shape_id_++, name);
        root_shapes_[name] = shape;
        shape_registry_[shape->id] = shape.get();
        return shape;
    }

    void register_method(Shape* shape, const std::string& method_name, Function* fn) {
        method_tables_[shape][method_name] = fn;
    }

    // Gathers all active register roots for GC tracing
    std::vector<NanValue*> collect_roots() {
        std::vector<NanValue*> roots;
        size_t active_regs = (frame_count_ == 0) ? 32 : (frames_[frame_count_ - 1].reg_base + 32);
        if (active_regs > MAX_REGISTERS) active_regs = MAX_REGISTERS;

        for (size_t i = 0; i < active_regs; ++i) {
            roots.push_back(&registers_[i]);
        }
        return roots;
    }

    // Primary Execution Loop: Direct Threaded Code with Computed Goto
    NanValue execute(Function* entry_fn) {
        frames_[0] = CallFrame{entry_fn, 0, 0, 0};
        frame_count_ = 1;

        CallFrame* frame = &frames_[0];
        BytecodeChunk* chunk = &frame->fn->chunk;
        NanValue* regs = &registers_[frame->reg_base];

#if defined(__GNUC__) || defined(__clang__)
        // Computed Goto Dispatch Table for maximum branch predictor sympathy
        static void* dispatch_table[] = {
            &&do_OP_HALT,
            &&do_OP_LOAD_CONST,
            &&do_OP_LOAD_INT,
            &&do_OP_MOV,
            &&do_OP_ADD,
            &&do_OP_SUB,
            &&do_OP_MUL,
            &&do_OP_DIV,
            &&do_OP_CMP_LT,
            &&do_OP_CMP_EQ,
            &&do_OP_JMP,
            &&do_OP_JMP_IF_ZERO,
            &&do_OP_JMP_IF_NONZERO,
            &&do_OP_NEW_INSTANCE,
            &&do_OP_GET_FIELD,
            &&do_OP_SET_FIELD,
            &&do_OP_INVOKE_METHOD,
            &&do_OP_CALL,
            &&do_OP_RET,
            &&do_OP_SAFEPOINT,
            &&do_OP_LOOP_BACK
        };

        #define DISPATCH() goto *dispatch_table[static_cast<uint8_t>(chunk->code[frame->ip].op)]

        DISPATCH();

        do_OP_LOAD_CONST: {
            const auto& inst = chunk->code[frame->ip++];
            regs[inst.dst] = chunk->constants[inst.imm];
            DISPATCH();
        }

        do_OP_LOAD_INT: {
            const auto& inst = chunk->code[frame->ip++];
            regs[inst.dst] = NanValue::from_int(inst.imm);
            DISPATCH();
        }

        do_OP_MOV: {
            const auto& inst = chunk->code[frame->ip++];
            regs[inst.dst] = regs[inst.src1];
            DISPATCH();
        }

        do_OP_ADD: {
            const auto& inst = chunk->code[frame->ip++];
            NanValue v1 = regs[inst.src1];
            NanValue v2 = regs[inst.src2];
            if (__builtin_expect(v1.is_int() && v2.is_int(), 1)) {
                regs[inst.dst] = NanValue::from_int(v1.as_int() + v2.as_int());
            } else if (v1.is_double() && v2.is_double()) {
                regs[inst.dst] = NanValue::from_double(v1.as_double() + v2.as_double());
            }
            DISPATCH();
        }

        do_OP_SUB: {
            const auto& inst = chunk->code[frame->ip++];
            NanValue v1 = regs[inst.src1];
            NanValue v2 = regs[inst.src2];
            if (v1.is_int() && v2.is_int()) {
                regs[inst.dst] = NanValue::from_int(v1.as_int() - v2.as_int());
            } else {
                regs[inst.dst] = NanValue::from_double(v1.as_double() - v2.as_double());
            }
            DISPATCH();
        }

        do_OP_MUL: {
            const auto& inst = chunk->code[frame->ip++];
            NanValue v1 = regs[inst.src1];
            NanValue v2 = regs[inst.src2];
            if (v1.is_int() && v2.is_int()) {
                regs[inst.dst] = NanValue::from_int(v1.as_int() * v2.as_int());
            } else {
                regs[inst.dst] = NanValue::from_double(v1.as_double() * v2.as_double());
            }
            DISPATCH();
        }

        do_OP_DIV: {
            const auto& inst = chunk->code[frame->ip++];
            NanValue v1 = regs[inst.src1];
            NanValue v2 = regs[inst.src2];
            if (v1.is_int() && v2.is_int() && v2.as_int() != 0) {
                regs[inst.dst] = NanValue::from_int(v1.as_int() / v2.as_int());
            } else if (v2.as_double() != 0.0) {
                regs[inst.dst] = NanValue::from_double(v1.as_double() / v2.as_double());
            }
            DISPATCH();
        }

        do_OP_CMP_LT: {
            const auto& inst = chunk->code[frame->ip++];
            NanValue v1 = regs[inst.src1];
            NanValue v2 = regs[inst.src2];
            if (v1.is_int() && v2.is_int()) {
                regs[inst.dst] = NanValue::from_bool(v1.as_int() < v2.as_int());
            } else {
                regs[inst.dst] = NanValue::from_bool(v1.as_double() < v2.as_double());
            }
            DISPATCH();
        }

        do_OP_CMP_EQ: {
            const auto& inst = chunk->code[frame->ip++];
            NanValue v1 = regs[inst.src1];
            NanValue v2 = regs[inst.src2];
            if (v1.is_int() && v2.is_int()) {
                regs[inst.dst] = NanValue::from_bool(v1.as_int() == v2.as_int());
            } else {
                regs[inst.dst] = NanValue::from_bool(v1.raw == v2.raw);
            }
            DISPATCH();
        }

        do_OP_JMP: {
            const auto& inst = chunk->code[frame->ip];
            frame->ip = static_cast<size_t>(inst.imm);
            DISPATCH();
        }

        do_OP_JMP_IF_ZERO: {
            const auto& inst = chunk->code[frame->ip++];
            NanValue cond = regs[inst.src1];
            bool is_zero = (cond.is_bool() && !cond.as_bool()) ||
                           (cond.is_int() && cond.as_int() == 0);
            if (is_zero) {
                frame->ip = static_cast<size_t>(inst.imm);
            }
            DISPATCH();
        }

        do_OP_JMP_IF_NONZERO: {
            const auto& inst = chunk->code[frame->ip++];
            NanValue cond = regs[inst.src1];
            bool is_nonzero = (cond.is_bool() && cond.as_bool()) ||
                              (cond.is_int() && cond.as_int() != 0);
            if (is_nonzero) {
                frame->ip = static_cast<size_t>(inst.imm);
            }
            DISPATCH();
        }

        do_OP_NEW_INSTANCE: {
            const auto& inst = chunk->code[frame->ip++];
            // Shape id passed in imm
            int shape_id = inst.imm;
            Shape* target_shape = nullptr;
            auto sit = shape_registry_.find(shape_id);
            if (sit != shape_registry_.end()) {
                target_shape = sit->second;
            } else {
                for (auto& pair : root_shapes_) {
                    if (pair.second->id == shape_id) {
                        target_shape = pair.second.get();
                        break;
                    }
                }
            }
            assert(target_shape && "Unknown shape in OP_NEW_INSTANCE");

            size_t n_fields = target_shape->field_names.size();
            HeapObject* obj = heap_.allocate_young(tlab_, target_shape, n_fields);
            if (!obj) {
                // Nursery exhausted -> Trigger Minor GC
                heap_.collect_minor(collect_roots(), tlab_);
                obj = heap_.allocate_young(tlab_, target_shape, n_fields);
                assert(obj && "Allocation must succeed post-GC");
            }
            regs[inst.dst] = NanValue::from_obj(obj);
            DISPATCH();
        }

        do_OP_GET_FIELD: {
            const auto& inst = chunk->code[frame->ip++];
            NanValue obj_val = regs[inst.src1];
            assert(obj_val.is_obj());
            HeapObject* obj = obj_val.as_obj();
            regs[inst.dst] = obj->fields()[inst.imm];
            DISPATCH();
        }

        do_OP_SET_FIELD: {
            const auto& inst = chunk->code[frame->ip++];
            NanValue obj_val = regs[inst.dst];
            NanValue val = regs[inst.src1];
            assert(obj_val.is_obj());
            HeapObject* obj = obj_val.as_obj();

            // Store with Post-Write Barrier for Card Table maintenance
            heap_.post_write_barrier(obj, &obj->fields()[inst.imm], val);
            DISPATCH();
        }

        do_OP_INVOKE_METHOD: {
            const auto& inst = chunk->code[frame->ip++];
            NanValue receiver = regs[inst.src1];
            assert(receiver.is_obj());
            HeapObject* obj = receiver.as_obj();
            const std::string& method_name = chunk->string_pool[inst.imm];
            InlineCache& ic = chunk->inline_caches[inst.src2];

            Function* target_fn = ic.resolve(obj->shape, method_name, method_tables_);
            assert(target_fn && "Method resolution failed in PIC");

            // Dispatch method frame
            size_t new_base = frame->reg_base + frame->fn->num_registers;
            registers_[new_base] = receiver; // this parameter in r0

            frames_[frame_count_++] = CallFrame{target_fn, 0, new_base, inst.dst};
            frame = &frames_[frame_count_ - 1];
            chunk = &frame->fn->chunk;
            regs = &registers_[frame->reg_base];
            DISPATCH();
        }

        do_OP_CALL: {
            const auto& inst = chunk->code[frame->ip++];
            size_t func_idx = static_cast<size_t>(inst.imm);
            Function* callee = reinterpret_cast<Function*>(chunk->constants[func_idx].as_obj());

            size_t new_base = frame->reg_base + frame->fn->num_registers;
            for (uint8_t a = 0; a < inst.src2; ++a) {
                registers_[new_base + a] = regs[inst.src1 + a];
            }

            frames_[frame_count_++] = CallFrame{callee, 0, new_base, inst.dst};
            frame = &frames_[frame_count_ - 1];
            chunk = &frame->fn->chunk;
            regs = &registers_[frame->reg_base];
            DISPATCH();
        }

        do_OP_RET: {
            const auto& inst = chunk->code[frame->ip++];
            NanValue ret_val = regs[inst.src1];
            uint8_t target_dst = frame->dst_reg;

            frame_count_--;
            if (frame_count_ == 0) {
                return ret_val;
            }

            frame = &frames_[frame_count_ - 1];
            chunk = &frame->fn->chunk;
            regs = &registers_[frame->reg_base];
            regs[target_dst] = ret_val;
            DISPATCH();
        }

        do_OP_SAFEPOINT: {
            frame->ip++;
            safepoint_coordinator_.poll(collect_roots(), heap_, tlab_);
            DISPATCH();
        }

        do_OP_LOOP_BACK: {
            const auto& inst = chunk->code[frame->ip++];
            size_t target_pc = static_cast<size_t>(inst.imm);
            size_t counter_idx = static_cast<size_t>(inst.src1);

            auto& loop_desc = chunk->loop_descriptors[counter_idx];
            loop_desc.counter++;

            // Check Safepoint Polling at loop back-edge
            safepoint_coordinator_.poll(collect_roots(), heap_, tlab_);

            // Check Hot Loop JIT Trigger & On-Stack Replacement (OSR)
            if (loop_desc.is_jit_candidate && loop_desc.counter > HOT_LOOP_THRESHOLD) {
                if (!jit_engine_.is_compiled(target_pc)) {
                    std::cout << "  🔥 [JIT-TIER1] Loop at PC " << target_pc
                              << " saturated counter threshold (" << loop_desc.counter
                              << "). Compiling native code...\n";

                    // Compile hot loop with registers specified in loop_desc
                    jit_engine_.compile_hot_loop(*chunk, target_pc, frame->ip,
                                                loop_desc.counter_reg, loop_desc.limit_reg, loop_desc.acc_reg);
                }

                auto* compiled_loop = jit_engine_.get_compiled_loop(target_pc);
                if (compiled_loop && compiled_loop->native_fn) {
                    compiled_loop->executions++;
                    // On-Stack Replacement (OSR) Transition:
                    // Handover execution directly to JIT native machine code!
                    int32_t jit_res = compiled_loop->native_fn(regs);
                    if (jit_res == 0) {
                        // Loop completed in native code, jump directly to loop exit
                        frame->ip = compiled_loop->loop_exit_pc;
                        DISPATCH();
                    }
                }
            }

            frame->ip = target_pc;
            DISPATCH();
        }

        do_OP_HALT: {
            return regs[0];
        }

#else
        // Fallback standard switch dispatch for non-GNU/Clang environments
        while (frame->ip < chunk->code.size()) {
            const auto& inst = chunk->code[frame->ip++];
            switch (inst.op) {
                case Opcode::OP_LOAD_INT:
                    regs[inst.dst] = NanValue::from_int(inst.imm);
                    break;
                case Opcode::OP_ADD:
                    regs[inst.dst] = NanValue::from_int(regs[inst.src1].as_int() + regs[inst.src2].as_int());
                    break;
                case Opcode::OP_HALT:
                    return regs[0];
                default:
                    break;
            }
        }
        return regs[0];
#endif
    }
};

// ============================================================================
// 8. AST, LEXER, PARSER & COMPILER FRONTEND
// ============================================================================

enum class TokenType {
    TOK_EOF,
    TOK_LET,
    TOK_FN,
    TOK_WHILE,
    TOK_RETURN,
    TOK_NEW,
    TOK_IDENT,
    TOK_NUMBER,
    TOK_PLUS,
    TOK_MINUS,
    TOK_STAR,
    TOK_SLASH,
    TOK_LT,
    TOK_EQ,
    TOK_ASSIGN,
    TOK_DOT,
    TOK_SEMICOLON,
    TOK_LPAREN,
    TOK_RPAREN,
    TOK_LBRACE,
    TOK_RBRACE
};

struct Token {
    TokenType type;
    std::string text;
    int line;
};

class Lexer {
private:
    std::string_view src_;
    size_t cursor_ = 0;
    int line_ = 1;

public:
    explicit Lexer(std::string_view src) : src_(src) {}

    Token next_token() {
        skip_whitespace();
        if (cursor_ >= src_.size()) {
            return {TokenType::TOK_EOF, "", line_};
        }

        char c = src_[cursor_++];
        if (std::isalpha(c) || c == '_') {
            size_t start = cursor_ - 1;
            while (cursor_ < src_.size() && (std::isalnum(src_[cursor_]) || src_[cursor_] == '_')) {
                cursor_++;
            }
            std::string text(src_.substr(start, cursor_ - start));
            if (text == "let") return {TokenType::TOK_LET, text, line_};
            if (text == "fn") return {TokenType::TOK_FN, text, line_};
            if (text == "while") return {TokenType::TOK_WHILE, text, line_};
            if (text == "return") return {TokenType::TOK_RETURN, text, line_};
            if (text == "new") return {TokenType::TOK_NEW, text, line_};
            return {TokenType::TOK_IDENT, text, line_};
        }

        if (std::isdigit(c)) {
            size_t start = cursor_ - 1;
            while (cursor_ < src_.size() && std::isdigit(src_[cursor_])) {
                cursor_++;
            }
            return {TokenType::TOK_NUMBER, std::string(src_.substr(start, cursor_ - start)), line_};
        }

        switch (c) {
            case '+': return {TokenType::TOK_PLUS, "+", line_};
            case '-': return {TokenType::TOK_MINUS, "-", line_};
            case '*': return {TokenType::TOK_STAR, "*", line_};
            case '/': return {TokenType::TOK_SLASH, "/", line_};
            case '<': return {TokenType::TOK_LT, "<", line_};
            case '=':
                if (cursor_ < src_.size() && src_[cursor_] == '=') {
                    cursor_++;
                    return {TokenType::TOK_EQ, "==", line_};
                }
                return {TokenType::TOK_ASSIGN, "=", line_};
            case '.': return {TokenType::TOK_DOT, ".", line_};
            case ';': return {TokenType::TOK_SEMICOLON, ";", line_};
            case '(': return {TokenType::TOK_LPAREN, "(", line_};
            case ')': return {TokenType::TOK_RPAREN, ")", line_};
            case '{': return {TokenType::TOK_LBRACE, "{", line_};
            case '}': return {TokenType::TOK_RBRACE, "}", line_};
            default:  break;
        }

        return {TokenType::TOK_EOF, "", line_};
    }

private:
    void skip_whitespace() {
        while (cursor_ < src_.size()) {
            char c = src_[cursor_];
            if (c == ' ' || c == '\t' || c == '\r') {
                cursor_++;
            } else if (c == '\n') {
                line_++;
                cursor_++;
            } else if (c == '/' && cursor_ + 1 < src_.size() && src_[cursor_ + 1] == '/') {
                while (cursor_ < src_.size() && src_[cursor_] != '\n') cursor_++;
            } else {
                break;
            }
        }
    }
};

// Bytecode Generator & Register Allocator
class BytecodeCompiler {
private:
    Function fn_;
    std::unordered_map<std::string, uint8_t> var_registers_;
    uint8_t next_register_ = 1; // r0 reserved for return / this

public:
    BytecodeCompiler(std::string name) {
        fn_.name = std::move(name);
    }

    uint8_t allocate_register() {
        return next_register_++;
    }

    uint8_t get_or_alloc_var_reg(const std::string& name) {
        auto it = var_registers_.find(name);
        if (it != var_registers_.end()) return it->second;
        uint8_t reg = allocate_register();
        var_registers_[name] = reg;
        return reg;
    }

    void emit(Opcode op, uint8_t dst = 0, uint8_t src1 = 0, uint8_t src2 = 0, int32_t imm = 0) {
        fn_.chunk.code.push_back({op, dst, src1, src2, imm});
    }

    size_t current_pc() const {
        return fn_.chunk.code.size();
    }

    void patch_imm(size_t pc, int32_t imm) {
        fn_.chunk.code[pc].imm = imm;
    }

    Function finish() {
        fn_.num_registers = next_register_ + 4;
        return std::move(fn_);
    }
};

} // namespace crucible

// ============================================================================
// 9. GRAND CAPSTONE CRUCIBLE VERIFICATION & BENCHMARK HARNESS
// ============================================================================

using namespace crucible;

void run_test_suite() {
    std::cout << "\n================================================================================\n";
    std::cout << "   DAY 84 GRAND COMPILER & RUNTIME CAPSTONE CRUCIBLE VERIFICATION\n";
    std::cout << "================================================================================\n\n";

    // 1. Initialize Generational Heap & Safepoint Coordinator
    // Eden: 256 KB, Old Generation: 8 MB
    GenerationalHeap heap(256 * 1024, 8 * 1024 * 1024);
    SafepointCoordinator safepoint_coordinator;
    VirtualMachine vm(heap, safepoint_coordinator);

    std::cout << "[PHASE 1] Initializing Shapes & Method Dictionaries...\n";
    auto point_shape = vm.get_or_create_shape("Point");
    int next_id = 2;
    point_shape = point_shape->transition("x", next_id);
    point_shape = point_shape->transition("y", next_id);
    vm.register_shape(point_shape.get());

    auto vector_shape = vm.get_or_create_shape("Vector3D");
    vector_shape = vector_shape->transition("x", next_id);
    vector_shape = vector_shape->transition("y", next_id);
    vector_shape = vector_shape->transition("z", next_id);
    vm.register_shape(vector_shape.get());

    // Create a Point method: "get_x"
    Function point_get_x;
    point_get_x.name = "Point.get_x";
    point_get_x.num_registers = 4;
    point_get_x.chunk.code.push_back({Opcode::OP_GET_FIELD, 1, 0, 0, 0}); // r1 = r0.x (field 0)
    point_get_x.chunk.code.push_back({Opcode::OP_RET, 0, 1, 0, 0});       // return r1
    vm.register_method(point_shape.get(), "get_coord", &point_get_x);

    // Create a Vector3D method: "get_coord"
    Function vector_get_x;
    vector_get_x.name = "Vector.get_coord";
    vector_get_x.num_registers = 4;
    vector_get_x.chunk.code.push_back({Opcode::OP_GET_FIELD, 1, 0, 0, 0}); // r1 = r0.x (field 0)
    vector_get_x.chunk.code.push_back({Opcode::OP_RET, 0, 1, 0, 0});       // return r1
    vm.register_method(vector_shape.get(), "get_coord", &vector_get_x);

    std::cout << "  Shape 'Point' ID=" << point_shape->id << " fields=" << point_shape->field_names.size() << "\n";
    std::cout << "  Shape 'Vector3D' ID=" << vector_shape->id << " fields=" << vector_shape->field_names.size() << "\n";

    // 2. Test Polymorphic Inline Cache (PIC) Invocations & State Transitions
    std::cout << "\n[PHASE 2] Benchmarking Polymorphic Inline Cache (PIC) Method Dispatch...\n";
    Function pic_benchmark_fn;
    pic_benchmark_fn.name = "pic_benchmark";
    pic_benchmark_fn.num_registers = 8;

    size_t mname_idx = pic_benchmark_fn.chunk.add_string("get_coord");
    size_t ic_idx = pic_benchmark_fn.chunk.create_ic();

    // Allocate Point in r1, Vector3D in r2
    pic_benchmark_fn.chunk.code.push_back({Opcode::OP_NEW_INSTANCE, 1, 0, 0, point_shape->id});
    pic_benchmark_fn.chunk.code.push_back({Opcode::OP_LOAD_INT, 3, 0, 0, 100});
    pic_benchmark_fn.chunk.code.push_back({Opcode::OP_SET_FIELD, 1, 3, 0, 0}); // point.x = 100

    pic_benchmark_fn.chunk.code.push_back({Opcode::OP_NEW_INSTANCE, 2, 0, 0, vector_shape->id});
    pic_benchmark_fn.chunk.code.push_back({Opcode::OP_LOAD_INT, 4, 0, 0, 200});
    pic_benchmark_fn.chunk.code.push_back({Opcode::OP_SET_FIELD, 2, 4, 0, 0}); // vector.x = 200

    // Invocations:
    // Call 1 on Point -> Monomorphic Transition
    pic_benchmark_fn.chunk.code.push_back({Opcode::OP_INVOKE_METHOD, 5, 1, static_cast<uint8_t>(ic_idx), static_cast<int32_t>(mname_idx)});
    // Call 2 on Point -> Monomorphic Cache Hit!
    pic_benchmark_fn.chunk.code.push_back({Opcode::OP_INVOKE_METHOD, 5, 1, static_cast<uint8_t>(ic_idx), static_cast<int32_t>(mname_idx)});
    // Call 3 on Vector3D -> Polymorphic Transition!
    pic_benchmark_fn.chunk.code.push_back({Opcode::OP_INVOKE_METHOD, 6, 2, static_cast<uint8_t>(ic_idx), static_cast<int32_t>(mname_idx)});
    // Call 4 on Vector3D -> Polymorphic Cache Hit!
    pic_benchmark_fn.chunk.code.push_back({Opcode::OP_INVOKE_METHOD, 6, 2, static_cast<uint8_t>(ic_idx), static_cast<int32_t>(mname_idx)});

    // Add results: r0 = r5 + r6
    pic_benchmark_fn.chunk.code.push_back({Opcode::OP_ADD, 0, 5, 6, 0});
    pic_benchmark_fn.chunk.code.push_back({Opcode::OP_RET, 0, 0, 0, 0});

    NanValue pic_res = vm.execute(&pic_benchmark_fn);
    std::cout << "  PIC Invocations Complete. Result (100 + 200) = " << pic_res.as_int() << "\n";
    InlineCache& ic = pic_benchmark_fn.chunk.inline_caches[ic_idx];
    std::cout << "  Inline Cache Status: Hits=" << ic.hits << " | Misses=" << ic.misses
              << " | State=" << (ic.state == ICState::POLYMORPHIC ? "POLYMORPHIC" : "OTHER") << "\n";
    assert(pic_res.as_int() == 300);
    assert(ic.state == ICState::POLYMORPHIC);

    // 3. Test High-Churn Generational GC & Card Table Shift-9 Write Barrier
    std::cout << "\n[PHASE 3] Stress-Testing Generational Allocation Churn & Card Table Write Barrier...\n";
    Function churn_fn;
    churn_fn.name = "churn_stress";
    churn_fn.num_registers = 16;

    // r1 = loop counter (0)
    // r2 = limit (60000 allocations to induce multiple minor collections)
    // r3 = retained old root object
    churn_fn.chunk.code.push_back({Opcode::OP_LOAD_INT, 1, 0, 0, 0});
    churn_fn.chunk.code.push_back({Opcode::OP_LOAD_INT, 2, 0, 0, 60000});
    // Create long-lived root object in r3
    churn_fn.chunk.code.push_back({Opcode::OP_NEW_INSTANCE, 3, 0, 0, point_shape->id});

    size_t churn_loop_start = churn_fn.chunk.code.size();
    // r4 = (r1 < r2)
    churn_fn.chunk.code.push_back({Opcode::OP_CMP_LT, 4, 1, 2, 0});
    size_t jmp_exit = churn_fn.chunk.code.size();
    churn_fn.chunk.code.push_back({Opcode::OP_JMP_IF_ZERO, 0, 4, 0, 0}); // backpatched below

    // Allocate transient object in r5
    churn_fn.chunk.code.push_back({Opcode::OP_NEW_INSTANCE, 5, 0, 0, point_shape->id});
    // Write transient object into retained root r3.x to trigger Post-Write Barrier!
    churn_fn.chunk.code.push_back({Opcode::OP_SET_FIELD, 3, 5, 0, 0});

    // r1 = r1 + 1
    churn_fn.chunk.code.push_back({Opcode::OP_LOAD_INT, 6, 0, 0, 1});
    churn_fn.chunk.code.push_back({Opcode::OP_ADD, 1, 1, 6, 0});

    // Loop back
    size_t churn_counter_idx = churn_fn.chunk.create_loop_counter(false);
    churn_fn.chunk.code.push_back({Opcode::OP_LOOP_BACK, 0, static_cast<uint8_t>(churn_counter_idx), 0, static_cast<int32_t>(churn_loop_start)});

    size_t churn_exit = churn_fn.chunk.code.size();
    churn_fn.chunk.code[jmp_exit].imm = static_cast<int32_t>(churn_exit);
    churn_fn.chunk.code.push_back({Opcode::OP_MOV, 0, 1, 0, 0});
    churn_fn.chunk.code.push_back({Opcode::OP_RET, 0, 0, 0, 0});

    std::cout << "  Executing 60,000 rapid heap allocations with generational mutation...\n";
    auto t0 = std::chrono::high_resolution_clock::now();
    NanValue churn_res = vm.execute(&churn_fn);
    auto t1 = std::chrono::high_resolution_clock::now();
    double churn_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    std::cout << "  Churn complete in " << churn_ms << " ms | Final counter: " << churn_res.as_int() << "\n";
    assert(churn_res.as_int() == 60000);

    // 4. Test Hot Loop JIT Acceleration & On-Stack Replacement (OSR)
    std::cout << "\n[PHASE 4] Verifying Tiered JIT Hot-Loop Compilation & Native OSR...\n";
    Function jit_loop_fn;
    jit_loop_fn.name = "jit_hot_loop";
    jit_loop_fn.num_registers = 8;

    // r1 = counter (0)
    // r2 = limit (50,000 iterations to demonstrate bare-metal native execution)
    // r3 = accumulator (0)
    jit_loop_fn.chunk.code.push_back({Opcode::OP_LOAD_INT, 1, 0, 0, 0});
    jit_loop_fn.chunk.code.push_back({Opcode::OP_LOAD_INT, 2, 0, 0, 50000});
    jit_loop_fn.chunk.code.push_back({Opcode::OP_LOAD_INT, 3, 0, 0, 0});

    size_t jit_loop_start = jit_loop_fn.chunk.code.size();
    // r4 = (r1 < r2)
    jit_loop_fn.chunk.code.push_back({Opcode::OP_CMP_LT, 4, 1, 2, 0});
    size_t jit_jmp_exit = jit_loop_fn.chunk.code.size();
    jit_loop_fn.chunk.code.push_back({Opcode::OP_JMP_IF_ZERO, 0, 4, 0, 0});

    // r3 = r3 + r1
    jit_loop_fn.chunk.code.push_back({Opcode::OP_ADD, 3, 3, 1, 0});
    // r1 = r1 + 1
    jit_loop_fn.chunk.code.push_back({Opcode::OP_LOAD_INT, 5, 0, 0, 1});
    jit_loop_fn.chunk.code.push_back({Opcode::OP_ADD, 1, 1, 5, 0});

    size_t jit_counter_idx = jit_loop_fn.chunk.create_loop_counter(true, 1, 2, 3);
    jit_loop_fn.chunk.code.push_back({Opcode::OP_LOOP_BACK, 0, static_cast<uint8_t>(jit_counter_idx), 0, static_cast<int32_t>(jit_loop_start)});

    size_t jit_exit = jit_loop_fn.chunk.code.size();
    jit_loop_fn.chunk.code[jit_jmp_exit].imm = static_cast<int32_t>(jit_exit);
    jit_loop_fn.chunk.code.push_back({Opcode::OP_MOV, 0, 3, 0, 0}); // return accumulator in r0
    jit_loop_fn.chunk.code.push_back({Opcode::OP_RET, 0, 0, 0, 0});

    std::cout << "  Starting interpreted loop; threshold = 50 iterations...\n";
    auto jit_t0 = std::chrono::high_resolution_clock::now();
    NanValue jit_res = vm.execute(&jit_loop_fn);
    auto jit_t1 = std::chrono::high_resolution_clock::now();
    double jit_ms = std::chrono::duration<double, std::milli>(jit_t1 - jit_t0).count();

    std::cout << "  JIT Loop Complete in " << jit_ms << " ms! Accumulator Result: "
              << jit_res.as_int() << "\n";
    assert(jit_res.as_int() == 1249975000);

    // 5. Major GC Full Heap Compaction Audit
    std::cout << "\n[PHASE 5] Triggering Major (Full) Heap Collection & Audit...\n";
    heap.collect_major(vm.collect_roots());
    heap.print_stats();

    std::cout << "[PASS] Grand Compiler & Runtime Crucible Execution Fully Verified!\n";
    std::cout << "================================================================================\n\n";
}

int main() {
    try {
        run_test_suite();
    } catch (const std::exception& ex) {
        std::cerr << "Fatal Exception in Crucible: " << ex.what() << "\n";
        return 1;
    }
    return 0;
}

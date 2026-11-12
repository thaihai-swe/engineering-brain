#include <iostream>
#include <vector>
#include <chrono>
#include <cmath>
#include <cstring>
#include <cstdint>
#include <cassert>
#include <iomanip>
#include <variant>
#include <string>
#include <memory>
#include <functional>
#include <sstream>

// ============================================================================
// SILICON-TO-AI SYSTEMS ENGINEERING CURRICULUM: PILLAR 13 (DAY 81)
// BYTECODE VIRTUAL MACHINES: STACK VS REGISTER ARCHITECTURES & DISPATCH OPT
// Modern C++20 Production Reference Implementation
// ============================================================================

namespace vm {

// ============================================================================
// PART 1: 64-BIT IEEE-754 NAN-BOXED VALUE CONTAINER
// ============================================================================

/*
 * IEEE-754 Double Precision Layout:
 * [ Sign: 1 bit ][ Exponent: 11 bits ][ Mantissa: 52 bits ]
 * 
 * If Exponent == 0x7FF and Mantissa != 0, the value is a NaN (Not-a-Number).
 * If bit 51 is 1, it is a Quiet NaN (QNaN).
 * 
 * Nan-Boxing Tagging Scheme:
 * We designate bit 63 (Sign) = 1, Exponent = 0x7FF (bits 62..52 = 11111111111),
 * and bit 51 (Quiet bit) = 1.
 * 
 * Top 13 bits are strictly 1111 1111 1111 1 (0x1FFF).
 * Bits 50..48 (3 bits) encode the Type Tag (0..7).
 * Bits 47..0 (48 bits) encode the 48-bit Virtual Address Payload or 32-bit int.
 *
 * Any valid double (including Inf and subnormals) is stored natively.
 * If a double is a NaN, it is normalized to Canonical Positive Quiet NaN
 * (0x7FF8000000000000ULL, Sign=0), ensuring it never collides with our tags.
 */

enum class Tag : uint16_t {
    CanonicalNaN = 0, // 0xFFF8 - Canonical Quiet NaN
    Pointer      = 1, // 0xFFF9 - 48-bit Heap Object Pointer
    Int32        = 2, // 0xFFFA - 32-bit Signed Integer
    Boolean      = 3, // 0xFFFB - 1-bit Boolean
    Nil          = 4, // 0xFFFC - Nil / Null
    Undefined    = 5  // 0xFFFD - Undefined
};

class Value {
private:
    uint64_t raw_;

    // Canonical Quiet NaN: Sign=0, Exp=0x7FF, Quiet=1 -> 0x7FF8000000000000ULL
    static constexpr uint64_t CANONICAL_QNAN = 0x7FF8000000000000ULL;
    // Base mask for tagged values: Sign=1, Exp=0x7FF, Quiet=1 -> top 13 bits are 1
    static constexpr uint64_t TAG_PREFIX     = 0xFFF8000000000000ULL;
    static constexpr uint64_t TAG_MASK       = 0xFFFF000000000000ULL;
    static constexpr uint64_t PAYLOAD_MASK   = 0x0000FFFFFFFFFFFFULL;

public:
    constexpr Value() noexcept : raw_(TAG_PREFIX | (static_cast<uint64_t>(Tag::Nil) << 48)) {}
    constexpr explicit Value(uint64_t raw) noexcept : raw_(raw) {}

    // Factory methods
    static inline Value from_double(double d) noexcept {
        if (std::isnan(d)) {
            return Value(CANONICAL_QNAN);
        }
        uint64_t bits;
        std::memcpy(&bits, &d, sizeof(bits));
        return Value(bits);
    }

    static inline Value from_int(int32_t val) noexcept {
        uint64_t payload = static_cast<uint32_t>(val);
        uint64_t tag = static_cast<uint64_t>(Tag::Int32) << 48;
        return Value(TAG_PREFIX | tag | payload);
    }

    static inline Value from_bool(bool b) noexcept {
        uint64_t tag = static_cast<uint64_t>(Tag::Boolean) << 48;
        return Value(TAG_PREFIX | tag | (b ? 1ULL : 0ULL));
    }

    static inline Value from_ptr(const void* ptr) noexcept {
        uint64_t addr = reinterpret_cast<uintptr_t>(ptr) & PAYLOAD_MASK;
        uint64_t tag = static_cast<uint64_t>(Tag::Pointer) << 48;
        return Value(TAG_PREFIX | tag | addr);
    }

    static inline Value nil() noexcept {
        return Value(TAG_PREFIX | (static_cast<uint64_t>(Tag::Nil) << 48));
    }

    static inline Value undefined() noexcept {
        return Value(TAG_PREFIX | (static_cast<uint64_t>(Tag::Undefined) << 48));
    }

    // Type query predicates
    [[nodiscard]] inline bool is_double() const noexcept {
        return (raw_ & TAG_PREFIX) != TAG_PREFIX;
    }

    [[nodiscard]] inline bool is_tagged() const noexcept {
        return (raw_ & TAG_PREFIX) == TAG_PREFIX;
    }

    [[nodiscard]] inline bool is_ptr() const noexcept {
        return (raw_ & TAG_MASK) == (TAG_PREFIX | (static_cast<uint64_t>(Tag::Pointer) << 48));
    }

    [[nodiscard]] inline bool is_int() const noexcept {
        return (raw_ & TAG_MASK) == (TAG_PREFIX | (static_cast<uint64_t>(Tag::Int32) << 48));
    }

    [[nodiscard]] inline bool is_bool() const noexcept {
        return (raw_ & TAG_MASK) == (TAG_PREFIX | (static_cast<uint64_t>(Tag::Boolean) << 48));
    }

    [[nodiscard]] inline bool is_nil() const noexcept {
        return (raw_ & TAG_MASK) == (TAG_PREFIX | (static_cast<uint64_t>(Tag::Nil) << 48));
    }

    [[nodiscard]] inline bool is_undefined() const noexcept {
        return (raw_ & TAG_MASK) == (TAG_PREFIX | (static_cast<uint64_t>(Tag::Undefined) << 48));
    }

    [[nodiscard]] inline bool is_number() const noexcept {
        return is_double() || is_int();
    }

    // Value extractors
    [[nodiscard]] inline double as_double() const noexcept {
        assert(is_double());
        double d;
        std::memcpy(&d, &raw_, sizeof(d));
        return d;
    }

    [[nodiscard]] inline int32_t as_int() const noexcept {
        assert(is_int());
        return static_cast<int32_t>(raw_ & 0xFFFFFFFFULL);
    }

    [[nodiscard]] inline bool as_bool() const noexcept {
        assert(is_bool());
        return (raw_ & 1ULL) != 0;
    }

    [[nodiscard]] inline void* as_ptr() const noexcept {
        assert(is_ptr());
        return reinterpret_cast<void*>(raw_ & PAYLOAD_MASK);
    }

    [[nodiscard]] inline double to_number() const noexcept {
        if (is_int()) return static_cast<double>(as_int());
        if (is_double()) return as_double();
        return 0.0;
    }

    [[nodiscard]] inline uint64_t raw_bits() const noexcept {
        return raw_;
    }

    // Mathematical and relational operators
    [[nodiscard]] inline Value add(const Value& other) const noexcept {
        if (is_int() && other.is_int()) {
            int64_t res = static_cast<int64_t>(as_int()) + static_cast<int64_t>(other.as_int());
            if (res >= INT32_MIN && res <= INT32_MAX) {
                return Value::from_int(static_cast<int32_t>(res));
            }
            return Value::from_double(static_cast<double>(res));
        }
        return Value::from_double(to_number() + other.to_number());
    }

    [[nodiscard]] inline Value sub(const Value& other) const noexcept {
        if (is_int() && other.is_int()) {
            int64_t res = static_cast<int64_t>(as_int()) - static_cast<int64_t>(other.as_int());
            if (res >= INT32_MIN && res <= INT32_MAX) {
                return Value::from_int(static_cast<int32_t>(res));
            }
            return Value::from_double(static_cast<double>(res));
        }
        return Value::from_double(to_number() - other.to_number());
    }

    [[nodiscard]] inline Value mul(const Value& other) const noexcept {
        if (is_int() && other.is_int()) {
            int64_t res = static_cast<int64_t>(as_int()) * static_cast<int64_t>(other.as_int());
            if (res >= INT32_MIN && res <= INT32_MAX) {
                return Value::from_int(static_cast<int32_t>(res));
            }
            return Value::from_double(static_cast<double>(res));
        }
        return Value::from_double(to_number() * other.to_number());
    }

    [[nodiscard]] inline Value div(const Value& other) const noexcept {
        double denom = other.to_number();
        if (denom == 0.0) {
            return Value::from_double(std::numeric_limits<double>::infinity());
        }
        return Value::from_double(to_number() / denom);
    }

    [[nodiscard]] inline Value less_than(const Value& other) const noexcept {
        if (is_int() && other.is_int()) {
            return Value::from_bool(as_int() < other.as_int());
        }
        return Value::from_bool(to_number() < other.to_number());
    }

    [[nodiscard]] inline Value equals(const Value& other) const noexcept {
        if (raw_ == other.raw_) return Value::from_bool(true);
        if (is_number() && other.is_number()) {
            return Value::from_bool(to_number() == other.to_number());
        }
        return Value::from_bool(false);
    }

    [[nodiscard]] std::string to_string() const {
        if (is_int()) return std::to_string(as_int());
        if (is_double()) {
            std::ostringstream ss;
            ss << as_double();
            return ss.str();
        }
        if (is_bool()) return as_bool() ? "true" : "false";
        if (is_nil()) return "nil";
        if (is_undefined()) return "undefined";
        if (is_ptr()) {
            std::ostringstream ss;
            ss << "ptr(0x" << std::hex << (raw_ & PAYLOAD_MASK) << ")";
            return ss.str();
        }
        return "unknown";
    }
};

// ============================================================================
// PART 2: HEAP OBJECT MODEL (POINTER TAGGING DEMONSTRATION)
// ============================================================================

struct HeapString {
    std::string data;
    explicit HeapString(std::string str) : data(std::move(str)) {}
};

// ============================================================================
// PART 3: STACK VIRTUAL MACHINE SPECIFICATION
// ============================================================================

enum StackOpCode : uint8_t {
    SOP_NOP = 0,
    SOP_CONST,        // imm: index into constant pool -> push const
    SOP_LOAD_LOCAL,   // imm: index of local variable -> push local[imm]
    SOP_STORE_LOCAL,  // imm: index of local variable -> pop into local[imm]
    SOP_ADD,          // pop b, pop a -> push a + b
    SOP_SUB,          // pop b, pop a -> push a - b
    SOP_MUL,          // pop b, pop a -> push a * b
    SOP_DIV,          // pop b, pop a -> push a / b
    SOP_LT,           // pop b, pop a -> push (a < b)
    SOP_EQ,           // pop b, pop a -> push (a == b)
    SOP_JUMP,         // imm: relative offset to jump
    SOP_JUMP_IF_ZERO, // pop cond -> if (!cond) jump imm
    SOP_CALL,         // imm: target function address
    SOP_RET,          // return from call frame
    SOP_HALT          // stop VM execution
};

struct StackInstruction {
    uint8_t op;
    int32_t imm;
};

class StackVM {
private:
    static constexpr size_t EVAL_STACK_CAPACITY = 1024;
    static constexpr size_t CALL_STACK_CAPACITY = 256;

    struct CallFrame {
        size_t return_ip;
        size_t locals_base;
    };

public:
    // ------------------------------------------------------------------------
    // Switch Dispatch Implementation
    // ------------------------------------------------------------------------
    static Value run_switch(const std::vector<StackInstruction>& code,
                            const std::vector<Value>& const_pool,
                            std::vector<Value>& locals,
                            uint64_t& out_dispatches) {
        Value eval_stack[EVAL_STACK_CAPACITY];
        CallFrame call_stack[CALL_STACK_CAPACITY];
        size_t sp = 0;
        size_t csp = 0;
        size_t ip = 0;
        const size_t code_size = code.size();
        uint64_t dispatches = 0;

        while (ip < code_size) {
            dispatches++;
            const StackInstruction inst = code[ip++];

            switch (inst.op) {
                case SOP_NOP:
                    break;

                case SOP_CONST:
                    eval_stack[sp++] = const_pool[inst.imm];
                    break;

                case SOP_LOAD_LOCAL:
                    eval_stack[sp++] = locals[inst.imm];
                    break;

                case SOP_STORE_LOCAL:
                    locals[inst.imm] = eval_stack[--sp];
                    break;

                case SOP_ADD: {
                    Value b = eval_stack[--sp];
                    Value a = eval_stack[--sp];
                    eval_stack[sp++] = a.add(b);
                    break;
                }

                case SOP_SUB: {
                    Value b = eval_stack[--sp];
                    Value a = eval_stack[--sp];
                    eval_stack[sp++] = a.sub(b);
                    break;
                }

                case SOP_MUL: {
                    Value b = eval_stack[--sp];
                    Value a = eval_stack[--sp];
                    eval_stack[sp++] = a.mul(b);
                    break;
                }

                case SOP_DIV: {
                    Value b = eval_stack[--sp];
                    Value a = eval_stack[--sp];
                    eval_stack[sp++] = a.div(b);
                    break;
                }

                case SOP_LT: {
                    Value b = eval_stack[--sp];
                    Value a = eval_stack[--sp];
                    eval_stack[sp++] = a.less_than(b);
                    break;
                }

                case SOP_EQ: {
                    Value b = eval_stack[--sp];
                    Value a = eval_stack[--sp];
                    eval_stack[sp++] = a.equals(b);
                    break;
                }

                case SOP_JUMP:
                    ip = static_cast<size_t>(static_cast<int64_t>(ip) + inst.imm);
                    break;

                case SOP_JUMP_IF_ZERO: {
                    Value cond = eval_stack[--sp];
                    bool falsy = (cond.is_bool() && !cond.as_bool()) ||
                                 (cond.is_int() && cond.as_int() == 0) ||
                                 (cond.is_nil());
                    if (falsy) {
                        ip = static_cast<size_t>(static_cast<int64_t>(ip) + inst.imm);
                    }
                    break;
                }

                case SOP_CALL:
                    call_stack[csp++] = { ip, 0 };
                    ip = static_cast<size_t>(inst.imm);
                    break;

                case SOP_RET:
                    if (csp == 0) {
                        out_dispatches = dispatches;
                        return (sp > 0) ? eval_stack[--sp] : Value::nil();
                    }
                    ip = call_stack[--csp].return_ip;
                    break;

                case SOP_HALT:
                    out_dispatches = dispatches;
                    return (sp > 0) ? eval_stack[--sp] : Value::nil();

                default:
                    assert(false && "Invalid Stack OpCode");
            }
        }

        out_dispatches = dispatches;
        return (sp > 0) ? eval_stack[--sp] : Value::nil();
    }

    // ------------------------------------------------------------------------
    // Direct Threaded Code Dispatch (Computed Goto)
    // ------------------------------------------------------------------------
    static Value run_threaded(const std::vector<StackInstruction>& code,
                             const std::vector<Value>& const_pool,
                             std::vector<Value>& locals,
                             uint64_t& out_dispatches) {
        Value eval_stack[EVAL_STACK_CAPACITY];
        CallFrame call_stack[CALL_STACK_CAPACITY];
        size_t sp = 0;
        size_t csp = 0;
        size_t ip = 0;
        uint64_t dispatches = 0;

        // GCC / Clang Computed Goto Dispatch Table
        static const void* const dispatch_table[] = {
            &&do_SOP_NOP,
            &&do_SOP_CONST,
            &&do_SOP_LOAD_LOCAL,
            &&do_SOP_STORE_LOCAL,
            &&do_SOP_ADD,
            &&do_SOP_SUB,
            &&do_SOP_MUL,
            &&do_SOP_DIV,
            &&do_SOP_LT,
            &&do_SOP_EQ,
            &&do_SOP_JUMP,
            &&do_SOP_JUMP_IF_ZERO,
            &&do_SOP_CALL,
            &&do_SOP_RET,
            &&do_SOP_HALT
        };

        #define STACK_DISPATCH() do { \
            dispatches++; \
            const StackInstruction& cur_inst = code[ip++]; \
            goto *dispatch_table[cur_inst.op]; \
        } while(0)

        // Prime the execution pipeline
        STACK_DISPATCH();

    do_SOP_NOP: {
        STACK_DISPATCH();
    }

    do_SOP_CONST: {
        const StackInstruction& inst = code[ip - 1];
        eval_stack[sp++] = const_pool[inst.imm];
        STACK_DISPATCH();
    }

    do_SOP_LOAD_LOCAL: {
        const StackInstruction& inst = code[ip - 1];
        eval_stack[sp++] = locals[inst.imm];
        STACK_DISPATCH();
    }

    do_SOP_STORE_LOCAL: {
        const StackInstruction& inst = code[ip - 1];
        locals[inst.imm] = eval_stack[--sp];
        STACK_DISPATCH();
    }

    do_SOP_ADD: {
        Value b = eval_stack[--sp];
        Value a = eval_stack[--sp];
        eval_stack[sp++] = a.add(b);
        STACK_DISPATCH();
    }

    do_SOP_SUB: {
        Value b = eval_stack[--sp];
        Value a = eval_stack[--sp];
        eval_stack[sp++] = a.sub(b);
        STACK_DISPATCH();
    }

    do_SOP_MUL: {
        Value b = eval_stack[--sp];
        Value a = eval_stack[--sp];
        eval_stack[sp++] = a.mul(b);
        STACK_DISPATCH();
    }

    do_SOP_DIV: {
        Value b = eval_stack[--sp];
        Value a = eval_stack[--sp];
        eval_stack[sp++] = a.div(b);
        STACK_DISPATCH();
    }

    do_SOP_LT: {
        Value b = eval_stack[--sp];
        Value a = eval_stack[--sp];
        eval_stack[sp++] = a.less_than(b);
        STACK_DISPATCH();
    }

    do_SOP_EQ: {
        Value b = eval_stack[--sp];
        Value a = eval_stack[--sp];
        eval_stack[sp++] = a.equals(b);
        STACK_DISPATCH();
    }

    do_SOP_JUMP: {
        const StackInstruction& inst = code[ip - 1];
        ip = static_cast<size_t>(static_cast<int64_t>(ip) + inst.imm);
        STACK_DISPATCH();
    }

    do_SOP_JUMP_IF_ZERO: {
        const StackInstruction& inst = code[ip - 1];
        Value cond = eval_stack[--sp];
        bool falsy = (cond.is_bool() && !cond.as_bool()) ||
                     (cond.is_int() && cond.as_int() == 0) ||
                     (cond.is_nil());
        if (falsy) {
            ip = static_cast<size_t>(static_cast<int64_t>(ip) + inst.imm);
        }
        STACK_DISPATCH();
    }

    do_SOP_CALL: {
        const StackInstruction& inst = code[ip - 1];
        call_stack[csp++] = { ip, 0 };
        ip = static_cast<size_t>(inst.imm);
        STACK_DISPATCH();
    }

    do_SOP_RET: {
        if (csp == 0) {
            out_dispatches = dispatches;
            return (sp > 0) ? eval_stack[--sp] : Value::nil();
        }
        ip = call_stack[--csp].return_ip;
        STACK_DISPATCH();
    }

    do_SOP_HALT: {
        out_dispatches = dispatches;
        return (sp > 0) ? eval_stack[--sp] : Value::nil();
    }

        #undef STACK_DISPATCH
    }
};

// ============================================================================
// PART 4: REGISTER VIRTUAL MACHINE SPECIFICATION (3-ADDRESS ARCHITECTURE)
// ============================================================================

enum RegOpCode : uint8_t {
    ROP_NOP = 0,
    ROP_CONST,        // r[dst] = const_pool[imm]
    ROP_MOVE,         // r[dst] = r[src1]
    ROP_ADD,          // r[dst] = r[src1] + r[src2]
    ROP_SUB,          // r[dst] = r[src1] - r[src2]
    ROP_MUL,          // r[dst] = r[src1] * r[src2]
    ROP_DIV,          // r[dst] = r[src1] / r[src2]
    ROP_LT,           // r[dst] = r[src1] < r[src2]
    ROP_EQ,           // r[dst] = r[src1] == r[src2]
    ROP_JUMP,         // relative jump imm
    ROP_JUMP_IF_ZERO, // if (!r[src1]) relative jump imm
    ROP_CALL,         // call imm
    ROP_RET,          // return r[src1]
    ROP_HALT          // halt VM
};

struct RegInstruction {
    uint8_t op;
    uint8_t dst;
    uint8_t src1;
    uint8_t src2;
    int32_t imm;
};

class RegisterVM {
private:
    static constexpr size_t NUM_REGISTERS = 256;
    static constexpr size_t CALL_STACK_CAPACITY = 256;

    struct CallFrame {
        size_t return_ip;
        uint8_t return_dst;
    };

public:
    // ------------------------------------------------------------------------
    // Switch Dispatch Implementation
    // ------------------------------------------------------------------------
    static Value run_switch(const std::vector<RegInstruction>& code,
                            const std::vector<Value>& const_pool,
                            std::vector<Value>& regs,
                            uint64_t& out_dispatches) {
        CallFrame call_stack[CALL_STACK_CAPACITY];
        size_t csp = 0;
        size_t ip = 0;
        const size_t code_size = code.size();
        uint64_t dispatches = 0;

        while (ip < code_size) {
            dispatches++;
            const RegInstruction inst = code[ip++];

            switch (inst.op) {
                case ROP_NOP:
                    break;

                case ROP_CONST:
                    regs[inst.dst] = const_pool[inst.imm];
                    break;

                case ROP_MOVE:
                    regs[inst.dst] = regs[inst.src1];
                    break;

                case ROP_ADD:
                    regs[inst.dst] = regs[inst.src1].add(regs[inst.src2]);
                    break;

                case ROP_SUB:
                    regs[inst.dst] = regs[inst.src1].sub(regs[inst.src2]);
                    break;

                case ROP_MUL:
                    regs[inst.dst] = regs[inst.src1].mul(regs[inst.src2]);
                    break;

                case ROP_DIV:
                    regs[inst.dst] = regs[inst.src1].div(regs[inst.src2]);
                    break;

                case ROP_LT:
                    regs[inst.dst] = regs[inst.src1].less_than(regs[inst.src2]);
                    break;

                case ROP_EQ:
                    regs[inst.dst] = regs[inst.src1].equals(regs[inst.src2]);
                    break;

                case ROP_JUMP:
                    ip = static_cast<size_t>(static_cast<int64_t>(ip) + inst.imm);
                    break;

                case ROP_JUMP_IF_ZERO: {
                    const Value& cond = regs[inst.src1];
                    bool falsy = (cond.is_bool() && !cond.as_bool()) ||
                                 (cond.is_int() && cond.as_int() == 0) ||
                                 (cond.is_nil());
                    if (falsy) {
                        ip = static_cast<size_t>(static_cast<int64_t>(ip) + inst.imm);
                    }
                    break;
                }

                case ROP_CALL:
                    call_stack[csp++] = { ip, inst.dst };
                    ip = static_cast<size_t>(inst.imm);
                    break;

                case ROP_RET:
                    if (csp == 0) {
                        out_dispatches = dispatches;
                        return regs[inst.src1];
                    } else {
                        CallFrame frame = call_stack[--csp];
                        regs[frame.return_dst] = regs[inst.src1];
                        ip = frame.return_ip;
                    }
                    break;

                case ROP_HALT:
                    out_dispatches = dispatches;
                    return regs[inst.src1];

                default:
                    assert(false && "Invalid Register OpCode");
            }
        }

        out_dispatches = dispatches;
        return regs[0];
    }

    // ------------------------------------------------------------------------
    // Direct Threaded Code Dispatch (Computed Goto)
    // ------------------------------------------------------------------------
    static Value run_threaded(const std::vector<RegInstruction>& code,
                             const std::vector<Value>& const_pool,
                             std::vector<Value>& regs,
                             uint64_t& out_dispatches) {
        CallFrame call_stack[CALL_STACK_CAPACITY];
        size_t csp = 0;
        size_t ip = 0;
        uint64_t dispatches = 0;

        static const void* const dispatch_table[] = {
            &&do_ROP_NOP,
            &&do_ROP_CONST,
            &&do_ROP_MOVE,
            &&do_ROP_ADD,
            &&do_ROP_SUB,
            &&do_ROP_MUL,
            &&do_ROP_DIV,
            &&do_ROP_LT,
            &&do_ROP_EQ,
            &&do_ROP_JUMP,
            &&do_ROP_JUMP_IF_ZERO,
            &&do_ROP_CALL,
            &&do_ROP_RET,
            &&do_ROP_HALT
        };

        #define REG_DISPATCH() do { \
            dispatches++; \
            const RegInstruction& cur_inst = code[ip++]; \
            goto *dispatch_table[cur_inst.op]; \
        } while(0)

        // Prime the execution pipeline
        REG_DISPATCH();

    do_ROP_NOP: {
        REG_DISPATCH();
    }

    do_ROP_CONST: {
        const RegInstruction& inst = code[ip - 1];
        regs[inst.dst] = const_pool[inst.imm];
        REG_DISPATCH();
    }

    do_ROP_MOVE: {
        const RegInstruction& inst = code[ip - 1];
        regs[inst.dst] = regs[inst.src1];
        REG_DISPATCH();
    }

    do_ROP_ADD: {
        const RegInstruction& inst = code[ip - 1];
        regs[inst.dst] = regs[inst.src1].add(regs[inst.src2]);
        REG_DISPATCH();
    }

    do_ROP_SUB: {
        const RegInstruction& inst = code[ip - 1];
        regs[inst.dst] = regs[inst.src1].sub(regs[inst.src2]);
        REG_DISPATCH();
    }

    do_ROP_MUL: {
        const RegInstruction& inst = code[ip - 1];
        regs[inst.dst] = regs[inst.src1].mul(regs[inst.src2]);
        REG_DISPATCH();
    }

    do_ROP_DIV: {
        const RegInstruction& inst = code[ip - 1];
        regs[inst.dst] = regs[inst.src1].div(regs[inst.src2]);
        REG_DISPATCH();
    }

    do_ROP_LT: {
        const RegInstruction& inst = code[ip - 1];
        regs[inst.dst] = regs[inst.src1].less_than(regs[inst.src2]);
        REG_DISPATCH();
    }

    do_ROP_EQ: {
        const RegInstruction& inst = code[ip - 1];
        regs[inst.dst] = regs[inst.src1].equals(regs[inst.src2]);
        REG_DISPATCH();
    }

    do_ROP_JUMP: {
        const RegInstruction& inst = code[ip - 1];
        ip = static_cast<size_t>(static_cast<int64_t>(ip) + inst.imm);
        REG_DISPATCH();
    }

    do_ROP_JUMP_IF_ZERO: {
        const RegInstruction& inst = code[ip - 1];
        const Value& cond = regs[inst.src1];
        bool falsy = (cond.is_bool() && !cond.as_bool()) ||
                     (cond.is_int() && cond.as_int() == 0) ||
                     (cond.is_nil());
        if (falsy) {
            ip = static_cast<size_t>(static_cast<int64_t>(ip) + inst.imm);
        }
        REG_DISPATCH();
    }

    do_ROP_CALL: {
        const RegInstruction& inst = code[ip - 1];
        call_stack[csp++] = { ip, inst.dst };
        ip = static_cast<size_t>(inst.imm);
        REG_DISPATCH();
    }

    do_ROP_RET: {
        const RegInstruction& inst = code[ip - 1];
        if (csp == 0) {
            out_dispatches = dispatches;
            return regs[inst.src1];
        } else {
            CallFrame frame = call_stack[--csp];
            regs[frame.return_dst] = regs[inst.src1];
            ip = frame.return_ip;
            REG_DISPATCH();
        }
    }

    do_ROP_HALT: {
        const RegInstruction& inst = code[ip - 1];
        out_dispatches = dispatches;
        return regs[inst.src1];
    }

        #undef REG_DISPATCH
    }
};

// ============================================================================
// PART 5: BENCHMARK SUITE AND WORKLOAD GENERATORS
// ============================================================================

struct BenchmarkResult {
    std::string name;
    double elapsed_ms;
    uint64_t dispatches;
    double mips; // Million Instructions Per Second
    Value final_val;
};

// Workload 1: Tight Iterative Loop
// Computes:
//   acc = 0;
//   for (i = 0; i < N; i++) {
//       acc = acc + 1;
//   }
// Returns acc.
void build_tight_loop_stack(std::vector<StackInstruction>& code,
                            std::vector<Value>& const_pool,
                            int32_t iterations) {
    const_pool.clear();
    code.clear();

    const_pool.push_back(Value::from_int(0));          // const 0 -> 0
    const_pool.push_back(Value::from_int(iterations)); // const 1 -> N
    const_pool.push_back(Value::from_int(1));          // const 2 -> 1

    // locals: [0: acc, 1: i]
    // 0: acc = 0
    code.push_back({ SOP_CONST, 0 });
    code.push_back({ SOP_STORE_LOCAL, 0 });
    // 2: i = 0
    code.push_back({ SOP_CONST, 0 });
    code.push_back({ SOP_STORE_LOCAL, 1 });

    // Loop Header: (Index 4)
    // 4: eval_stack.push(i)
    code.push_back({ SOP_LOAD_LOCAL, 1 });
    // 5: eval_stack.push(N)
    code.push_back({ SOP_CONST, 1 });
    // 6: eval_stack.push(i < N)
    code.push_back({ SOP_LT, 0 });
    // 7: jump if zero to exit (offset +9 -> index 17)
    code.push_back({ SOP_JUMP_IF_ZERO, 9 });

    // Loop Body:
    // 8: acc = acc + 1
    code.push_back({ SOP_LOAD_LOCAL, 0 });
    code.push_back({ SOP_CONST, 2 });
    code.push_back({ SOP_ADD, 0 });
    code.push_back({ SOP_STORE_LOCAL, 0 });

    // 12: i = i + 1
    code.push_back({ SOP_LOAD_LOCAL, 1 });
    code.push_back({ SOP_CONST, 2 });
    code.push_back({ SOP_ADD, 0 });
    code.push_back({ SOP_STORE_LOCAL, 1 });

    // 16: unconditional jump back to Loop Header (offset -13 -> index 4)
    code.push_back({ SOP_JUMP, -13 });

    // Exit: (Index 17)
    // 17: push acc
    code.push_back({ SOP_LOAD_LOCAL, 0 });
    code.push_back({ SOP_HALT, 0 });
}

void build_tight_loop_register(std::vector<RegInstruction>& code,
                              std::vector<Value>& const_pool,
                              int32_t iterations) {
    const_pool.clear();
    code.clear();

    const_pool.push_back(Value::from_int(0));          // const 0 -> 0
    const_pool.push_back(Value::from_int(iterations)); // const 1 -> N
    const_pool.push_back(Value::from_int(1));          // const 2 -> 1

    // Registers:
    // r0: acc
    // r1: i
    // r2: limit (N)
    // r3: step (1)
    // r4: condition

    // 0: r0 = 0
    code.push_back({ ROP_CONST, 0, 0, 0, 0 });
    // 1: r1 = 0
    code.push_back({ ROP_CONST, 1, 0, 0, 0 });
    // 2: r2 = N
    code.push_back({ ROP_CONST, 2, 0, 0, 1 });
    // 3: r3 = 1
    code.push_back({ ROP_CONST, 3, 0, 0, 2 });

    // Loop Header: (Index 4)
    // 4: r4 = r1 < r2
    code.push_back({ ROP_LT, 4, 1, 2, 0 });
    // 5: jump if zero to exit (offset +3 -> index 9)
    code.push_back({ ROP_JUMP_IF_ZERO, 0, 4, 0, 3 });

    // Loop Body:
    // 6: r0 = r0 + r3 (acc = acc + 1)
    code.push_back({ ROP_ADD, 0, 0, 3, 0 });
    // 7: r1 = r1 + r3 (i = i + 1)
    code.push_back({ ROP_ADD, 1, 1, 3, 0 });

    // 8: jump back to Loop Header (offset -5 -> index 4)
    code.push_back({ ROP_JUMP, 0, 0, 0, -5 });

    // Exit: (Index 9)
    code.push_back({ ROP_HALT, 0, 0, 0, 0 });
}

// Workload 2: Iterative Fibonacci Benchmark
// Computes Fibonacci(N) iteratively:
//   a = 0; b = 1;
//   for (i = 0; i < N; i++) {
//       temp = a + b;
//       a = b;
//       b = temp;
//   }
//   return a;
void build_fibonacci_stack(std::vector<StackInstruction>& code,
                           std::vector<Value>& const_pool,
                           int32_t n) {
    const_pool.clear();
    code.clear();

    const_pool.push_back(Value::from_int(0)); // const 0 -> 0
    const_pool.push_back(Value::from_int(1)); // const 1 -> 1
    const_pool.push_back(Value::from_int(n)); // const 2 -> N

    // Locals: [0: a, 1: b, 2: temp, 3: i]
    // 0: a = 0
    code.push_back({ SOP_CONST, 0 });
    code.push_back({ SOP_STORE_LOCAL, 0 });
    // 2: b = 1
    code.push_back({ SOP_CONST, 1 });
    code.push_back({ SOP_STORE_LOCAL, 1 });
    // 4: i = 0
    code.push_back({ SOP_CONST, 0 });
    code.push_back({ SOP_STORE_LOCAL, 3 });

    // Loop Header: (Index 6)
    // 6: push i
    code.push_back({ SOP_LOAD_LOCAL, 3 });
    // 7: push N
    code.push_back({ SOP_CONST, 2 });
    // 8: i < N
    code.push_back({ SOP_LT, 0 });
    // 9: jump if zero to exit (offset +13 -> index 23)
    code.push_back({ SOP_JUMP_IF_ZERO, 13 });

    // Loop Body:
    // 10: temp = a + b
    code.push_back({ SOP_LOAD_LOCAL, 0 });
    code.push_back({ SOP_LOAD_LOCAL, 1 });
    code.push_back({ SOP_ADD, 0 });
    code.push_back({ SOP_STORE_LOCAL, 2 });

    // 14: a = b
    code.push_back({ SOP_LOAD_LOCAL, 1 });
    code.push_back({ SOP_STORE_LOCAL, 0 });

    // 16: b = temp
    code.push_back({ SOP_LOAD_LOCAL, 2 });
    code.push_back({ SOP_STORE_LOCAL, 1 });

    // 18: i = i + 1
    code.push_back({ SOP_LOAD_LOCAL, 3 });
    code.push_back({ SOP_CONST, 1 });
    code.push_back({ SOP_ADD, 0 });
    code.push_back({ SOP_STORE_LOCAL, 3 });

    // 22: jump back to Loop Header (offset -17 -> index 6)
    // Target 6, from after 22 (23): 6 - 23 = -17
    code.push_back({ SOP_JUMP, -17 });

    // Exit: (Index 23)
    // push a
    code.push_back({ SOP_LOAD_LOCAL, 0 });
    code.push_back({ SOP_HALT, 0 });
}

void build_fibonacci_register(std::vector<RegInstruction>& code,
                             std::vector<Value>& const_pool,
                             int32_t n) {
    const_pool.clear();
    code.clear();

    const_pool.push_back(Value::from_int(0)); // const 0 -> 0
    const_pool.push_back(Value::from_int(1)); // const 1 -> 1
    const_pool.push_back(Value::from_int(n)); // const 2 -> N

    // Registers:
    // r0: a (result)
    // r1: b
    // r2: temp
    // r3: i
    // r4: N
    // r5: 1 (step)
    // r6: condition

    // 0: r0 = 0 (a)
    code.push_back({ ROP_CONST, 0, 0, 0, 0 });
    // 1: r1 = 1 (b)
    code.push_back({ ROP_CONST, 1, 0, 0, 1 });
    // 2: r3 = 0 (i)
    code.push_back({ ROP_CONST, 3, 0, 0, 0 });
    // 3: r4 = N
    code.push_back({ ROP_CONST, 4, 0, 0, 2 });
    // 4: r5 = 1
    code.push_back({ ROP_CONST, 5, 0, 0, 1 });

    // Loop Header: (Index 5)
    // 5: r6 = r3 < r4 (i < N)
    code.push_back({ ROP_LT, 6, 3, 4, 0 });
    // 6: jump if zero to exit (offset +5 -> index 12)
    // Target 12, from after 6 (7): 12 - 7 = 5
    code.push_back({ ROP_JUMP_IF_ZERO, 0, 6, 0, 5 });

    // Loop Body:
    // 7: r2 = r0 + r1 (temp = a + b)
    code.push_back({ ROP_ADD, 2, 0, 1, 0 });
    // 8: r0 = r1 (a = b)
    code.push_back({ ROP_MOVE, 0, 1, 0, 0 });
    // 9: r1 = r2 (b = temp)
    code.push_back({ ROP_MOVE, 1, 2, 0, 0 });
    // 10: r3 = r3 + r5 (i = i + 1)
    code.push_back({ ROP_ADD, 3, 3, 5, 0 });

    // 11: jump back to Loop Header (offset -7 -> index 5)
    // Target 5, from after 11 (12): 5 - 12 = -7
    code.push_back({ ROP_JUMP, 0, 0, 0, -7 });

    // Exit: (Index 12)
    code.push_back({ ROP_HALT, 0, 0, 0, 0 });
}

} // namespace vm

// ============================================================================
// PART 6: VERIFICATION AND BENCHMARK EXECUTION HARNESS
// ============================================================================

void run_nanboxing_unit_tests() {
    std::cout << "[+] Running Nan-Boxing Unit Verification Tests...\n";

    // 1. Double verification
    vm::Value v_double = vm::Value::from_double(3.141592653589793);
    assert(v_double.is_double());
    assert(!v_double.is_int());
    assert(!v_double.is_bool());
    assert(!v_double.is_ptr());
    assert(std::abs(v_double.as_double() - 3.141592653589793) < 1e-12);

    // 2. Canonical NaN verification
    vm::Value v_nan = vm::Value::from_double(std::numeric_limits<double>::quiet_NaN());
    assert(v_nan.is_double()); // canonical quiet NaN is treated as a double
    assert(!v_nan.is_ptr());

    // 3. Integer verification
    vm::Value v_int = vm::Value::from_int(-424242);
    assert(v_int.is_int());
    assert(!v_int.is_double());
    assert(v_int.as_int() == -424242);

    // 4. Boolean verification
    vm::Value v_true = vm::Value::from_bool(true);
    vm::Value v_false = vm::Value::from_bool(false);
    assert(v_true.is_bool() && v_true.as_bool() == true);
    assert(v_false.is_bool() && v_false.as_bool() == false);

    // 5. Pointer verification (48-bit address)
    auto dummy_obj = std::make_unique<vm::HeapString>("Pillar13_Runtime");
    void* raw_addr = static_cast<void*>(dummy_obj.get());
    vm::Value v_ptr = vm::Value::from_ptr(raw_addr);
    assert(v_ptr.is_ptr());
    assert(!v_ptr.is_double());
    assert(!v_ptr.is_int());
    assert(v_ptr.as_ptr() == raw_addr);
    auto* recovered = static_cast<vm::HeapString*>(v_ptr.as_ptr());
    assert(recovered->data == "Pillar13_Runtime");

    // 6. Nil and Undefined
    vm::Value v_nil = vm::Value::nil();
    vm::Value v_undef = vm::Value::undefined();
    assert(v_nil.is_nil());
    assert(v_undef.is_undefined());

    // 7. Arithmetic operations
    vm::Value sum = v_int.add(vm::Value::from_int(42));
    assert(sum.is_int() && sum.as_int() == -424200);

    vm::Value mix_sum = v_int.add(vm::Value::from_double(0.5));
    assert(mix_sum.is_double() && std::abs(mix_sum.as_double() - (-424241.5)) < 1e-6);

    std::cout << "    -> All Nan-Boxing Tagging Invariants Verified Successfully (100% Pass)!\n";
}

void run_memory_footprint_analysis() {
    std::cout << "\n===============================================================================\n";
    std::cout << "         MEMORY FOOTPRINT & CACHE PRESSURE: NAN-BOXING VS STD::VARIANT        \n";
    std::cout << "===============================================================================\n";

    using VariantValue = std::variant<double, int64_t, void*, bool>;

    size_t nanbox_size = sizeof(vm::Value);
    size_t variant_size = sizeof(VariantValue);

    std::cout << "  sizeof(vm::Value [Nan-Boxed 64-bit]): " << nanbox_size << " bytes\n";
    std::cout << "  sizeof(std::variant<double, int64_t, void*, bool>): " << variant_size << " bytes\n";
    std::cout << "  Memory Reduction Factor: " << std::fixed << std::setprecision(2)
              << (static_cast<double>(variant_size) / nanbox_size) << "x smaller per value slot\n";

    constexpr size_t NUM_ELEMENTS = 10'000'000;
    std::cout << "  Allocating 10,000,000 values in RAM:\n";
    std::cout << "    - Nan-Boxed Array Footprint: " << (NUM_ELEMENTS * nanbox_size) / (1024 * 1024) << " MB\n";
    std::cout << "    - Variant Array Footprint:   " << (NUM_ELEMENTS * variant_size) / (1024 * 1024) << " MB\n";
    std::cout << "  L3 Cache Residency Gain: Nan-boxing fits 2x to 3x more values in cache lines!\n";
}

int main() {
    std::cout << "===============================================================================\n";
    std::cout << "  DAY 81: BYTECODE VIRTUAL MACHINES & DISPATCH BENCHMARK CRUCIBLE (C++20)      \n";
    std::cout << "===============================================================================\n\n";

    // 1. Run Unit Tests
    run_nanboxing_unit_tests();

    // 2. Memory Footprint Analysis
    run_memory_footprint_analysis();

    // 3. Execution Engine Throughput Benchmarks
    constexpr int32_t LOOP_COUNT = 10'000'000;
    std::cout << "\n===============================================================================\n";
    std::cout << "      EXECUTION DISPATCH BENCHMARK: " << LOOP_COUNT << " TIGHT LOOP ITERATIONS\n";
    std::cout << "===============================================================================\n";

    // Build Stack VM Bytecode
    std::vector<vm::StackInstruction> stack_code;
    std::vector<vm::Value> stack_consts;
    vm::build_tight_loop_stack(stack_code, stack_consts, LOOP_COUNT);

    // Build Register VM Bytecode
    std::vector<vm::RegInstruction> reg_code;
    std::vector<vm::Value> reg_consts;
    vm::build_tight_loop_register(reg_code, reg_consts, LOOP_COUNT);

    std::cout << "  Stack VM Instructions compiled:    " << stack_code.size() << " instructions\n";
    std::cout << "  Register VM Instructions compiled: " << reg_code.size() << " instructions\n";
    std::cout << "  Instruction Ratio (Stack / Reg):   " << std::fixed << std::setprecision(2)
              << static_cast<double>(stack_code.size()) / reg_code.size() << "x\n\n";

    std::vector<vm::BenchmarkResult> results;

    // Benchmark 1: Stack VM (Switch Dispatch)
    {
        std::vector<vm::Value> locals(16);
        uint64_t dispatches = 0;
        auto t0 = std::chrono::high_resolution_clock::now();
        vm::Value res = vm::StackVM::run_switch(stack_code, stack_consts, locals, dispatches);
        auto t1 = std::chrono::high_resolution_clock::now();
        double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
        double mips = (static_cast<double>(dispatches) / (ms / 1000.0)) / 1e6;
        results.push_back({ "Stack VM (Switch Dispatch)", ms, dispatches, mips, res });
    }

    // Benchmark 2: Stack VM (Direct Threaded Computed Goto)
    {
        std::vector<vm::Value> locals(16);
        uint64_t dispatches = 0;
        auto t0 = std::chrono::high_resolution_clock::now();
        vm::Value res = vm::StackVM::run_threaded(stack_code, stack_consts, locals, dispatches);
        auto t1 = std::chrono::high_resolution_clock::now();
        double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
        double mips = (static_cast<double>(dispatches) / (ms / 1000.0)) / 1e6;
        results.push_back({ "Stack VM (Direct Threaded Goto)", ms, dispatches, mips, res });
    }

    // Benchmark 3: Register VM (Switch Dispatch)
    {
        std::vector<vm::Value> regs(256);
        uint64_t dispatches = 0;
        auto t0 = std::chrono::high_resolution_clock::now();
        vm::Value res = vm::RegisterVM::run_switch(reg_code, reg_consts, regs, dispatches);
        auto t1 = std::chrono::high_resolution_clock::now();
        double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
        double mips = (static_cast<double>(dispatches) / (ms / 1000.0)) / 1e6;
        results.push_back({ "Register VM (Switch Dispatch)", ms, dispatches, mips, res });
    }

    // Benchmark 4: Register VM (Direct Threaded Computed Goto)
    {
        std::vector<vm::Value> regs(256);
        uint64_t dispatches = 0;
        auto t0 = std::chrono::high_resolution_clock::now();
        vm::Value res = vm::RegisterVM::run_threaded(reg_code, reg_consts, regs, dispatches);
        auto t1 = std::chrono::high_resolution_clock::now();
        double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
        double mips = (static_cast<double>(dispatches) / (ms / 1000.0)) / 1e6;
        results.push_back({ "Register VM (Direct Threaded Goto)", ms, dispatches, mips, res });
    }

    // Print Results Table
    std::cout << "+---------------------------------+------------+----------------+--------------+---------------+\n";
    std::cout << "| Engine Architecture & Dispatch  | Time (ms)  | Dispatches     | Throughput   | Final Result  |\n";
    std::cout << "+---------------------------------+------------+----------------+--------------+---------------+\n";
    for (const auto& r : results) {
        std::cout << "| " << std::left << std::setw(31) << r.name
                  << " | " << std::right << std::setw(10) << std::fixed << std::setprecision(2) << r.elapsed_ms
                  << " | " << std::setw(14) << r.dispatches
                  << " | " << std::setw(8) << std::fixed << std::setprecision(1) << r.mips << " MIPS"
                  << " | " << std::setw(13) << r.final_val.to_string() << " |\n";
    }
    std::cout << "+---------------------------------+------------+----------------+--------------+---------------+\n\n";

    // Performance comparison metrics
    double stack_switch_ms = results[0].elapsed_ms;
    double stack_thread_ms = results[1].elapsed_ms;
    double reg_switch_ms   = results[2].elapsed_ms;
    double reg_thread_ms   = results[3].elapsed_ms;

    std::cout << "Key Architectural Findings:\n";
    std::cout << "  1. Direct Threaded Code vs Switch Dispatch (Stack VM):\n";
    std::cout << "     Speedup: " << std::fixed << std::setprecision(2) << (stack_switch_ms / stack_thread_ms) << "x\n";
    std::cout << "  2. Direct Threaded Code vs Switch Dispatch (Register VM):\n";
    std::cout << "     Speedup: " << std::fixed << std::setprecision(2) << (reg_switch_ms / reg_thread_ms) << "x\n";
    std::cout << "  3. Register VM vs Stack VM (Direct Threaded):\n";
    std::cout << "     Total Execution Speedup: " << std::fixed << std::setprecision(2) << (stack_thread_ms / reg_thread_ms) << "x\n";
    std::cout << "     Dispatch Reduction:      " << std::fixed << std::setprecision(2)
              << (static_cast<double>(results[1].dispatches) / results[3].dispatches) << "x fewer dispatch events\n";

    // 4. Fibonacci Algorithm Benchmark
    constexpr int32_t FIB_N = 45;
    std::cout << "===============================================================================\n";
    std::cout << "      ALGORITHM BENCHMARK: ITERATIVE FIBONACCI(" << FIB_N << ")\n";
    std::cout << "===============================================================================\n";

    std::vector<vm::StackInstruction> fib_stack_code;
    std::vector<vm::Value> fib_stack_consts;
    vm::build_fibonacci_stack(fib_stack_code, fib_stack_consts, FIB_N);

    std::vector<vm::RegInstruction> fib_reg_code;
    std::vector<vm::Value> fib_reg_consts;
    vm::build_fibonacci_register(fib_reg_code, fib_reg_consts, FIB_N);

    std::vector<vm::Value> fib_stack_locals(16);
    uint64_t fib_stack_disp = 0;
    vm::Value fib_stack_res = vm::StackVM::run_threaded(fib_stack_code, fib_stack_consts, fib_stack_locals, fib_stack_disp);

    std::vector<vm::Value> fib_reg_regs(256);
    uint64_t fib_reg_disp = 0;
    vm::Value fib_reg_res = vm::RegisterVM::run_threaded(fib_reg_code, fib_reg_consts, fib_reg_regs, fib_reg_disp);

    std::cout << "  Stack VM Fibonacci(" << FIB_N << ") Result:    " << fib_stack_res.to_string()
              << " (" << fib_stack_disp << " dispatches)\n";
    std::cout << "  Register VM Fibonacci(" << FIB_N << ") Result: " << fib_reg_res.to_string()
              << " (" << fib_reg_disp << " dispatches)\n";
    assert(fib_stack_res.as_int() == fib_reg_res.as_int());
    std::cout << "  [✓] Mathematical Equivalence Confirmed: fib(" << FIB_N << ") = " << fib_stack_res.to_string() << "\n\n";

    std::cout << "[✓] Virtual Machine Architecture & Dispatch Benchmark Completed Successfully!\n";
    return 0;
}

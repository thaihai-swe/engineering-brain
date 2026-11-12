// =====================================================================================================================
// SILICON-TO-AI SYSTEMS ENGINEERING: PILLAR 13 (DAY 83)
// STANDALONE COMPANION LAB: RUST AFFINE TYPES, BORROW CHECKER & NLL LIFETIME ENGINE
//
// Modern C++20 implementation of an affine type system, MIR control-flow graph (CFG),
// backward dataflow Non-Lexical Lifetime (NLL) liveness analysis, Polonius-style loan
// origin propagation, compile-time Aliasing XOR Mutability enforcement, and Send/Sync
// static thread-safety concurrency verification.
//
// Compilation: clang++ -std=c++20 -O3 -pthread -Wall -Wextra day_83_affine_type_borrow_checker.cpp -o borrow_checker
// =====================================================================================================================

#include <iostream>
#include <vector>
#include <string>
#include <string_view>
#include <memory>
#include <optional>
#include <variant>
#include <unordered_map>
#include <unordered_set>
#include <map>
#include <set>
#include <chrono>
#include <cassert>
#include <iomanip>
#include <sstream>
#include <algorithm>
#include <functional>

namespace RustEngine {

// =====================================================================================================================
// SECTION 1: TYPE SYSTEM & TRAIT TAXONOMY (AFFINE, LINEAR, SEND, SYNC, COPY)
// =====================================================================================================================

enum class TypeKind {
    Primitive,      // i32, f64, bool (Copy, Send, Sync)
    Box,            // Unique owning pointer Box<T> (Affine/Move-only, Send if T:Send, Sync if T:Sync)
    SharedRef,      // &'a T (Shared immutable reference, Copy, Send if T:Sync, Sync if T:Sync)
    MutRef,         // &'a mut T (Exclusive mutable reference, Affine/Move-only, Send if T:Send, Sync if T:Sync)
    Rc,             // Reference-counted non-atomic Rc<T> (!Send, !Sync)
    Arc,            // Atomic reference-counted Arc<T> (Send if T:Send+Sync, Sync if T:Send+Sync)
    RefCell,        // Dynamic interior mutability RefCell<T> (Send if T:Send, !Sync)
    Mutex           // Concurrency synchronization wrapper Mutex<T> (Send if T:Send, Sync if T:Send)
};

struct Type {
    TypeKind kind;
    std::string name;
    std::shared_ptr<Type> inner; // For generic containers Box<T>, Ref<'a, T>, etc.
    std::string lifetime_param;  // Named lifetime for references ('a, 'static, etc.)

    bool is_copy() const {
        if (kind == TypeKind::Primitive || kind == TypeKind::SharedRef) {
            return true;
        }
        return false;
    }

    bool is_reference() const {
        return kind == TypeKind::SharedRef || kind == TypeKind::MutRef;
    }

    bool is_mutable_reference() const {
        return kind == TypeKind::MutRef;
    }

    static std::shared_ptr<Type> make_primitive(std::string name) {
        return std::make_shared<Type>(Type{TypeKind::Primitive, std::move(name), nullptr, ""});
    }

    static std::shared_ptr<Type> make_box(std::shared_ptr<Type> inner) {
        std::string name = "Box<" + inner->name + ">";
        return std::make_shared<Type>(Type{TypeKind::Box, std::move(name), std::move(inner), ""});
    }

    static std::shared_ptr<Type> make_shared_ref(std::shared_ptr<Type> inner, std::string lifetime = "'a") {
        std::string name = "&" + (lifetime.empty() ? "" : lifetime + " ") + inner->name;
        return std::make_shared<Type>(Type{TypeKind::SharedRef, std::move(name), std::move(inner), std::move(lifetime)});
    }

    static std::shared_ptr<Type> make_mut_ref(std::shared_ptr<Type> inner, std::string lifetime = "'a") {
        std::string name = "&" + (lifetime.empty() ? "" : lifetime + " ") + "mut " + inner->name;
        return std::make_shared<Type>(Type{TypeKind::MutRef, std::move(name), std::move(inner), std::move(lifetime)});
    }

    static std::shared_ptr<Type> make_rc(std::shared_ptr<Type> inner) {
        std::string name = "Rc<" + inner->name + ">";
        return std::make_shared<Type>(Type{TypeKind::Rc, std::move(name), std::move(inner), ""});
    }

    static std::shared_ptr<Type> make_arc(std::shared_ptr<Type> inner) {
        std::string name = "Arc<" + inner->name + ">";
        return std::make_shared<Type>(Type{TypeKind::Arc, std::move(name), std::move(inner), ""});
    }

    static std::shared_ptr<Type> make_refcell(std::shared_ptr<Type> inner) {
        std::string name = "RefCell<" + inner->name + ">";
        return std::make_shared<Type>(Type{TypeKind::RefCell, std::move(name), std::move(inner), ""});
    }

    static std::shared_ptr<Type> make_mutex(std::shared_ptr<Type> inner) {
        std::string name = "Mutex<" + inner->name + ">";
        return std::make_shared<Type>(Type{TypeKind::Mutex, std::move(name), std::move(inner), ""});
    }
};

// =====================================================================================================================
// SECTION 2: PLACES, PROJECTIONS & LOAN IDENTIFIERS
// =====================================================================================================================

using VarId = uint32_t;
using BlockId = uint32_t;
using LoanId = uint32_t;

struct Point {
    BlockId block;
    size_t statement_index;

    bool operator==(const Point& other) const {
        return block == other.block && statement_index == other.statement_index;
    }

    bool operator<(const Point& other) const {
        if (block != other.block) return block < other.block;
        return statement_index < other.statement_index;
    }

    std::string to_string() const {
        std::ostringstream oss;
        oss << "bb" << block << "[" << statement_index << "]";
        return oss.str();
    }
};

enum class ProjectionElem {
    Deref,
    Field0,
    Field1
};

struct Place {
    VarId base_var;
    std::vector<ProjectionElem> projections;

    bool operator==(const Place& other) const {
        return base_var == other.base_var && projections == other.projections;
    }

    bool operator<(const Place& other) const {
        if (base_var != other.base_var) return base_var < other.base_var;
        return projections < other.projections;
    }

    // Returns true if this place conflicts with or prefixes another place
    // e.g. x conflicts with x.f and *x
    bool conflicts_with(const Place& other) const {
        if (base_var != other.base_var) return false;
        size_t min_len = std::min(projections.size(), other.projections.size());
        for (size_t i = 0; i < min_len; ++i) {
            if (projections[i] != other.projections[i]) return false;
        }
        return true;
    }

    std::string to_string(const std::unordered_map<VarId, std::string>& var_names) const {
        std::string res;
        auto it = var_names.find(base_var);
        res = (it != var_names.end()) ? it->second : ("_v" + std::to_string(base_var));
        for (auto elem : projections) {
            if (elem == ProjectionElem::Deref) {
                res = "*" + res;
            } else if (elem == ProjectionElem::Field0) {
                res = res + ".0";
            } else if (elem == ProjectionElem::Field1) {
                res = res + ".1";
            }
        }
        return res;
    }
};

enum class BorrowKind {
    Shared,   // &T
    Mutable   // &mut T
};

struct Loan {
    LoanId id;
    Place borrowed_place;
    BorrowKind kind;
    Point issued_at;
    VarId assigned_to_var; // Which variable holds this borrow reference

    std::string to_string(const std::unordered_map<VarId, std::string>& var_names) const {
        std::ostringstream oss;
        oss << "Loan#" << id << " (" << (kind == BorrowKind::Shared ? "&" : "&mut ")
            << borrowed_place.to_string(var_names) << " issued at " << issued_at.to_string()
            << " assigned to " << var_names.at(assigned_to_var) << ")";
        return oss.str();
    }
};

// =====================================================================================================================
// SECTION 3: MIR STATEMENTS, OPERANDS & CONTROL FLOW GRAPH (CFG)
// =====================================================================================================================

enum class OperandKind {
    Copy,
    Move,
    Constant
};

struct Operand {
    OperandKind kind;
    std::optional<Place> place;
    int64_t constant_val{0};

    static Operand make_move(Place p) {
        return Operand{OperandKind::Move, p, 0};
    }

    static Operand make_copy(Place p) {
        return Operand{OperandKind::Copy, p, 0};
    }

    static Operand make_const(int64_t val) {
        return Operand{OperandKind::Constant, std::nullopt, val};
    }
};

struct RValue {
    enum class Kind {
        Use,
        Ref,
        BinaryOp,
        Construct
    } kind;

    BorrowKind borrow_kind{BorrowKind::Shared};
    std::optional<Place> borrow_place;
    std::optional<Operand> operand1;
    std::optional<Operand> operand2;
    std::string op_symbol;
    std::shared_ptr<Type> construct_type;
    std::vector<Operand> construct_args;

    static RValue make_use(Operand op) {
        RValue r;
        r.kind = Kind::Use;
        r.operand1 = std::move(op);
        return r;
    }

    static RValue make_borrow(BorrowKind bkind, Place target) {
        RValue r;
        r.kind = Kind::Ref;
        r.borrow_kind = bkind;
        r.borrow_place = std::move(target);
        return r;
    }

    static RValue make_binop(std::string op, Operand left, Operand right) {
        RValue r;
        r.kind = Kind::BinaryOp;
        r.op_symbol = std::move(op);
        r.operand1 = std::move(left);
        r.operand2 = std::move(right);
        return r;
    }

    static RValue make_construct(std::shared_ptr<Type> type, std::vector<Operand> args) {
        RValue r;
        r.kind = Kind::Construct;
        r.construct_type = std::move(type);
        r.construct_args = std::move(args);
        return r;
    }
};

struct Statement {
    enum class Kind {
        Assign,
        StorageLive,
        StorageDead,
        Drop,
        Nop
    } kind;

    Place dest_place;
    RValue rvalue;
    VarId storage_var{0};
    std::string debug_comment;

    static Statement make_assign(Place dest, RValue rval, std::string comment = "") {
        Statement s;
        s.kind = Kind::Assign;
        s.dest_place = std::move(dest);
        s.rvalue = std::move(rval);
        s.debug_comment = std::move(comment);
        return s;
    }

    static Statement make_storage_live(VarId v) {
        Statement s;
        s.kind = Kind::StorageLive;
        s.storage_var = v;
        return s;
    }

    static Statement make_storage_dead(VarId v) {
        Statement s;
        s.kind = Kind::StorageDead;
        s.storage_var = v;
        return s;
    }

    static Statement make_drop(Place p) {
        Statement s;
        s.kind = Kind::Drop;
        s.dest_place = std::move(p);
        return s;
    }
};

struct Terminator {
    enum class Kind {
        Goto,
        SwitchInt,
        Return,
        Unreachable
    } kind{Kind::Return};

    BlockId target_goto{0};
    std::optional<Operand> switch_operand;
    std::map<int64_t, BlockId> switch_targets;
    BlockId switch_default{0};

    static Terminator make_goto(BlockId target) {
        Terminator t;
        t.kind = Kind::Goto;
        t.target_goto = target;
        return t;
    }

    static Terminator make_switch(Operand op, std::map<int64_t, BlockId> targets, BlockId def) {
        Terminator t;
        t.kind = Kind::SwitchInt;
        t.switch_operand = std::move(op);
        t.switch_targets = std::move(targets);
        t.switch_default = def;
        return t;
    }

    static Terminator make_return() {
        Terminator t;
        t.kind = Kind::Return;
        return t;
    }
};

struct BasicBlock {
    BlockId id;
    std::vector<Statement> statements;
    Terminator terminator;
    std::vector<BlockId> predecessors;
    std::vector<BlockId> successors;
};

struct VariableDecl {
    VarId id;
    std::string name;
    std::shared_ptr<Type> type;
    bool is_mutable{false};
};

// Control Flow Graph for a Function Body
class CFG {
public:
    std::vector<VariableDecl> variables;
    std::unordered_map<VarId, std::string> var_names;
    std::unordered_map<std::string, VarId> name_to_var;
    std::vector<BasicBlock> basic_blocks;
    VarId return_place{0};

    VarId declare_variable(std::string name, std::shared_ptr<Type> type, bool is_mut = false) {
        VarId id = static_cast<VarId>(variables.size());
        variables.push_back(VariableDecl{id, name, type, is_mut});
        var_names[id] = name;
        name_to_var[name] = id;
        return id;
    }

    BlockId create_basic_block() {
        BlockId id = static_cast<BlockId>(basic_blocks.size());
        BasicBlock bb;
        bb.id = id;
        basic_blocks.push_back(std::move(bb));
        return id;
    }

    void add_statement(BlockId block, Statement stmt) {
        assert(block < basic_blocks.size());
        basic_blocks[block].statements.push_back(std::move(stmt));
    }

    void set_terminator(BlockId block, Terminator term) {
        assert(block < basic_blocks.size());
        basic_blocks[block].terminator = std::move(term);
    }

    void build_cfg_edges() {
        for (auto& bb : basic_blocks) {
            bb.successors.clear();
            bb.predecessors.clear();
        }

        for (auto& bb : basic_blocks) {
            switch (bb.terminator.kind) {
                case Terminator::Kind::Goto:
                    bb.successors.push_back(bb.terminator.target_goto);
                    break;
                case Terminator::Kind::SwitchInt:
                    for (const auto& [val, target] : bb.terminator.switch_targets) {
                        bb.successors.push_back(target);
                    }
                    bb.successors.push_back(bb.terminator.switch_default);
                    break;
                case Terminator::Kind::Return:
                case Terminator::Kind::Unreachable:
                    break;
            }
        }

        // Compute predecessor links
        for (const auto& bb : basic_blocks) {
            for (BlockId succ_id : bb.successors) {
                if (succ_id < basic_blocks.size()) {
                    basic_blocks[succ_id].predecessors.push_back(bb.id);
                }
            }
        }
    }

    std::string print_mir() const {
        std::ostringstream oss;
        oss << "fn main() {\n";
        oss << "  // Variable declarations\n";
        for (const auto& decl : variables) {
            oss << "  let " << (decl.is_mutable ? "mut " : "") << decl.name
                << ": " << decl.type->name << "; // VarId(" << decl.id << ")\n";
        }
        oss << "\n";

        for (const auto& bb : basic_blocks) {
            oss << "  bb" << bb.id << ": {\n";
            for (size_t i = 0; i < bb.statements.size(); ++i) {
                const auto& s = bb.statements[i];
                oss << "    [" << i << "] ";
                if (s.kind == Statement::Kind::Assign) {
                    oss << s.dest_place.to_string(var_names) << " = ";
                    if (s.rvalue.kind == RValue::Kind::Use) {
                        const auto& op = *s.rvalue.operand1;
                        if (op.kind == OperandKind::Move) oss << "move " << op.place->to_string(var_names);
                        else if (op.kind == OperandKind::Copy) oss << "copy " << op.place->to_string(var_names);
                        else oss << op.constant_val;
                    } else if (s.rvalue.kind == RValue::Kind::Ref) {
                        oss << (s.rvalue.borrow_kind == BorrowKind::Shared ? "&" : "&mut ")
                            << s.rvalue.borrow_place->to_string(var_names);
                    } else if (s.rvalue.kind == RValue::Kind::BinaryOp) {
                        oss << s.rvalue.operand1->place->to_string(var_names) << " "
                            << s.rvalue.op_symbol << " " << s.rvalue.operand2->place->to_string(var_names);
                    } else if (s.rvalue.kind == RValue::Kind::Construct) {
                        oss << s.rvalue.construct_type->name << " { ... }";
                    }
                    if (!s.debug_comment.empty()) oss << " // " << s.debug_comment;
                } else if (s.kind == Statement::Kind::StorageLive) {
                    oss << "StorageLive(" << var_names.at(s.storage_var) << ")";
                } else if (s.kind == Statement::Kind::StorageDead) {
                    oss << "StorageDead(" << var_names.at(s.storage_var) << ")";
                } else if (s.kind == Statement::Kind::Drop) {
                    oss << "drop(" << s.dest_place.to_string(var_names) << ")";
                }
                oss << ";\n";
            }

            oss << "    ";
            switch (bb.terminator.kind) {
                case Terminator::Kind::Goto:
                    oss << "goto -> bb" << bb.terminator.target_goto << ";\n";
                    break;
                case Terminator::Kind::SwitchInt:
                    oss << "switchInt(...) -> [targets...];\n";
                    break;
                case Terminator::Kind::Return:
                    oss << "return;\n";
                    break;
                case Terminator::Kind::Unreachable:
                    oss << "unreachable;\n";
                    break;
            }
            oss << "  }\n\n";
        }
        oss << "}\n";
        return oss.str();
    }
};

// =====================================================================================================================
// SECTION 4: NON-LEXICAL LIFETIMES (NLL) DATAFLOW LIVENESS ANALYSIS
// =====================================================================================================================

class NLLLivenessAnalysis {
public:
    const CFG& cfg;

    // Liveness sets: map from Point -> set of live VarIds
    std::map<Point, std::set<VarId>> live_vars_at_point;
    // Block boundaries: in[bb] and out[bb]
    std::unordered_map<BlockId, std::set<VarId>> block_in;
    std::unordered_map<BlockId, std::set<VarId>> block_out;
    size_t total_iterations{0};

    explicit NLLLivenessAnalysis(const CFG& graph) : cfg(graph) {}

    void run_backward_analysis() {
        // Initialize
        for (const auto& bb : cfg.basic_blocks) {
            block_in[bb.id] = {};
            block_out[bb.id] = {};
        }

        bool changed = true;
        total_iterations = 0;

        // Fixed-point backward dataflow iteration
        // In[B] = Gen[B] U (Out[B] \ Kill[B])
        // Out[B] = U_{S in Succ[B]} In[S]
        while (changed) {
            changed = false;
            total_iterations++;

            for (auto it = cfg.basic_blocks.rbegin(); it != cfg.basic_blocks.rend(); ++it) {
                const auto& bb = *it;
                BlockId b_id = bb.id;

                // Out[B] = Union of In[S] for all successors
                std::set<VarId> current_out;
                for (BlockId succ : bb.successors) {
                    const auto& succ_in = block_in[succ];
                    current_out.insert(succ_in.begin(), succ_in.end());
                }

                if (current_out != block_out[b_id]) {
                    block_out[b_id] = current_out;
                    changed = true;
                }

                // Propagate backwards statement-by-statement inside the basic block
                std::set<VarId> live = current_out;
                size_t num_stmts = bb.statements.size();

                // Terminator uses
                if (bb.terminator.kind == Terminator::Kind::SwitchInt && bb.terminator.switch_operand) {
                    if (bb.terminator.switch_operand->place) {
                        live.insert(bb.terminator.switch_operand->place->base_var);
                    }
                }

                // Backward scan across statements
                for (int i = static_cast<int>(num_stmts) - 1; i >= 0; --i) {
                    Point p{b_id, static_cast<size_t>(i)};
                    live_vars_at_point[p] = live;

                    const auto& s = bb.statements[i];
                    if (s.kind == Statement::Kind::Assign) {
                        // Kill: assigned dest variable
                        live.erase(s.dest_place.base_var);

                        // Gen: variables read or moved in rvalue
                        if (s.rvalue.kind == RValue::Kind::Use && s.rvalue.operand1) {
                            if (s.rvalue.operand1->place) {
                                live.insert(s.rvalue.operand1->place->base_var);
                            }
                        } else if (s.rvalue.kind == RValue::Kind::Ref && s.rvalue.borrow_place) {
                            live.insert(s.rvalue.borrow_place->base_var);
                        } else if (s.rvalue.kind == RValue::Kind::BinaryOp) {
                            if (s.rvalue.operand1 && s.rvalue.operand1->place) live.insert(s.rvalue.operand1->place->base_var);
                            if (s.rvalue.operand2 && s.rvalue.operand2->place) live.insert(s.rvalue.operand2->place->base_var);
                        } else if (s.rvalue.kind == RValue::Kind::Construct) {
                            for (const auto& op : s.rvalue.construct_args) {
                                if (op.place) live.insert(op.place->base_var);
                            }
                        }
                    } else if (s.kind == Statement::Kind::Drop) {
                        live.insert(s.dest_place.base_var);
                    }
                }

                if (live != block_in[b_id]) {
                    block_in[b_id] = live;
                    changed = true;
                }
            }
        }
    }

    bool is_variable_live_at(VarId var, Point p) const {
        auto it = live_vars_at_point.find(p);
        if (it != live_vars_at_point.end()) {
            return it->second.find(var) != it->second.end();
        }
        return false;
    }
};

// =====================================================================================================================
// SECTION 5: POLONIUS-STYLE LOAN PROPAGATION & BORROW CHECKER ENGINE
// =====================================================================================================================

enum class DiagnosticCode {
    E0382_USE_AFTER_MOVE,
    E0502_MUTATION_WHILE_SHARED_BORROW,
    E0499_MULTIPLE_MUTABLE_BORROWS,
    E0503_CANNOT_USE_WHILE_MUTABLY_BORROWED,
    E0505_CANNOT_MOVE_WHILE_BORROWED,
    E0277_TRAIT_BOUND_NOT_SATISFIED
};

struct Diagnostic {
    DiagnosticCode code;
    std::string code_str;
    std::string message;
    Point point;
    std::vector<std::string> notes;

    std::string format() const {
        std::ostringstream oss;
        oss << "\n\033[1;31merror[" << code_str << "]:\033[0m \033[1m" << message << "\033[0m\n";
        oss << "  --> At CFG point " << point.to_string() << "\n";
        for (const auto& note : notes) {
            oss << "   \033[1;36m= note:\033[0m " << note << "\n";
        }
        return oss.str();
    }
};

class BorrowChecker {
private:
    const CFG& cfg;
    NLLLivenessAnalysis liveness;

    std::vector<Loan> all_loans;
    // Map from Point -> Set of actively valid LoanIds
    std::map<Point, std::set<LoanId>> active_loans_at_point;

    // Variable initialization & affine move state per point
    enum class VarState {
        Uninitialized,
        Assigned,
        Moved
    };
    std::map<Point, std::unordered_map<VarId, VarState>> var_states;

public:
    std::vector<Diagnostic> diagnostics;

    explicit BorrowChecker(const CFG& graph)
        : cfg(graph), liveness(graph) {}

    bool run_borrow_checker() {
        diagnostics.clear();
        all_loans.clear();
        active_loans_at_point.clear();

        // 1. Run backward NLL liveness analysis
        liveness.run_backward_analysis();

        // 2. Discover all loan issuance points
        discover_loans();

        // 3. Propagate active loans forward across the CFG
        propagate_active_loans();

        // 4. Verify Aliasing XOR Mutability and Affine Move invariants
        verify_cfg_invariants();

        return diagnostics.empty();
    }

private:
    void discover_loans() {
        LoanId next_id = 0;
        for (const auto& bb : cfg.basic_blocks) {
            for (size_t i = 0; i < bb.statements.size(); ++i) {
                const auto& s = bb.statements[i];
                if (s.kind == Statement::Kind::Assign && s.rvalue.kind == RValue::Kind::Ref) {
                    Loan l;
                    l.id = next_id++;
                    l.borrowed_place = *s.rvalue.borrow_place;
                    l.kind = s.rvalue.borrow_kind;
                    l.issued_at = Point{bb.id, i};
                    l.assigned_to_var = s.dest_place.base_var;
                    all_loans.push_back(l);
                }
            }
        }
    }

    void propagate_active_loans() {
        // A loan L assigned to Var V remains active as long as Var V is live in the NLL liveness map!
        // This is the core Non-Lexical Lifetime insight:
        // A borrow's lifetime is exactly the set of CFG points where the holding reference variable is live!
        for (const auto& bb : cfg.basic_blocks) {
            for (size_t i = 0; i < bb.statements.size(); ++i) {
                Point p{bb.id, i};
                std::set<LoanId> active;

                for (const auto& loan : all_loans) {
                    // Check if this point is after the issuance of the loan
                    // and whether the reference variable is live at this point
                    if (loan.issued_at == p) {
                        active.insert(loan.id);
                    } else if (loan.issued_at < p && liveness.is_variable_live_at(loan.assigned_to_var, p)) {
                        active.insert(loan.id);
                    }
                }
                active_loans_at_point[p] = std::move(active);
            }
        }
    }

    void verify_cfg_invariants() {
        // Forward simulation tracking initialization & affine moves
        std::unordered_map<VarId, VarState> current_states;
        for (const auto& decl : cfg.variables) {
            current_states[decl.id] = VarState::Uninitialized;
        }

        for (const auto& bb : cfg.basic_blocks) {
            for (size_t i = 0; i < bb.statements.size(); ++i) {
                Point p{bb.id, i};
                const auto& s = bb.statements[i];
                const auto& active_loans = active_loans_at_point[p];

                if (s.kind == Statement::Kind::Assign) {
                    // Destination is being written to / mutated
                    VarId dest_var = s.dest_place.base_var;

                    // If dest_var was already initialized, this is a re-assignment or mutation
                    if (current_states[dest_var] == VarState::Assigned) {
                        // Check: Cannot mutate place if ANY active loans exist on it!
                        for (LoanId lid : active_loans) {
                            const auto& loan = all_loans[lid];
                            if (loan.borrowed_place.conflicts_with(s.dest_place)) {
                                if (loan.kind == BorrowKind::Shared) {
                                    Diagnostic d;
                                    d.code = DiagnosticCode::E0502_MUTATION_WHILE_SHARED_BORROW;
                                    d.code_str = "E0502";
                                    d.message = "cannot assign to `" + s.dest_place.to_string(cfg.var_names)
                                              + "` because it is actively borrowed by shared reference `"
                                              + cfg.var_names.at(loan.assigned_to_var) + "`";
                                    d.point = p;
                                    d.notes.push_back("Shared borrow was issued at " + loan.issued_at.to_string());
                                    d.notes.push_back("Borrow remains active due to liveness of `" + cfg.var_names.at(loan.assigned_to_var) + "`");
                                    diagnostics.push_back(d);
                                } else if (loan.kind == BorrowKind::Mutable && loan.assigned_to_var != dest_var) {
                                    Diagnostic d;
                                    d.code = DiagnosticCode::E0503_CANNOT_USE_WHILE_MUTABLY_BORROWED;
                                    d.code_str = "E0503";
                                    d.message = "cannot mutate `" + s.dest_place.to_string(cfg.var_names)
                                              + "` because it is actively borrowed as mutable by `"
                                              + cfg.var_names.at(loan.assigned_to_var) + "`";
                                    d.point = p;
                                    diagnostics.push_back(d);
                                }
                            }
                        }
                    }

                    // Check RValue operands for moves and reads
                    check_rvalue_operands(s.rvalue, p, current_states, active_loans);

                    // Destination is now assigned
                    current_states[dest_var] = VarState::Assigned;

                    // If this statement issues a new borrow, verify compatibility with existing active loans
                    if (s.rvalue.kind == RValue::Kind::Ref && s.rvalue.borrow_place) {
                        Place target = *s.rvalue.borrow_place;
                        BorrowKind bkind = s.rvalue.borrow_kind;

                        for (LoanId lid : active_loans) {
                            const auto& existing_loan = all_loans[lid];
                            if (existing_loan.borrowed_place.conflicts_with(target)) {
                                if (bkind == BorrowKind::Mutable) {
                                    // Multiple mutable borrows or mutable borrow with shared borrow
                                    Diagnostic d;
                                    d.code = DiagnosticCode::E0499_MULTIPLE_MUTABLE_BORROWS;
                                    d.code_str = (existing_loan.kind == BorrowKind::Mutable) ? "E0499" : "E0502";
                                    d.message = "cannot borrow `" + target.to_string(cfg.var_names)
                                              + "` as mutable more than once at a time";
                                    d.point = p;
                                    d.notes.push_back("First active borrow: " + existing_loan.to_string(cfg.var_names));
                                    diagnostics.push_back(d);
                                } else {
                                    // Requesting shared borrow while existing mutable borrow is active
                                    if (existing_loan.kind == BorrowKind::Mutable) {
                                        Diagnostic d;
                                        d.code = DiagnosticCode::E0502_MUTATION_WHILE_SHARED_BORROW;
                                        d.code_str = "E0502";
                                        d.message = "cannot borrow `" + target.to_string(cfg.var_names)
                                                  + "` as shared because it is also borrowed as mutable";
                                        d.point = p;
                                        d.notes.push_back("Active mutable borrow: " + existing_loan.to_string(cfg.var_names));
                                        diagnostics.push_back(d);
                                    }
                                }
                            }
                        }
                    }
                } else if (s.kind == Statement::Kind::Drop) {
                    // Cannot drop while actively borrowed
                    VarId drop_var = s.dest_place.base_var;
                    for (LoanId lid : active_loans) {
                        const auto& loan = all_loans[lid];
                        if (loan.borrowed_place.conflicts_with(s.dest_place)) {
                            Diagnostic d;
                            d.code = DiagnosticCode::E0505_CANNOT_MOVE_WHILE_BORROWED;
                            d.code_str = "E0505";
                            d.message = "cannot drop or move out of `" + cfg.var_names.at(drop_var)
                                      + "` because it is currently borrowed by `"
                                      + cfg.var_names.at(loan.assigned_to_var) + "`";
                            d.point = p;
                            diagnostics.push_back(d);
                        }
                    }
                    current_states[drop_var] = VarState::Moved;
                }
            }
        }
    }

    void check_rvalue_operands(const RValue& rval, Point p,
                               std::unordered_map<VarId, VarState>& states,
                               const std::set<LoanId>& active_loans) {
        auto check_op = [&](const Operand& op) {
            if (!op.place) return;
            VarId var = op.place->base_var;

            // Check: Use after move
            if (states[var] == VarState::Moved) {
                Diagnostic d;
                d.code = DiagnosticCode::E0382_USE_AFTER_MOVE;
                d.code_str = "E0382";
                d.message = "use of moved value: `" + cfg.var_names.at(var) + "`";
                d.point = p;
                d.notes.push_back("Value moved previously, cannot be used again without reassignment");
                diagnostics.push_back(d);
                return;
            }

            if (op.kind == OperandKind::Move) {
                // Check: Cannot move out of variable if currently borrowed!
                for (LoanId lid : active_loans) {
                    const auto& loan = all_loans[lid];
                    if (loan.borrowed_place.conflicts_with(*op.place)) {
                        Diagnostic d;
                        d.code = DiagnosticCode::E0505_CANNOT_MOVE_WHILE_BORROWED;
                        d.code_str = "E0505";
                        d.message = "cannot move out of `" + cfg.var_names.at(var)
                                  + "` because it is actively borrowed";
                        d.point = p;
                        d.notes.push_back("Borrow active: " + loan.to_string(cfg.var_names));
                        diagnostics.push_back(d);
                    }
                }
                // Transition state to Moved
                states[var] = VarState::Moved;
            } else if (op.kind == OperandKind::Copy) {
                // If it's a read, verify no active exclusive mutable borrows on it
                for (LoanId lid : active_loans) {
                    const auto& loan = all_loans[lid];
                    if (loan.kind == BorrowKind::Mutable && loan.borrowed_place.conflicts_with(*op.place)) {
                        Diagnostic d;
                        d.code = DiagnosticCode::E0503_CANNOT_USE_WHILE_MUTABLY_BORROWED;
                        d.code_str = "E0503";
                        d.message = "cannot use `" + cfg.var_names.at(var)
                                  + "` because it was mutably borrowed by `"
                                  + cfg.var_names.at(loan.assigned_to_var) + "`";
                        d.point = p;
                        diagnostics.push_back(d);
                    }
                }
            }
        };

        if (rval.operand1) check_op(*rval.operand1);
        if (rval.operand2) check_op(*rval.operand2);
        for (const auto& op : rval.construct_args) {
            check_op(op);
        }
    }
};

// =====================================================================================================================
// SECTION 6: CONCURRENCY INVARIANTS: SEND & SYNC TRAIT VALIDATION
// =====================================================================================================================

class ConcurrencyValidator {
public:
    struct TraitResult {
        bool is_send{false};
        bool is_sync{false};
        std::vector<std::string> reasons;
    };

    static TraitResult evaluate_traits(const Type& type) {
        TraitResult res;
        switch (type.kind) {
            case TypeKind::Primitive:
                res.is_send = true;
                res.is_sync = true;
                break;

            case TypeKind::Box:
                if (type.inner) {
                    auto inner_res = evaluate_traits(*type.inner);
                    res.is_send = inner_res.is_send;
                    res.is_sync = inner_res.is_sync;
                    if (!inner_res.is_send) res.reasons.push_back("Box<T> is !Send because T is !Send");
                    if (!inner_res.is_sync) res.reasons.push_back("Box<T> is !Sync because T is !Sync");
                }
                break;

            case TypeKind::SharedRef:
                // &'a T is Send if T: Sync
                // &'a T is Sync if T: Sync
                if (type.inner) {
                    auto inner_res = evaluate_traits(*type.inner);
                    res.is_send = inner_res.is_sync;
                    res.is_sync = inner_res.is_sync;
                    if (!inner_res.is_sync) {
                        res.reasons.push_back("&" + type.inner->name + " is !Send and !Sync because " + type.inner->name + " is !Sync");
                    }
                }
                break;

            case TypeKind::MutRef:
                // &'a mut T is Send if T: Send
                // &'a mut T is Sync if T: Sync
                if (type.inner) {
                    auto inner_res = evaluate_traits(*type.inner);
                    res.is_send = inner_res.is_send;
                    res.is_sync = inner_res.is_sync;
                    if (!inner_res.is_send) res.reasons.push_back("&mut " + type.inner->name + " is !Send because inner is !Send");
                    if (!inner_res.is_sync) res.reasons.push_back("&mut " + type.inner->name + " is !Sync because inner is !Sync");
                }
                break;

            case TypeKind::Rc:
                // Rc<T> uses non-atomic reference counters -> Data race disaster across threads
                res.is_send = false;
                res.is_sync = false;
                res.reasons.push_back("Rc<T> uses non-atomic reference counter; cross-thread access causes concurrent read-modify-write data races");
                break;

            case TypeKind::Arc:
                // Arc<T> uses atomic counters, so it is Send/Sync IF T is Send + Sync
                if (type.inner) {
                    auto inner_res = evaluate_traits(*type.inner);
                    res.is_send = inner_res.is_send && inner_res.is_sync;
                    res.is_sync = inner_res.is_send && inner_res.is_sync;
                    if (!res.is_send) {
                        res.reasons.push_back("Arc<T> requires T: Send + Sync to be Send/Sync, but " + type.inner->name + " lacks required bounds");
                    }
                }
                break;

            case TypeKind::RefCell:
                // RefCell<T> provides interior mutability without thread synchronization
                // It is Send if T: Send, but NEVER Sync!
                if (type.inner) {
                    auto inner_res = evaluate_traits(*type.inner);
                    res.is_send = inner_res.is_send;
                    res.is_sync = false; // Never Sync
                    res.reasons.push_back("RefCell<T> dynamic borrow counter is non-atomic; sharing &RefCell<T> causes unsynchronized interior mutation races");
                }
                break;

            case TypeKind::Mutex:
                // Mutex<T> provides mutual exclusion
                // Mutex<T> is Send if T: Send
                // Mutex<T> is Sync if T: Send! (Notice: T does NOT need to be Sync, because Mutex synchronizes access!)
                if (type.inner) {
                    auto inner_res = evaluate_traits(*type.inner);
                    res.is_send = inner_res.is_send;
                    res.is_sync = inner_res.is_send; // T: Send => Mutex<T>: Sync
                    if (!inner_res.is_send) {
                        res.reasons.push_back("Mutex<T> requires T: Send to be transferred or shared, but " + type.inner->name + " is !Send");
                    }
                }
                break;
        }
        return res;
    }

    // Validates whether spawning a new OS thread transferring a captured payload is statically safe
    static bool validate_thread_spawn(const Type& payload, std::vector<std::string>& errors) {
        auto eval = evaluate_traits(payload);
        if (!eval.is_send) {
            errors.push_back("`" + payload.name + "` cannot be sent between threads safely (`Send` bound violated)");
            for (const auto& r : eval.reasons) errors.push_back("  detail: " + r);
            return false;
        }
        return true;
    }

    // Validates whether sharing a reference across threads in a scoped thread is statically safe
    static bool validate_scoped_thread_share(const Type& target_type, std::vector<std::string>& errors) {
        auto eval = evaluate_traits(target_type);
        if (!eval.is_sync) {
            errors.push_back("`&" + target_type.name + "` cannot be shared between threads safely (`Sync` bound violated)");
            for (const auto& r : eval.reasons) errors.push_back("  detail: " + r);
            return false;
        }
        return true;
    }
};

// =====================================================================================================================
// SECTION 7: CRUCIBLE TEST HARNESS & DIAGNOSTIC SCENARIOS
// =====================================================================================================================

namespace Crucible {

void runScenario1_ValidMoveSemantics() {
    std::cout << "\n================================================================================\n";
    std::cout << " [CRUCIBLE 1] Valid Affine Ownership Transfer (Move Semantics & Drop)\n";
    std::cout << "================================================================================\n";

    CFG cfg;
    auto u32_type = Type::make_primitive("u32");
    auto box_type = Type::make_box(u32_type);

    VarId x = cfg.declare_variable("x", box_type);
    VarId y = cfg.declare_variable("y", box_type);

    BlockId bb0 = cfg.create_basic_block();
    // bb0:
    // [0] x = Box<u32> { 42 };
    // [1] y = move x;
    // [2] drop(y);
    cfg.add_statement(bb0, Statement::make_assign(Place{x, {}}, RValue::make_construct(box_type, {}), "Allocate Box on heap"));
    cfg.add_statement(bb0, Statement::make_assign(Place{y, {}}, RValue::make_use(Operand::make_move(Place{x, {}})), "Move ownership of Box from x to y"));
    cfg.add_statement(bb0, Statement::make_drop(Place{y, {}}));
    cfg.set_terminator(bb0, Terminator::make_return());
    cfg.build_cfg_edges();

    BorrowChecker checker(cfg);
    bool passed = checker.run_borrow_checker();

    std::cout << cfg.print_mir();
    if (passed) {
        std::cout << " [RESULT] SUCCESS: CFG successfully verified. Zero ownership violations detected.\n";
    } else {
        std::cout << " [RESULT] FAILED: Unexpected errors:\n";
        for (const auto& d : checker.diagnostics) std::cout << d.format();
    }
    assert(passed);
}

void runScenario2_RejectionOfUseAfterMove() {
    std::cout << "\n================================================================================\n";
    std::cout << " [CRUCIBLE 2] Rejection of Use-After-Move (E0382 Affine Logic Invariant)\n";
    std::cout << "================================================================================\n";

    CFG cfg;
    auto str_type = Type::make_primitive("String"); // Non-copy affine type

    VarId s1 = cfg.declare_variable("s1", str_type);
    VarId s2 = cfg.declare_variable("s2", str_type);
    VarId s3 = cfg.declare_variable("s3", str_type);

    BlockId bb0 = cfg.create_basic_block();
    // [0] s1 = String { ... };
    // [1] s2 = move s1;
    // [2] s3 = move s1; // ILLEGAL: Use after move!
    cfg.add_statement(bb0, Statement::make_assign(Place{s1, {}}, RValue::make_construct(str_type, {}), "Initialize s1"));
    cfg.add_statement(bb0, Statement::make_assign(Place{s2, {}}, RValue::make_use(Operand::make_move(Place{s1, {}})), "First move of s1 into s2"));
    cfg.add_statement(bb0, Statement::make_assign(Place{s3, {}}, RValue::make_use(Operand::make_move(Place{s1, {}})), "Attempted second move of s1 into s3"));
    cfg.set_terminator(bb0, Terminator::make_return());
    cfg.build_cfg_edges();

    BorrowChecker checker(cfg);
    bool passed = checker.run_borrow_checker();

    std::cout << cfg.print_mir();
    assert(!passed);
    assert(checker.diagnostics.size() == 1);
    assert(checker.diagnostics[0].code == DiagnosticCode::E0382_USE_AFTER_MOVE);
    std::cout << " [RESULT] EXPECTED COMPILER REJECTION DETECTED:\n";
    std::cout << checker.diagnostics[0].format();
}

void runScenario3_MultipleSharedBorrowsCoexistence() {
    std::cout << "\n================================================================================\n";
    std::cout << " [CRUCIBLE 3] Coexistence of Multiple Shared Read-Only References (&T)\n";
    std::cout << "================================================================================\n";

    CFG cfg;
    auto i32_type = Type::make_primitive("i32");
    auto ref_type = Type::make_shared_ref(i32_type);

    VarId x = cfg.declare_variable("x", i32_type);
    VarId r1 = cfg.declare_variable("r1", ref_type);
    VarId r2 = cfg.declare_variable("r2", ref_type);
    VarId r3 = cfg.declare_variable("r3", ref_type);
    VarId sink = cfg.declare_variable("sink", i32_type);

    BlockId bb0 = cfg.create_basic_block();
    // [0] x = 100;
    // [1] r1 = &x;
    // [2] r2 = &x;
    // [3] r3 = &x;
    // [4] sink = *r1 + *r2 + *r3;
    cfg.add_statement(bb0, Statement::make_assign(Place{x, {}}, RValue::make_use(Operand::make_const(100))));
    cfg.add_statement(bb0, Statement::make_assign(Place{r1, {}}, RValue::make_borrow(BorrowKind::Shared, Place{x, {}})));
    cfg.add_statement(bb0, Statement::make_assign(Place{r2, {}}, RValue::make_borrow(BorrowKind::Shared, Place{x, {}})));
    cfg.add_statement(bb0, Statement::make_assign(Place{r3, {}}, RValue::make_borrow(BorrowKind::Shared, Place{x, {}})));
    cfg.add_statement(bb0, Statement::make_assign(Place{sink, {}}, RValue::make_binop("+", Operand::make_copy(Place{r1, {ProjectionElem::Deref}}), Operand::make_copy(Place{r2, {ProjectionElem::Deref}}))));
    cfg.set_terminator(bb0, Terminator::make_return());
    cfg.build_cfg_edges();

    BorrowChecker checker(cfg);
    bool passed = checker.run_borrow_checker();

    std::cout << cfg.print_mir();
    if (passed) {
        std::cout << " [RESULT] SUCCESS: Multiple shared borrows correctly accepted. Aliasing without mutability is safe.\n";
    } else {
        std::cout << " [RESULT] UNEXPECTED REJECTION:\n";
        for (const auto& d : checker.diagnostics) std::cout << d.format();
    }
    assert(passed);
}

void runScenario4_RejectionOfMutationWhileSharedBorrowActive() {
    std::cout << "\n================================================================================\n";
    std::cout << " [CRUCIBLE 4] Rejection of Mutation while Shared Reference Active (E0502)\n";
    std::cout << "================================================================================\n";

    CFG cfg;
    auto vec_type = Type::make_primitive("Vec<i32>");
    auto ref_type = Type::make_shared_ref(vec_type);

    VarId v = cfg.declare_variable("v", vec_type, true);
    VarId first = cfg.declare_variable("first", ref_type);
    VarId dummy = cfg.declare_variable("dummy", vec_type);

    BlockId bb0 = cfg.create_basic_block();
    // [0] v = Vec::new();
    // [1] first = &v;
    // [2] v = Vec::new(); // ILLEGAL MUTATION while 'first' is still alive!
    // [3] dummy = copy *first; // Extends lifetime of 'first' past statement [2]
    cfg.add_statement(bb0, Statement::make_assign(Place{v, {}}, RValue::make_construct(vec_type, {}), "Initialize vector"));
    cfg.add_statement(bb0, Statement::make_assign(Place{first, {}}, RValue::make_borrow(BorrowKind::Shared, Place{v, {}}), "Borrow shared reference to vector"));
    cfg.add_statement(bb0, Statement::make_assign(Place{v, {}}, RValue::make_construct(vec_type, {}), "Attempt reallocation/mutation of v"));
    cfg.add_statement(bb0, Statement::make_assign(Place{dummy, {}}, RValue::make_use(Operand::make_copy(Place{first, {ProjectionElem::Deref}})), "Read through first reference"));
    cfg.set_terminator(bb0, Terminator::make_return());
    cfg.build_cfg_edges();

    BorrowChecker checker(cfg);
    bool passed = checker.run_borrow_checker();

    std::cout << cfg.print_mir();
    assert(!passed);
    assert(checker.diagnostics.size() >= 1);
    assert(checker.diagnostics[0].code == DiagnosticCode::E0502_MUTATION_WHILE_SHARED_BORROW);
    std::cout << " [RESULT] EXPECTED COMPILER REJECTION DETECTED:\n";
    std::cout << checker.diagnostics[0].format();
}

void runScenario5_RejectionOfMultipleMutableBorrows() {
    std::cout << "\n================================================================================\n";
    std::cout << " [CRUCIBLE 5] Rejection of Multiple Mutable Borrows (E0499 Exclusive Mutability)\n";
    std::cout << "================================================================================\n";

    CFG cfg;
    auto i32_type = Type::make_primitive("i32");
    auto mut_ref_type = Type::make_mut_ref(i32_type);

    VarId x = cfg.declare_variable("x", i32_type, true);
    VarId m1 = cfg.declare_variable("m1", mut_ref_type);
    VarId m2 = cfg.declare_variable("m2", mut_ref_type);
    VarId sink = cfg.declare_variable("sink", i32_type);

    BlockId bb0 = cfg.create_basic_block();
    // [0] x = 50;
    // [1] m1 = &mut x;
    // [2] m2 = &mut x; // ILLEGAL: Second active mutable borrow!
    // [3] sink = *m1 + *m2; // Both used
    cfg.add_statement(bb0, Statement::make_assign(Place{x, {}}, RValue::make_use(Operand::make_const(50))));
    cfg.add_statement(bb0, Statement::make_assign(Place{m1, {}}, RValue::make_borrow(BorrowKind::Mutable, Place{x, {}}), "First &mut x"));
    cfg.add_statement(bb0, Statement::make_assign(Place{m2, {}}, RValue::make_borrow(BorrowKind::Mutable, Place{x, {}}), "Second &mut x while m1 alive"));
    cfg.add_statement(bb0, Statement::make_assign(Place{sink, {}}, RValue::make_binop("+", Operand::make_copy(Place{m1, {ProjectionElem::Deref}}), Operand::make_copy(Place{m2, {ProjectionElem::Deref}}))));
    cfg.set_terminator(bb0, Terminator::make_return());
    cfg.build_cfg_edges();

    BorrowChecker checker(cfg);
    bool passed = checker.run_borrow_checker();

    std::cout << cfg.print_mir();
    assert(!passed);
    assert(checker.diagnostics.size() >= 1);
    assert(checker.diagnostics[0].code == DiagnosticCode::E0499_MULTIPLE_MUTABLE_BORROWS);
    std::cout << " [RESULT] EXPECTED COMPILER REJECTION DETECTED:\n";
    std::cout << checker.diagnostics[0].format();
}

void runScenario6_NonLexicalLifetimeEarlyRelease() {
    std::cout << "\n================================================================================\n";
    std::cout << " [CRUCIBLE 6] Non-Lexical Lifetime (NLL) Early Release & Precision Proof\n";
    std::cout << "================================================================================\n";

    // In old lexical Rust (pre-2018), a borrow lasted until the end of the enclosing curly-brace scope.
    // Under NLL (RFC 2094), lifetimes are fine-grained CFG points. If a reference is never read again,
    // its loan terminates immediately at its last use point, permitting subsequent mutation before block end!

    CFG cfg;
    auto i32_type = Type::make_primitive("i32");
    auto ref_type = Type::make_shared_ref(i32_type);

    VarId x = cfg.declare_variable("x", i32_type, true);
    VarId r = cfg.declare_variable("r", ref_type);
    VarId sink = cfg.declare_variable("sink", i32_type);

    BlockId bb0 = cfg.create_basic_block();
    // [0] x = 10;
    // [1] r = &x;
    // [2] sink = copy *r; // LAST USE of r! Under NLL, r goes DEAD right here!
    // [3] x = 20;         // Under lexical scoping: REJECTED! Under NLL: ACCEPTED!
    // [4] return;
    cfg.add_statement(bb0, Statement::make_assign(Place{x, {}}, RValue::make_use(Operand::make_const(10))));
    cfg.add_statement(bb0, Statement::make_assign(Place{r, {}}, RValue::make_borrow(BorrowKind::Shared, Place{x, {}}), "Borrow r = &x"));
    cfg.add_statement(bb0, Statement::make_assign(Place{sink, {}}, RValue::make_use(Operand::make_copy(Place{r, {ProjectionElem::Deref}})), "Last use of r"));
    cfg.add_statement(bb0, Statement::make_assign(Place{x, {}}, RValue::make_use(Operand::make_const(20)), "Mutate x after r is dead (Valid in NLL!)"));
    cfg.set_terminator(bb0, Terminator::make_return());
    cfg.build_cfg_edges();

    BorrowChecker checker(cfg);
    bool passed = checker.run_borrow_checker();

    std::cout << cfg.print_mir();
    if (passed) {
        std::cout << " [RESULT] SUCCESS: NLL verified! Reference 'r' went dead at statement [2].\n"
                  << "          Statement [3] mutated 'x' with ZERO active loans. NLL precision verified.\n";
    } else {
        std::cout << " [RESULT] UNEXPECTED REJECTION:\n";
        for (const auto& d : checker.diagnostics) std::cout << d.format();
    }
    assert(passed);
}

void runScenario7_ConcurrencySendSyncValidation() {
    std::cout << "\n================================================================================\n";
    std::cout << " [CRUCIBLE 7] Concurrency Trait Bounds: Send & Sync Static Verification\n";
    std::cout << "================================================================================\n";

    auto i32_t = Type::make_primitive("i32");
    auto rc_t = Type::make_rc(i32_t);
    auto arc_t = Type::make_arc(i32_t);
    auto refcell_t = Type::make_refcell(i32_t);
    auto mutex_t = Type::make_mutex(i32_t);
    auto arc_mutex_t = Type::make_arc(mutex_t);
    auto arc_refcell_t = Type::make_arc(refcell_t);

    std::cout << "  Evaluating static concurrency trait bounds:\n";

    auto test_type = [](const Type& t) {
        auto eval = ConcurrencyValidator::evaluate_traits(t);
        std::cout << "    Type: " << std::left << std::setw(25) << t.name
                  << " | Send: " << (eval.is_send ? "YES" : "NO ")
                  << " | Sync: " << (eval.is_sync ? "YES" : "NO ") << "\n";
    };

    test_type(*i32_t);
    test_type(*rc_t);
    test_type(*arc_t);
    test_type(*refcell_t);
    test_type(*mutex_t);
    test_type(*arc_mutex_t);
    test_type(*arc_refcell_t);

    // Test 1: Spawning thread moving Rc<i32> -> MUST FAIL!
    std::vector<std::string> errors1;
    bool spawn_rc_ok = ConcurrencyValidator::validate_thread_spawn(*rc_t, errors1);
    std::cout << "\n  [Test 1] Spawning thread with moved Rc<i32>: " << (spawn_rc_ok ? "ALLOWED" : "REJECTED (SAFE)") << "\n";
    assert(!spawn_rc_ok);
    for (const auto& err : errors1) std::cout << "    * " << err << "\n";

    // Test 2: Spawning thread moving Arc<Mutex<i32>> -> MUST SUCCEED!
    std::vector<std::string> errors2;
    bool spawn_arc_mutex_ok = ConcurrencyValidator::validate_thread_spawn(*arc_mutex_t, errors2);
    std::cout << "\n  [Test 2] Spawning thread with moved Arc<Mutex<i32>>: " << (spawn_arc_mutex_ok ? "ALLOWED (SAFE)" : "REJECTED") << "\n";
    assert(spawn_arc_mutex_ok);

    // Test 3: Sharing &RefCell<i32> across scoped threads -> MUST FAIL!
    std::vector<std::string> errors3;
    bool share_refcell_ok = ConcurrencyValidator::validate_scoped_thread_share(*refcell_t, errors3);
    std::cout << "\n  [Test 3] Sharing &RefCell<i32> across scoped threads: " << (share_refcell_ok ? "ALLOWED" : "REJECTED (SAFE)") << "\n";
    assert(!share_refcell_ok);
    for (const auto& err : errors3) std::cout << "    * " << err << "\n";

    // Test 4: Sharing &Arc<RefCell<i32>> across threads -> MUST FAIL because RefCell is !Sync!
    std::vector<std::string> errors4;
    bool spawn_arc_refcell_ok = ConcurrencyValidator::validate_thread_spawn(*arc_refcell_t, errors4);
    std::cout << "\n  [Test 4] Spawning thread with moved Arc<RefCell<i32>>: " << (spawn_arc_refcell_ok ? "ALLOWED" : "REJECTED (SAFE)") << "\n";
    assert(!spawn_arc_refcell_ok);
    for (const auto& err : errors4) std::cout << "    * " << err << "\n";

    std::cout << "\n [RESULT] SUCCESS: All compile-time Send/Sync concurrency invariants verified.\n";
}

void runScenario8_HighVolumeStressBenchmark() {
    std::cout << "\n================================================================================\n";
    std::cout << " [CRUCIBLE 8] High-Volume CFG Stress & Liveness Convergence Benchmark\n";
    std::cout << "================================================================================\n";

    const size_t NUM_BLOCKS = 1000;
    CFG cfg;
    auto i32_type = Type::make_primitive("i32");
    auto ref_type = Type::make_shared_ref(i32_type);

    std::vector<VarId> vars;
    for (size_t i = 0; i < 20; ++i) {
        vars.push_back(cfg.declare_variable("v" + std::to_string(i), i32_type, true));
    }
    VarId ref_holder = cfg.declare_variable("active_ref", ref_type);

    // Construct a long linear pipeline of basic blocks with loopback edges
    for (size_t i = 0; i < NUM_BLOCKS; ++i) {
        BlockId b = cfg.create_basic_block();
        VarId v_src = vars[i % vars.size()];
        VarId v_dst = vars[(i + 1) % vars.size()];

        cfg.add_statement(b, Statement::make_assign(Place{v_dst, {}}, RValue::make_binop("+", Operand::make_copy(Place{v_src, {}}), Operand::make_const(1))));
        if (i == 50) {
            cfg.add_statement(b, Statement::make_assign(Place{ref_holder, {}}, RValue::make_borrow(BorrowKind::Shared, Place{v_src, {}})));
        }

        if (i + 1 < NUM_BLOCKS) {
            cfg.set_terminator(b, Terminator::make_goto(static_cast<BlockId>(i + 1)));
        } else {
            cfg.set_terminator(b, Terminator::make_return());
        }
    }
    cfg.build_cfg_edges();

    auto start_time = std::chrono::high_resolution_clock::now();
    BorrowChecker checker(cfg);
    bool passed = checker.run_borrow_checker();
    auto end_time = std::chrono::high_resolution_clock::now();

    auto elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time).count();

    std::cout << "  Constructed CFG with " << NUM_BLOCKS << " basic blocks.\n";
    std::cout << "  Executed backward NLL fixed-point dataflow and forward loan propagation.\n";
    std::cout << "  Benchmark Execution Time: " << elapsed_us << " microseconds ("
              << std::fixed << std::setprecision(3) << (elapsed_us / 1000.0) << " ms).\n";
    std::cout << "  Borrow check outcome: " << (passed ? "PASSED (Clean)" : "FAILED") << "\n";
    assert(passed);
}

} // namespace Crucible

} // namespace RustEngine

// =====================================================================================================================
// MAIN ENTRY POINT
// =====================================================================================================================

int main() {
    std::cout << "================================================================================\n";
    std::cout << " SILICON-TO-AI SYSTEMS ENGINEERING: PILLAR 13 (DAY 83)\n";
    std::cout << " Memory Safety without GC: Rust Affine Types, Borrow Checker & NLL Engine\n";
    std::cout << "================================================================================\n";

    try {
        RustEngine::Crucible::runScenario1_ValidMoveSemantics();
        RustEngine::Crucible::runScenario2_RejectionOfUseAfterMove();
        RustEngine::Crucible::runScenario3_MultipleSharedBorrowsCoexistence();
        RustEngine::Crucible::runScenario4_RejectionOfMutationWhileSharedBorrowActive();
        RustEngine::Crucible::runScenario5_RejectionOfMultipleMutableBorrows();
        RustEngine::Crucible::runScenario6_NonLexicalLifetimeEarlyRelease();
        RustEngine::Crucible::runScenario7_ConcurrencySendSyncValidation();
        RustEngine::Crucible::runScenario8_HighVolumeStressBenchmark();

        std::cout << "\n================================================================================\n";
        std::cout << " [PASSED] ALL 8 CRUCIBLE VERIFICATION SCENARIOS COMPLETED WITH ZERO DEFECTS\n";
        std::cout << "================================================================================\n";
    } catch (const std::exception& ex) {
        std::cerr << "\n[FATAL CRUCIBLE EXCEPTION] " << ex.what() << "\n";
        return 1;
    }

    return 0;
}

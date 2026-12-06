#include <iostream>
#include <cstring>
#include "enums.cpp"



enum InstructionType {
    Literal,
    BinaryOp,
    Assignment,
    Lookup,
    FuncCallInternal,
    FuncCall,

    FuncDef,

    Expr,
};

enum NodeType {
    Instruction,
    Expression,
};

enum ValueType { Int, Double, Func, Unknown, Error };

class Node;
class Global;




#define UNKNOWN Value { }

#define _inner(x) value ## x
#define _binaryNatural(_opchar, _op, thisType, otherType) if (op == (#_opchar[0]) && type == thisType && other.type == otherType) { return Value { _inner(thisType) _op other._inner(otherType) }; }
#define _binaryBinary(opchar, op, type1, type2) _binaryNatural(opchar, op, type1, type1) _binaryNatural(opchar, op, type1, type2) _binaryNatural(opchar, op, type2, type1) _binaryNatural(opchar, op, type2, type2)

class Value {
    public:
    ValueType type;
    int valueInt;
    double valueDouble;
    unsigned long long valueFunc; // addr in instruction list
    const char* valueError;

    Value() { type = Unknown; }
    Value(int value) { type = Int; valueInt = value; }
    Value(double value) { type = Double; valueDouble = value; }
    Value(unsigned long long value) { type = Func; valueFunc = value; }
    Value(const char* value) { type = Error; valueError = value; }

    ValueType getType() const { return type; }

    Value binaryOp(char op, Value other) {
        _binaryBinary(+, +, Int, Double)
        _binaryBinary(-, -, Int, Double)
        _binaryBinary(*, *, Int, Double)
        _binaryBinary(=, ==, Int, Double)
        return UNKNOWN;
    }

    friend std::ostream& operator<<(std::ostream& os, const Value& value) {
        switch (value.type) {
            case Int:
                os << value.valueInt;
                break;
            case Double:
                os << value.valueDouble;
                break;
            case Func:
                os << "<Func>";
                break;
            case Error:
                os << "<Error>";
                break;
            case Unknown:
                os << "<Unknown>";
                break;
        }
        return os;
    }
};




#define opcase(name) case OpType::name: os << #name; if (op.dataStr != nullptr) os << ' ' << op.dataStr; break;

struct Op {
    OpType type;
    const char* dataStr = nullptr;
    unsigned long long dataInt;
    Value value;

    friend std::ostream& operator<<(std::ostream& os, const Op& op) {
        switch (op.type) {
            opcase(PUSH) opcase(POP) opcase(GET) 
            opcase(SET) opcase(ADD) opcase(SUB) 
            opcase(MUL) opcase(EQ) opcase(NE) 
            opcase(LT) opcase(LE) opcase(GT) 
            opcase(GE) opcase(JUMP) opcase(JUMP_BY) opcase(JUMP_IF_FALSE) 
            opcase(PUSH_FUNC_ADDR) opcase(CALL_INTERNAL) opcase(CALL) opcase(RET)
            opcase(START) opcase(STOP) opcase(SECTION_BEGIN) opcase(SECTION_END)
        }
        return os;
    }

};






struct STNode {
    const char* name; // cstring
    Value data; // todo: other types
    STNode* next;

    ~STNode() {
        // delete [] name; // literals are in static storage
        delete next;
    }

    Value get(const char* name) {
        if (strcmp(this->name, name) == 0) {
            return data;
        }
        if (next == nullptr) {
            return UNKNOWN;
        }
        return next->get(name);
    }

    void set(const char* name, Value value) {
        if (strcmp(this->name, name) == 0) {
            data = value;
            return;
        }
        if (next == nullptr) {
            STNode* tail = new STNode { name, value, nullptr };
            next = tail;
            return;
        }
        next->set(name, value);
    }

    void dump() {
        std::cout << name << ": " << data << "\n";
        if (next != nullptr) next->dump();
    }
};

struct CallFrame {
    STNode* symbolTable;
    CallFrame* parent = nullptr;

    unsigned long long returnIp = -1;
    unsigned long long stackSize = 0; // original stack size before jump

    CallFrame() {
        symbolTable = new STNode { "@root", 0, nullptr };
    }

    ~CallFrame() {
        delete symbolTable;
    }

    Value get(const char* name) {
        CallFrame* p = this;
        while (p != nullptr) {
            Value found = p->symbolTable->get(name);
            if (found.type != Unknown) {
                return found;
            }
            p = p->parent;
        }
        return UNKNOWN;
    }

    void set(const char* name, Value value) {
        symbolTable->set(name, value);
    }

    CallFrame* spawn() {
        CallFrame* inner = new CallFrame;
        inner->parent = this;
        return inner;
    }

    CallFrame* finish() {
        CallFrame* parent_ = parent;
        delete this;
        return parent_;
    }
};

struct StackNode {
    Value value;
    StackNode* next;
};

class Stack {
    StackNode* head;
    unsigned long long size = 0;

    public:

    Stack() { head = nullptr; }
    ~Stack() {
        while (head != nullptr) {
            StackNode* temp = head;
            head = head->next;
            delete temp;
        }
    }

    bool isEmpty() const { return head == nullptr; }
    void push(Value value) {
        StackNode* node = new StackNode;
        node->value = value;
        node->next = head;
        head = node;
        size++;
    }
    Value pop() {
        if (isEmpty()) {
            std::cout << "Stack popped on empty\n";
            exit(-1);
        }
        Value ret = head->value;
        StackNode* temp = head;
        head = head->next;
        delete temp;
        size--;
        return ret;
    }
    unsigned long long getSize() { return size; }

    void trim(unsigned long long size) {
        if (size > getSize()) {
            std::cout << "Stack::trim given size is larger than current size" << std::endl;
            exit(-1);
        }
        while (getSize() > size) {
            pop();
        }
    }
};


class Runtime {
    int posX = 0;
    int posY = 0;

    // STNode* symbolTable;
    CallFrame* callFrame;
    unsigned long long ticks = 0;

    public:
    Global* global;

    Op* ops;
    unsigned long long ip = 0;
    Stack stack;

    Runtime() {
        callFrame = new CallFrame;
    }

    ~Runtime() {
        delete callFrame;
    }

    void charge(unsigned long long ticksToAdd);

    Value varLookup(const char* name) {
        return callFrame->get(name);
    }

    void varAssign(const char* name, Value value) {
        callFrame->set(name, value);
    }

    unsigned long long getTicks() { return ticks; }

    void dumpSt() {
        std::cout << "Symbol Table:\n";
        callFrame->symbolTable->dump();
    }

    Entities func_get_entity_type();

    void enterFrame(unsigned long long stackSize = static_cast<unsigned long long>(-1)) {
        callFrame = callFrame->spawn();
        callFrame->returnIp = ip + 1;
        callFrame->stackSize = stackSize == static_cast<unsigned long long>(-1) ? stack.getSize() : stackSize;
    }

    void exitFrame() {
        ip = callFrame->returnIp;
        stack.trim(callFrame->stackSize);
        callFrame = callFrame->finish();
    }

    void step(bool &finished) {
        while (true) {
            unsigned long long oldTicks = ticks;
            Op op = ops[ip];
            bool needStep = true;
            std::cout << "[Runtime " << this << "](" << ticks <<") Running op #" << ip << " with stack size " << stack.getSize() << '\n';
            switch (op.type) {
                case OpType::STOP:
                    finished = true;
                    return;
                case OpType::PUSH_FUNC_ADDR: {
                    Value val = { ip + 3 };
                    stack.push(val);
                    break;
                }
                case OpType::RET: {
                    exitFrame();
                    if (callFrame == nullptr) {
                        finished = true;
                        return;
                    }
                    needStep = false;
                    break;
                }
                case OpType::CALL: {
                    unsigned long long argc = op.dataInt;
                    // [top] Func, argN, argN-1, ..., arg2, arg1
                    Value val = stack.pop();
                    unsigned long long addr = val.valueFunc;
                    unsigned long long stackSize = stack.getSize() - argc;
                    enterFrame(stackSize);
                    ip = addr;
                    needStep = false;
                    break;
                }
                case OpType::JUMP_BY:
                    ip += op.dataInt;
                    needStep = false;
                    break;
                case OpType::PUSH:
                    stack.push(op.value);
                    break;
                case OpType::POP:
                    stack.pop();
                    break;
                case OpType::ADD: {
                    Value v1 = stack.pop();
                    Value v2 = stack.pop();
                    stack.push(v1.binaryOp('+', v2));
                    ticks += 100;
                    break;
                }
                case OpType::EQ: {
                    Value v1 = stack.pop();
                    Value v2 = stack.pop();
                    stack.push(v1.binaryOp('=', v2));
                    break;
                }
                case OpType::GET:
                    stack.push(varLookup(op.dataStr));
                    break;
                case OpType::SET:
                    varAssign(op.dataStr, stack.pop());
                    break;
                case OpType::CALL_INTERNAL:
                    // ASSUME all args willl be popped
                    if (strcmp(op.dataStr, "print") == 0) {
                        std::cout << "[PRINT] " << stack.pop() << std::endl;
                    }
                    if (strcmp(op.dataStr, "spawn_drone") == 0) {
                        // no args for now
                        Value func = stack.pop();
                        spawnRuntime(func.valueFunc);
                        ticks += 500;
                    }
                    if (strcmp(op.dataStr, "sleep") == 0) {
                        Value dur = stack.pop();
                        ticks += dur.valueInt;
                    }
                    break;
            }

            if (needStep) ip++;

            if (oldTicks != ticks) {
                break;
            }

        }
    }

    void spawnRuntime(unsigned long long ip);
};


// // does not own the runtimes
// struct ExecPQNode {
//     Runtime* runtime;
//     unsigned long long nextTick;
//     ExecPQNode* next;
// };

// struct ExecPQ {
//     ExecPQNode* head;
//     ExecPQ() {
//         head = nullptr;
//     }

//     ~ExecPQ() {
//         while (!isEmpty()) dequeue();
//     }

//     bool isEmpty() const {
//         return head == nullptr;
//     }

//     void enqueue(Runtime* runtime, unsigned long long nextTick) {
//         ExecPQNode* node = new ExecPQNode;
//         node->runtime = runtime;
//         node->nextTick = nextTick;
//         if (isEmpty() || nextTick < head->nextTick) {
//             node->next = isEmpty() ? nullptr : head->next;
//             head = node;
//             return;
//         }
//         ExecPQNode* ptr = head;
//         while (ptr->next != nullptr) {
//             if (nextTick < ptr->next->nextTick) {
//                 node->next = ptr->next;
//                 ptr->next = node;
//                 return;
//             }
//             ptr = ptr->next;
//         }
//         ptr->next = node;
//         node->next = nullptr;
//     }

//     void dequeue() {
//         if (isEmpty()) return;
//         ExecPQNode* toDelete = head;
//         head = head->next;
//         delete toDelete;
//     }
// };

struct RuntimeNode {
    Runtime* runtime;
    RuntimeNode* next;
    
    unsigned long long nextTick = 0; // global
    unsigned long long offset = 0;

    bool finished = false;

    void runStep() {
        if (runtime == nullptr) {
            std::cout << "No runtime in runtimeNode" << std::endl;
            exit(-1);
        }
        runtime->step(finished);
        nextTick = runtime->getTicks() + offset;
    }
};

class Global {
    public:
    Entities farm[32][32];
    Grounds ground[32][32];

    RuntimeNode* runtimes;

    unsigned long long ticks = 0;
    Op* ops;

    Global(Op* ops) {
        for (int i = 0; i < 32; i++) {
            for (int j = 0; j < 32; j++) {
                farm[i][j] = Entities::Empty;
            }
        }
        for (int i = 0; i < 32; i++) {
            for (int j = 0; j < 32; j++) {
                ground[i][j] = Grounds::Grassland;
            }
        }

        this->ops = ops;
    }

    ~Global() {
        while (runtimes != nullptr) {
            RuntimeNode* temp = runtimes->next;
            delete runtimes->runtime;
            delete runtimes;
            runtimes = temp;
        }
    }

    Value run() {
        if (runtimes != nullptr) {
            std::cout << "Global has existing runtimes already\n";
            exit(-1);
        }
        spawnRuntime(0);
        while (runtimes != nullptr) {
            // std::cout << "[Global] Running tick " << ticks << '\n';
            RuntimeNode* node = runtimes;
            while (node != nullptr) {
                if (node->nextTick == ticks) {
                    node->runStep();
                }
                node = node->next;
            }
            bool done = false;
            while (!done) {
                done = true;
                RuntimeNode* node = runtimes;
                // kill safely, not during traversal
                while (node != nullptr) {
                    if (node->finished) {
                        killRuntime(node->runtime);
                        done = false;
                        break;
                    }
                    node = node->next;
                }
            }
            ticks++;
        }
        return UNKNOWN;
    }

    void spawnRuntime(unsigned long long p) {
        Runtime* newRuntime = new Runtime;
        newRuntime->global = this;
        newRuntime->ip = p;
        newRuntime->ops = ops;

        std::cout << "[SYS] Spawned runtime " << newRuntime << std::endl;

        RuntimeNode* node = new RuntimeNode { newRuntime, nullptr, ticks };
        node->offset = ticks;
        // executed immediately, since traversed based on spawn order

        if (runtimes == nullptr) {
            runtimes = node;
            return;
        }
        
        RuntimeNode* ptr = runtimes;
        while (ptr->next != nullptr) ptr = ptr->next;
        ptr->next = node;
    }

    void killRuntime(Runtime* runtime) {
        if (runtime == runtimes->runtime) {
            std::cout << "[SYS] Killed runtime " << runtime << std::endl;
            RuntimeNode* next = runtimes->next;
            delete runtime;
            delete runtimes;
            runtimes = next;
            return;
        }
        RuntimeNode* ptr = runtimes;
        // assume not root
        while (ptr->next != nullptr) {
            if (ptr->next->runtime == runtime) {
                RuntimeNode* temp = ptr->next;
                ptr->next = ptr->next->next;
                std::cout << "[SYS] Killed runtime " << runtime << std::endl;
                delete runtime;
                delete temp;
                return;
            }
            ptr = ptr->next;
        }
        std::cout << "[ERROR] Attempt to kill runtime that is not registered" << std::endl;
    }

    void charge(unsigned long long ticksToAdd) {
        // TODO: parallel
        ticks += ticksToAdd;
    }
};

void Runtime::charge(unsigned long long ticksToAdd) {
    ticks += ticksToAdd;
    global->charge(ticksToAdd);
}

Entities Runtime::func_get_entity_type() {
    return global->farm[posY][posX];
}

void Runtime::spawnRuntime(unsigned long long ip) {
    global->spawnRuntime(ip);
}


struct Op;

struct OpNode {
    // OpsNode* before;
    // Op* ops;
    Op op;
    OpNode* next;
    unsigned long long _index = 0;
    // unsigned long long size;

    void dump() {
        // if (before != nullptr) before->dump();
        // for (unsigned long long i = 0; i < size; i++) {
        //     std::cout << ops[i] << std::endl;
        // }
        std::cout << '(' << _index << ") " << op << '\n';
        if (next != nullptr) next->dump();
    }

    unsigned long long getLength() {
        // return size + (before == nullptr ? 0 : before->getLength());
        return 1 + (next == nullptr ? 0 : next->getLength());
    }

    unsigned long long resolve(Op*& arr) {
        unsigned long long len = getLength();
        arr = new Op [len + 1];
        unsigned long long x = 0;
        _resolve(arr, x);
        if (x != len) { std::cout << "Length mismatch with actual\n"; exit(-1); };
        
        arr[len] = { OpType::STOP };
        len++;

        return len;
    }

    private:
    void _resolve(Op* arr, unsigned long long &len) {
        // if (before != nullptr) before->_resolve(arr, len);
        // for (unsigned long long i = 0; i < size; i++) {
        //     arr[len] = ops[i];
        //     len++;
        // }
        arr[len] = op;
        len++;
        if (next != nullptr) next->_resolve(arr, len);
    }
};


#define freep(ptr) if (ptr != nullptr) { delete ptr; ptr = nullptr; }

int _Node_count = 0;

#define CHECK(val) if (val.getType() == Error) return val;
#define CHECK_TYPE(val, type) if (val.getType() != type) return Value { "Expected type '" #type "'" };
#define EXPECT(child) if (child == nullptr) return Value { "Expected " #child " to not be nullptr" };

#define EXPECTa(child) if (child == nullptr) { std::cout << "Expected " #child " to not be nullptr" << std::endl; std::exit(-1); }

inline Op op(OpType type) {
    return { type };
}

inline Op op(OpType type, const char* dataStr) {
    Op op = { type };
    op.dataStr = dataStr;
    return op;
}

inline Op op(OpType type, Value value) {
    Op op = { type };
    op.value = value;
    return op;
}

void ptrAppend(OpNode*& ptr, Op op) {
    OpNode* node = new OpNode;
    node->next = nullptr;
    node->op = op;
    node->_index = ptr == nullptr ? 0 : (ptr->_index + 1);
    if (ptr == nullptr) { ptr = node; }
    else {
        ptr->next = node;
        ptr = ptr->next;
    }
}

class Node {
    private:

    Value funcCallInternal(Runtime* runtime) {
        // assume self is funcCall

        // if (strcmp(dataStr, "get_entity_type") == 0) {
        //     runtime->charge(1);
        //     return Value { static_cast<int>(runtime->func_get_entity_type()) };
        // }
        
        // else if (strcmp(dataStr, "print") == 0) { // temp
        //     EXPECT(child1);
        //     Value x = child1->execute(runtime); CHECK(x);
        //     std::cout << x << std::endl;
        // }
        // else if (strcmp(dataStr, "sleep") == 0) {
        //     EXPECT(child1);
        //     Value x = child1->execute(runtime); CHECK(x);
        //     runtime->charge(x.valueInt);
        //     // runtime->charge()
        // }
        // else if (strcmp(dataStr, "spawn_drone") == 0) {
        //     EXPECT(child1);
        //     Value x = child1->execute(runtime); CHECK(x); CHECK_TYPE(x, Func);
        //     Runtime* runtime2 = runtime->global->spawnRuntime();
        //     // TODO: set args
        //     // TODO: parallel execution
        //     x.valueFunc->execute(runtime2);
        //     runtime->global->killRuntime(runtime2);
        // }

        return UNKNOWN;
    }

    public:
    NodeType type;
    InstructionType itype;
    
    Node* next = nullptr;
    Node* inner = nullptr; // for control structures

    Node* child1 = nullptr;
    Node* child2 = nullptr;
    Node* child3 = nullptr;
    
    int dataInt = 0;
    char dataChar = '\0';
    const char* dataStr = nullptr;
    Value dataValue = UNKNOWN;

    Node(NodeType type, InstructionType itype) {
        this->type = type;
        this->itype = itype;
        _Node_count++;
    }
    
    ~Node() {
        freep(next);
        freep(inner);
        freep(child1);
        freep(child2);
        freep(child3);
        _Node_count--;
    }

    Value execute(Runtime* runtime) {
        // case Add: return 1 + child1->getTicks(runtime) + child2->getTicks(runtime);

        if (type == Expression) {
            switch (itype) {
                case Literal:
                    runtime->charge(0); // intentional, free
                    return dataValue;
                case BinaryOp: {
                    runtime->charge(1);
                    EXPECT(child1) EXPECT(child2)
                    Value left = child1->execute(runtime); CHECK(left)
                    Value right = child2->execute(runtime); CHECK(right)
                    return left.binaryOp(dataChar, right);
                }
                case FuncCallInternal:
                    return this->funcCallInternal(runtime);
                case FuncCall: {
                    Value func = runtime->varLookup(dataStr);
                    if (func.type != Func) { return Value { "Object not callable" }; };
                    Value arg1 = UNKNOWN, arg2 = UNKNOWN, arg3 = UNKNOWN;
                    if (child1 != nullptr) {
                        arg1 = child1->execute(runtime); CHECK(arg1);
                    }
                    if (child2 != nullptr) {
                        arg2 = child2->execute(runtime); CHECK(arg2);
                    }
                    if (child3 != nullptr) {
                        arg3 = child3->execute(runtime); CHECK(arg3);
                    }
                    runtime->enterFrame();
                    runtime->varAssign("arg1", arg1);
                    runtime->varAssign("arg2", arg2);
                    runtime->varAssign("arg3", arg3);
                    Value ret = UNKNOWN; // func.valueFunc->execute(runtime);
                    runtime->exitFrame();
                    return ret;
                }
                case Lookup:
                    return runtime->varLookup(dataStr);
            }
        } else {
            switch (itype) {
                case Assignment: {
                    runtime->charge(0);
                    Value x = child1->execute(runtime); CHECK(x);
                    runtime->varAssign(dataStr, x);
                    break;
                }
                case Expr: {
                    Value x = inner->execute(runtime); CHECK(x);
                    break;
                }
            }
            if (next != nullptr) {
                Value x = next->execute(runtime); CHECK(x);
            }
        }

        return UNKNOWN;
    }

    Node* then(Node* next) {
        this->next = next;
        return next;
    }

    void genOps(OpNode*& ptr) {
        // ptr should be last node / nullptr
        
        if (type == Expression) {
            if (itype == Literal) {
                ptrAppend(ptr, op(OpType::PUSH, dataValue));
            } else if (itype == BinaryOp) {
                EXPECTa(child1) EXPECTa(child2)
                child1->genOps(ptr);
                child2->genOps(ptr);
                OpType type;
                if (dataChar == '+') type = OpType::ADD;
                else if (dataChar == '-') type = OpType::SUB;
                else if (dataChar == '*') type = OpType::MUL;
                else if (dataChar == '=') type = OpType::EQ;
                else {
                    std::cout << "Unknown dataChar " << dataChar << std::endl;
                    std::exit(-1);
                }
                ptrAppend(ptr, op(type));
            } else if (itype == FuncCallInternal) {
                unsigned long long argc = 0;
                if (child1 != nullptr) {
                    child1->genOps(ptr);
                    argc++;
                    if (child2 != nullptr) {
                        child2->genOps(ptr);
                        argc++;
                        if (child3 != nullptr) {
                            child3->genOps(ptr);
                            argc++;
                        }
                    }
                }
                Op op1 = op(OpType::CALL_INTERNAL, dataStr);
                op1.dataInt = argc;
                ptrAppend(ptr, op1);
                
            } else if (itype == FuncCall) {
                unsigned long long argc = 0;
                if (child1 != nullptr) {
                    child1->genOps(ptr);
                    argc++;
                    if (child2 != nullptr) {
                        child2->genOps(ptr);
                        argc++;
                        if (child3 != nullptr) {
                            child3->genOps(ptr);
                            argc++;
                        }
                    }
                }
                ptrAppend(ptr, op(OpType::GET, dataStr));
                Op op2 = op(OpType::CALL);
                op2.dataInt = argc;
                ptrAppend(ptr, op2);
            } else if (itype == Lookup) {
                ptrAppend(ptr, op(OpType::GET, dataStr));
            }
        } else {
            if (itype == Assignment) {
                EXPECTa(child1);
                child1->genOps(ptr);
                ptrAppend(ptr, op(OpType::SET, dataStr));
            } else if (itype == Expr) {
                inner->genOps(ptr);
            } else if (itype == FuncDef) {
                ptrAppend(ptr, op(OpType::PUSH_FUNC_ADDR));
                ptrAppend(ptr, op(OpType::SET, dataStr));
                ptrAppend(ptr, op(OpType::JUMP_BY));
                OpNode* begin = ptr;
                if (dataInt >= 3) {
                    ptrAppend(ptr, op(OpType::SET, child3->dataStr));
                }
                if (dataInt >= 2) {
                    ptrAppend(ptr, op(OpType::SET, child2->dataStr));
                }
                if (dataInt >= 1) {
                    ptrAppend(ptr, op(OpType::SET, child1->dataStr));
                }
                inner->genOps(ptr);
                ptrAppend(ptr, op(OpType::RET)); // temp
                unsigned long long dx = begin->getLength();
                begin->op.dataInt = dx;
            }
            if (next != nullptr) {
                next->genOps(ptr);
            }
        }
    }

    void dump() {
        if (type == Expression) {
            std::cout << '('; 
            if (itype == Literal) std::cout << dataValue;
            if (itype == BinaryOp) { child1->dump(); std::cout << dataChar; child2->dump(); }
            if (itype == Lookup) { std::cout << dataStr; }
            if (itype == FuncCallInternal || itype == FuncCall) {
                std::cout << dataStr << "(";
                if (child1 != nullptr) child1->dump();
                if (child2 != nullptr) { std::cout << "< "; child2->dump(); }
                if (child3 != nullptr) { std::cout << "< "; child3->dump(); }
                std::cout << ")";
            }
            std::cout << ')';
        } else {
            if (itype == Expr) {
                inner->dump();
            }
            if (itype == Assignment) {
                std::cout << dataStr << " = ";
                child1->dump();
            }
            std::cout << '\n';
            if (next != nullptr) next->dump();
        }
    }
};







// Helpers

Node* val(Value value) {
    Node* node = new Node { Expression, Literal };
    node->dataValue = value;
    return node;
}

Node* num(int x) {
    Node* node = new Node { Expression, Literal };
    node->dataValue = Value { x };
    return node;
}

Node* entity(Entities ent) {
    return num(static_cast<int>(ent));
}

#define defBinary(name, op) Node* name(Node* left, Node* right) { \
    Node* node = new Node { Expression, BinaryOp }; \
    node->dataChar = (#op[0]); \
    node->child1 = left; \
    node->child2 = right; \
    return node; \
}

defBinary(add, +)
defBinary(sub, -)
defBinary(mul, *)
defBinary(eq, =)

Node* get(const char* name) {
    Node* node = new Node { Expression, Lookup };
    node->dataStr = name;
    return node;
}

Node* set(const char* name, Node* data) {
    Node* node = new Node { Instruction, Assignment };
    node->dataStr = name;
    node->child1 = data;
    return node;
}

Node* call_internal(const char* name, Node* arg1 = nullptr, Node* arg2 = nullptr, Node* arg3 = nullptr) {
    Node* node = new Node { Expression, FuncCallInternal };
    node->dataStr = name;
    node->child1 = arg1;
    node->child2 = arg2;
    node->child3 = arg3;
    return node;
}

Node* call(const char* name, Node* arg1 = nullptr, Node* arg2 = nullptr, Node* arg3 = nullptr) {
    Node* node = new Node { Expression, FuncCall };
    node->dataStr = name;
    node->child1 = arg1;
    node->child2 = arg2;
    node->child3 = arg3;
    return node;
}

Node* def(const char* name, int argc, const char** args, Node* inner) {
    // Value func = Value { inner };
    // return set(name, val(func));

    Node* node = new Node { Instruction, FuncDef };
    node->dataStr = name;
    node->inner = inner;
    node->dataInt = argc;
    if (argc >= 1) {
        node->child1 = set(args[0], val(UNKNOWN));
    }
    if (argc >= 2) {
        node->child2 = set(args[1], val(UNKNOWN));
    }
    if (argc >= 3) {
        node->child3 = set(args[2], val(UNKNOWN));
    }
    return node;
}

Node* stmt(Node* inner) {
    Node* node = new Node { Instruction, Expr };
    node->inner = inner;
    return node;
}

int main() {
    // const char* argNames[1] = { "myarg" };
    // Node* program = def("my_func", 1, argNames, call_internal("print", get("myarg")));
    // program->then(set("x", add(num(123), num(456))))
    // ->then(call("my_func", num(2026)))
    // ->then(set("y", eq(num(99), get("x"))))
    // ;
    Node* func = stmt(call_internal("print", num(6767)));
    func->then(stmt(call_internal("sleep", num(1000))))
    ->then(stmt(call_internal("print", num(9999))));

    Node* program = def("my_func", 0, {}, func);
    program
    ->then(stmt(call_internal("print", num(0))))
    ->then(stmt(call_internal("spawn_drone", get("my_func"))))
    ->then(stmt(call_internal("print", num(8888))))
    ;

    std::cout << "Calling genOps\n";
    OpNode* ops = new OpNode;
    ops->op = op(OpType::START);
    OpNode* ptr = ops; // moving reference
    program->genOps(ptr);
    // std::cout << "genOps finished, dumping:\n";
    // ops->dump();
    std::cout << "\nResolving ops:\n";
    Op* arr = nullptr;
    unsigned long long opsLen = ops->resolve(arr);
    std::cout << "Total ops len: " << opsLen << std::endl;
    for (unsigned long long i = 0; i < opsLen; i++) {
        std::cout << i << ' ' << arr[i] << '\n';
    }

    std::cout << "\n\nExecution begin\n";
    
    Global* global = new Global(arr);
    global->run();

    std::cout << "Execution ended, ticks = " << global->ticks << std::endl;

    return 0;

    // Global* global = new Global;
    // // Runtime* runtime = global->getRootRuntime();

    // std::cout << "[SYS] Begin Execution" << std::endl;
    
    // // Value result = program->execute(runtime);
    // Value result = global->run(program);

    // std::cout << std::endl;
    // std::cout << "[SYS] End Execution" << std::endl;
    // std::cout << std::endl;
    // // runtime->dumpSt();

    // if (result.type == Error) {
    //     std::cout << "\033[1;31mError:\033[m" << std::endl;
    //     std::cout << result.valueError << std::endl;
    //     return 0;
    // }

    // std::cout << "Tick count: " << global->ticks << std::endl;

    // std::cout << std::endl;
    // std::cout << std::endl;
    // std::cout << "Construction:\n";
    // program->dump();

    // delete program;
    // delete global;

    // std::cout << "Node count after cleanup: " << _Node_count << std::endl;

    // return 0;
}

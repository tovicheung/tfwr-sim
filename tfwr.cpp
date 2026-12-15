#include <iostream>
#include <cstring>
// #include "enums.cpp"
#include "value.cpp"

#include <iomanip>
#include <chrono>
#include <string>
#include <thread>

uint64_t getTime() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()
    ).count();
}



bool CONFIG_VERBOSE = true;
bool CONFIG_VIS = true;

enum InstructionType {
    Literal,
    BinaryOp,
    UnaryOp,
    Assignment,
    Lookup,
    FuncCallInternal,
    FuncCall,

    FuncDef,
    If,
    While,
    ForRange,
    // For, // TODO: iterator pattern

    Expr,
};

enum NodeType {
    Instruction,
    Expression,
};






#define opcase(name) case OpType::name: os << #name; \
if (op.dataStr != nullptr) os << ' ' << op.dataStr; \
if (op.dataInt != 0) os << ' ' << op.dataInt; \
break;

struct Op {
    OpType type;
    const char* dataStr = nullptr;
    unsigned long long dataInt = 0;
    Value value;

    friend std::ostream& operator<<(std::ostream& os, const Op& op) {
        switch (op.type) {
            opcase(PUSH) opcase(POP) opcase(GET) 
            opcase(SET) opcase(ADD) opcase(SUB) 
            opcase(MUL) opcase(EQ) opcase(NE) 
            opcase(LT) opcase(LE) opcase(GT) 
            opcase(GE) opcase(JUMP) opcase(JUMP_BY) opcase(JUMP_BY_REV) opcase(JUMP_BY_IF_TRUE) opcase(JUMP_BY_IF_FALSE) 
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
            if (found.type != ValueType::Unknown) {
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

class Global;

#define ExpectArgType(funcName, argPos, expectedType, gotType) if (expectedType != gotType) { \
    global_set_error(std::string("TypeError: ") + funcName + "() argument #" + #argPos + " expected type '" + nameOfType(expectedType) + "', got '" + nameOfType(gotType) + "'"); \
    return; \
}


class Runtime {

    // STNode* symbolTable;
    CallFrame* callFrame;
    unsigned long long ticks = 0;

    public:
    int posX = 0;
    int posY = 0;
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

    void charge(unsigned long long ticksToAdd) {
        ticks += ticksToAdd;
    }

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
    
    Runtime* spawnRuntime(unsigned long long ip);

    double secsToTicks(double secs);

    bool global_has_error();
    void global_set_error(std::string s);

    unsigned long long func_get_item(Items item);
    bool func_change_item(Items item, int delta);
    Entities func_get_entity_type();
    double func_get_growth_percent();
    bool func_can_harvest();
    void func_harvest();
    Grounds func_get_ground_type();
    void func_set_entity_type(Entities);
    void func_set_ground_type(Grounds);
    void func_move(int dx, int dy);
    bool func_plant(Entities e);
    int func_measure();
    void func_swap(Direction d);
    int func_num_drones();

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

    void callInternal(const char* name) {
        if (strcmp(name, "print") == 0) {
            std::cout << "[PRINT] " << stack.pop() << std::endl;
            stack.push(Value::none());
        }
        else if (strcmp(name, "spawn_drone") == 0) {
            // assume exactly 2 extra args
            // [top] arg2, arg1, funcToSpawn
            Value arg2 = stack.pop();
            Value arg1 = stack.pop();
            Value func = stack.pop();
            ExpectArgType("spawn_drone", 1, ValueType::Func, func.type)
            Runtime* newRuntime = spawnRuntime(func.valueFunc);
            newRuntime->stack.push(arg1);
            newRuntime->stack.push(arg2);
            charge(200);
            stack.push(Value::none()); // TODO: handle
        }
        else if (strcmp(name, "sleep") == 0) {
            Value dur = stack.pop();
            ExpectArgType("plant", 1, ValueType::Int, dur.type)
            if (dur.valueInt > 0) {
                ticks += dur.valueInt;
            }
            stack.push(Value::none());
        }
        else if (strcmp(name, "num_items") == 0) {
            Value v = stack.pop();
            ExpectArgType("num_items", 1, ValueType::Items, v.type)
            stack.push(Value(static_cast<long long>(func_get_item(v.valueItems))));
            charge(1);
        }
        else if (strcmp(name, "get_entity_type") == 0) {
            Entities e = func_get_entity_type();
            if (e == Entities::Empty) stack.push(Value::none());
            else stack.push(Value(e));
            charge(1);
        }
        else if (strcmp(name, "get_ground_type") == 0) {
            Grounds g = func_get_ground_type();
            stack.push(g);
            charge(1);
        }
        else if (strcmp(name, "till") == 0) {
            Grounds g = func_get_ground_type();
            if (g == Grounds::Grassland) func_set_ground_type(Grounds::Soil);
            else func_set_ground_type(Grounds::Grassland);
            func_set_entity_type(Entities::Empty);
            stack.push(Value::none());
        }
        else if (strcmp(name, "move") == 0) {
            Value v = stack.pop();
            ExpectArgType("move", 1, ValueType::Direction, v.type)
            Direction d = v.valueDirection;
            func_move(
                (d == Direction::East ? 1 : (d == Direction::West ? -1 : 0)),
                (d == Direction::North ? 1 : (d == Direction::South ? -1 : 0))
            );
            charge(200);
            stack.push(Value::none());
        }
        else if (strcmp(name, "get_pos_x") == 0) {
            stack.push(Value(posX));
            charge(1);
        }
        else if (strcmp(name, "get_pos_y") == 0) {
            stack.push(Value(posY));
            charge(1);
        }
        else if (strcmp(name, "plant") == 0) {
            Value v = stack.pop();
            ExpectArgType("plant", 1, ValueType::Entities, v.type)
            bool ok = func_plant(v.valueEntities);
            charge(ok ? 200 : 1);
            stack.push(Value::none());
        }
        else if (strcmp(name, "harvest") == 0) {
            Entities e = func_get_entity_type();
            if (e == Entities::Empty) {
                charge(1);
                return;
            }
            func_harvest();
            stack.push(Value::none());
        }
        else if (strcmp(name, "can_harvest") == 0) {
            charge(1);
            stack.push(Value(func_can_harvest()));
        }
        else if (strcmp(name, "measure") == 0) {
            charge(1);
            int m = func_measure();
            stack.push(Value(m));
        }
        else if (strcmp(name, "swap") == 0) {
            Value v = stack.pop();
            ExpectArgType("swap", 1, ValueType::Direction, v.type);
            charge(200);
            func_swap(v.valueDirection);
            stack.push(Value::none());
        }
        else if (strcmp(name, "num_drones") == 0) {
            charge(1);
            int num = func_num_drones();
            stack.push(Value(num));
        }
        else {
            std::cout << "Unknown internal called: " << name << std::endl;
            exit(-1);
        }
    }

    void step(bool &finished) {
        while (true) {
            unsigned long long oldTicks = ticks;
            Op op = ops[ip];
            bool needStep = true;
            if (CONFIG_VERBOSE) std::cout << "[Runtime " << this << "](" << ticks <<") Running op #" << ip << " (stack size " << stack.getSize() << ")\n";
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
                case OpType::JUMP_BY_REV:
                    ip -= op.dataInt;
                    needStep = false;
                    break;
                case OpType::JUMP_BY_IF_TRUE: {
                    Value v = stack.pop();
                    if (v.truth()) {
                        ip += op.dataInt;
                        needStep = false;
                    } else {
                        stack.push(v);
                    }
                    break;
                }
                case OpType::JUMP_BY_IF_FALSE: {
                    Value v = stack.pop();
                    if (!v.truth()) {
                        ip += op.dataInt;
                        needStep = false;
                    } else {
                        stack.push(v);
                    }
                    break;
                }
                case OpType::PUSH:
                    stack.push(op.value);
                    break;
                case OpType::POP:
                    stack.pop();
                    break;
                case OpType::ADD:
                case OpType::SUB:
                case OpType::MUL:
                case OpType::EQ:
                case OpType::NE:
                case OpType::LT:
                case OpType::LE:
                case OpType::GT:
                case OpType::GE:
                case OpType::LAND:
                case OpType::LOR:
                {
                    Value right = stack.pop();
                    Value left = stack.pop();
                    Value result = left.binaryOp(op.type, right);
                    if (result.type == ValueType::Unknown) {
                        global_set_error(std::string("Operation '") + getOpTypeRepr(op.type) + "' not defined between types '" + nameOfType(left.type) + "' and '" + nameOfType(right.type) + "'");
                    }
                    stack.push(result);
                    break;
                }
                case OpType::NEG:
                case OpType::LNOT:
                {
                    stack.push(stack.pop().unaryOp(op.type));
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
                    callInternal(op.dataStr);
                    break;
            }

            if (global_has_error()) return;

            if (needStep) ip++;

            if (oldTicks != ticks) {
                break;
            }

        }
    }
};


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

const int MAX_WORLD_SIZE = 32;

class Global {
    public:
    Entities farm[MAX_WORLD_SIZE][MAX_WORLD_SIZE];
    Grounds ground[MAX_WORLD_SIZE][MAX_WORLD_SIZE];
    int measurement[MAX_WORLD_SIZE][MAX_WORLD_SIZE]; // TODO: measure() on apples can give (x, y)
    double baseGrowthDuration[MAX_WORLD_SIZE][MAX_WORLD_SIZE]; // unit: simulated seconds
    double growth[MAX_WORLD_SIZE][MAX_WORLD_SIZE]; // unit: simulated seconds
    unsigned long long items[NUM_ITEMS];
    int worldSize = 8;

    int ticksPerSec = 400; // unit: ticks per simulated seconds
    // scaled up by speed upgrade/sunflower, so that drone actions are faster but crops still have fixed base grow duration

    int visTicksPerSec = 1200; // unit: ticks per real seconds (purely for visualization here, not related to game)

    RuntimeNode* runtimes;

    unsigned long long ticks = 0;
    Op* ops;

    std::string errorMsg;

    Global(Op* ops) {
        for (int i = 0; i < MAX_WORLD_SIZE; i++) {
            for (int j = 0; j < MAX_WORLD_SIZE; j++) {
                farm[i][j] = Entities::Grass;
            }
        }
        for (int i = 0; i < MAX_WORLD_SIZE; i++) {
            for (int j = 0; j < MAX_WORLD_SIZE; j++) {
                ground[i][j] = Grounds::Grassland;
            }
        }
        for (int i = 0; i < MAX_WORLD_SIZE; i++) {
            for (int j = 0; j < MAX_WORLD_SIZE; j++) {
                measurement[i][j] = 0;
            }
        }
        for (int i = 0; i < MAX_WORLD_SIZE; i++) {
            for (int j = 0; j < MAX_WORLD_SIZE; j++) {
                baseGrowthDuration[i][j] = 1;
            }
        }
        for (int i = 0; i < MAX_WORLD_SIZE; i++) {
            for (int j = 0; j < MAX_WORLD_SIZE; j++) {
                growth[i][j] = 1;
            }
        }

        for (int i = 0; i < NUM_ITEMS; i++) {
            items[i] = 0;
        }

        this->ops = ops;
        runtimes = nullptr;
    }

    ~Global() {
        while (runtimes != nullptr) {
            RuntimeNode* temp = runtimes->next;
            delete runtimes->runtime;
            delete runtimes;
            runtimes = temp;
        }
    }

    bool hasDrone(int x, int y) {
        RuntimeNode* node = runtimes;
        while (node != nullptr) {
            if (node->runtime->posX == x && node->runtime->posY == y) {
                return true;
            }
            node = node->next;
        }
        return false;
    }

    void printCell(int x, int y) {
        const char* bg = "";
        switch (farm[y][x]) {
            case Entities::Grass: bg = "\033[42m"; break;
            case Entities::Cactus: bg = "\033[43m"; break;
        }
        char char1 = ' ';
        if (hasDrone(x, y)) char1 = '>';
        char char2 = ' ';
        if (growth[y][x] < baseGrowthDuration[y][x]) char2 = '*';
        else if (farm[y][x] == Entities::Cactus) char2 = '0' + measurement[y][x];
        std::cout << bg << char1 << char2 << "\033[m";
    }

    void print() {
        std::cout << "\033[H";
        for (int y = worldSize - 1; y >= 0; y--) {
            for (int x = 0; x < worldSize; x++) {
                printCell(x, y);
            }
            std::cout << '\n';
        }
        std::cout << std::flush; // stream sync disabled, so need manual flush
    }

    void run() {
        // std::cout << "\033c";
        if (runtimes != nullptr) {
            std::cout << "Global has existing runtimes already\n";
            exit(-1);
        }
        spawnRuntime(0, 0, 0);
        unsigned long long nextPrint = 0;
        auto startTime = std::chrono::steady_clock::now();
        auto msPerTick = std::chrono::microseconds(static_cast<int>(1 / (static_cast<double>(visTicksPerSec) / 1000 / 1000)));
        while (runtimes != nullptr) {
            // std::cout << "[Global] Running tick " << ticks << '\n';
            bool die = false;
            {
                RuntimeNode* node = runtimes;
                while (node != nullptr) {
                    if (node->nextTick == ticks) {
                        node->runStep();
                        if (!errorMsg.empty()) {
                            std::cerr << "\033[1;31mRuntime " << node->runtime << " raised an exception:\n" << errorMsg << "\033[m" << std::endl;
                            die = true;
                            break;
                        }
                    }
                    node = node->next;
                }
            }
            if (die) {
                RuntimeNode* node = runtimes;
                while (node != nullptr) {
                    killRuntime(node->runtime);
                    node = node->next;
                }
                return;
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

            for (int i = 0; i < MAX_WORLD_SIZE; i++) {
                for (int j = 0; j < MAX_WORLD_SIZE; j++) {
                    if (baseGrowthDuration[i][j] != 0) {
                        if (growth[i][j] < baseGrowthDuration[i][j]) {
                            growth[i][j] += 1 / static_cast<double>(ticksPerSec); // TODO: affected by water level
                            if (growth[i][j] > baseGrowthDuration[i][j]) {
                                growth[i][j] = baseGrowthDuration[i][j];
                            }

                            if (CONFIG_VERBOSE && growth[i][j] == baseGrowthDuration[i][j]) {
                                std::cout << "[Global] Finished growing at " << i << ' ' << j << '\n';
                            }
                        }
                    } else if (farm[i][j] == Entities::Empty && ground[i][j] == Grounds::Grassland) {
                        farm[i][j] = Entities::Grass;
                        baseGrowthDuration[i][j] = genEntityGrowthDuration(Entities::Grass);
                        growth[i][j] = 0;
                    }
                }
            }

            if (CONFIG_VIS && ticks >= nextPrint) {
                print();
                nextPrint += 200;
            }

            ticks++;

            std::this_thread::sleep_until(startTime + ticks * msPerTick);
        }
    }

    Runtime* spawnRuntime(unsigned long long p, int posX, int posY) {
        Runtime* newRuntime = new Runtime;
        newRuntime->global = this;
        newRuntime->ip = p;
        newRuntime->ops = ops;
        newRuntime->posX = posX;
        newRuntime->posY = posY;

        std::cout << "[SYS] Spawned runtime " << newRuntime << std::endl;

        RuntimeNode* node = new RuntimeNode { newRuntime, nullptr, ticks };
        node->offset = ticks;
        // executed immediately, since traversed based on spawn order

        if (runtimes == nullptr) {
            runtimes = node;
            return newRuntime;
        }
        
        RuntimeNode* ptr = runtimes;
        while (ptr->next != nullptr) ptr = ptr->next;
        ptr->next = node;

        return newRuntime;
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
};

bool Runtime::global_has_error() {
    return !global->errorMsg.empty();
}

void Runtime::global_set_error(std::string msg) {
    global->errorMsg = msg;
}

unsigned long long Runtime::func_get_item(Items item) {
    return global->items[idItems(item)];
}

bool Runtime::func_change_item(Items item, int delta) {
    int idx = idItems(item);
    // if (global->items[idx] + delta < 0) return false;
    if (delta < 0 && global->items[idx] + delta < global->items[idx]) return false; // overflow
    global->items[idx] += delta;
    if (CONFIG_VERBOSE) std::cout << "[Game] Changed " << reprItems(item) << " by " << delta << std::endl;
    return true;
}

Entities Runtime::func_get_entity_type() {
    return global->farm[posY][posX];
}

double Runtime::func_get_growth_percent() {
    if (global->baseGrowthDuration[posY][posX] == 0) return 0;
    return global->growth[posY][posX] / global->baseGrowthDuration[posY][posX];
}

bool Runtime::func_can_harvest() {
    double growthPercent = func_get_growth_percent();
    return abs(growthPercent - 1) < 1e-6;
}

bool cactus_is_sorted(Global* global, int x, int y) {
    int m = global->measurement[y][x];
    if (x > 0 && global->farm[y][x-1] == Entities::Cactus && global->measurement[y][x-1] > m) return false;
    if (y > 0 && global->farm[y-1][x] == Entities::Cactus && global->measurement[y-1][x] > m) return false;
    if (x < global->worldSize - 1 && global->farm[y][x+1] == Entities::Cactus && global->measurement[y][x+1] < m) return false;
    if (y < global->worldSize - 1 && global->farm[y+1][x] == Entities::Cactus && global->measurement[y+1][x] < m) return false;
    return true;
}

int cactus_harvest_num(Global* global, int x, int y) {
    if (x < 0 || y < 0 || x >= global->worldSize || y >= global->worldSize) return 0;
    if (global->farm[y][x] != Entities::Cactus) return 0;
    if (global->growth[y][x] < global->baseGrowthDuration[y][x]) return 0;
    if (!cactus_is_sorted(global, x, y)) {
        global->measurement[y][x] = 0;
        global->farm[y][x] = Entities::Empty;
        global->growth[y][x] = 0;
        global->baseGrowthDuration[y][x] = 0;
        return 1;
    }
    global->measurement[y][x] = 0;
    global->farm[y][x] = Entities::Empty;
    global->growth[y][x] = 0;
    global->baseGrowthDuration[y][x] = 0;
    int num = 1;
    num += cactus_harvest_num(global, x-1, y);
    num += cactus_harvest_num(global, x, y-1);
    num += cactus_harvest_num(global, x+1, y);
    num += cactus_harvest_num(global, x, y+1);
    return num;
}

void Runtime::func_harvest() {
    Entities e = func_get_entity_type(); // not empty
    bool ok = func_can_harvest();
    if (ok) {
        if (e == Entities::Grass) {
            global->farm[posY][posX] = Entities::Empty;
            global->growth[posY][posX] = 0;
            global->baseGrowthDuration[posY][posX] = 0;
            func_change_item(Items::Hay, 1);
        }
        if (e == Entities::Cactus) {
            int num = cactus_harvest_num(global, posX, posY);
            func_change_item(Items::Cactus, num * num);
        }
    }
    charge(200);
}

int Runtime::func_measure() {
    return global->measurement[posY][posX];
}

Grounds Runtime::func_get_ground_type() {
    return global->ground[posY][posX];
}

double Runtime::secsToTicks(double secs) {
    return secs * global->ticksPerSec;
}

void Runtime::func_set_entity_type(Entities e) {
    global->farm[posY][posX] = e;
    global->baseGrowthDuration[posY][posX] = 0;
    global->growth[posY][posX] = 0;
}

void Runtime::func_set_ground_type(Grounds g) {
    global->ground[posY][posX] = g;
}

Runtime* Runtime::spawnRuntime(unsigned long long ip) {
    return global->spawnRuntime(ip, posX, posY);
}

void Runtime::func_move(int dx, int dy) {
    posX = (posX + dx + global->worldSize) % global->worldSize;
    posY = (posY + dy + global->worldSize) % global->worldSize;
}

bool Runtime::func_plant(Entities e) {
    bool ok = entityIsPlantable(e, func_get_ground_type());
    if (!ok) return false;
    Entities cur = func_get_entity_type();
    if (cur != Entities::Empty && cur != Entities::Dead_Pumpkin) {
        return false;
    }
    // TODO: planting cost
    func_set_entity_type(e);
    if (e == Entities::Cactus) {
        // global->measurement[posY][posX] = (posX + posY) % 10;
        global->measurement[posY][posX] = genCactusMeasurement();
    }
    global->baseGrowthDuration[posY][posX] = genEntityGrowthDuration(e);
    global->growth[posY][posX] = 0;
    return true;
}

void Runtime::func_swap(Direction d) {
    int dx = 0;
    int dy = 0;
    switch (d) {
        case Direction::East: dx = 1; dy = 0; break;
        case Direction::West: dx = -1; dy = 0; break;
        case Direction::North: dx = 0; dy = 1; break;
        case Direction::South: dx = 0; dy = -1; break;
    }
    int x = (posX + dx + global->worldSize) % global->worldSize;
    int y = (posY + dy + global->worldSize) % global->worldSize;

    Entities t = global->farm[y][x];
    global->farm[y][x] = global->farm[posY][posX];
    global->farm[posY][posX] = t;

    int t2 = global->measurement[y][x];
    global->measurement[y][x] = global->measurement[posY][posX];
    global->measurement[posY][posX] = t2;

    double t3 = global->baseGrowthDuration[y][x];
    global->baseGrowthDuration[y][x] = global->baseGrowthDuration[posY][posX];
    global->baseGrowthDuration[posY][posX] = t3;

    double t4 = global->growth[y][x];
    global->growth[y][x] = global->growth[posY][posX];
    global->growth[posY][posX] = t4;
}

int Runtime::func_num_drones() {
    int num = 1;
    RuntimeNode* ptr = global->runtimes;
    for (; ptr->next != nullptr; ptr = ptr->next, num++);
    return num;
}


struct Op;

struct OpNode {
    Op op;
    OpNode* next;
    unsigned long long _index = 0;

    void dump() {
        std::cout << '(' << _index << ") " << op << '\n';
        if (next != nullptr) next->dump();
    }

    unsigned long long getLength() {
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

inline Op op(OpType type, unsigned long long dataInt) {
    Op op = { type };
    op.dataInt = dataInt;
    return op;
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

    public:
    NodeType type;
    InstructionType itype;
    
    Node* next = nullptr;
    Node* inner = nullptr; // for control structures

    Node* child1 = nullptr;
    Node* child2 = nullptr;
    Node* child3 = nullptr;
    
    int dataInt = 0;
    OpType dataOp;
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
                ptrAppend(ptr, op(dataOp));
            } else if (itype == UnaryOp) {
                EXPECTa(inner);
                inner->genOps(ptr);
                ptrAppend(ptr, op(dataOp));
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
            } else if (itype == If) {
                inner->genOps(ptr);
                if (child2 == nullptr) {
                    ptrAppend(ptr, op(OpType::JUMP_BY_IF_FALSE));
                    OpNode* begin = ptr;
                    child1->genOps(ptr);
                    unsigned long long dx = begin->getLength();
                    begin->op.dataInt = dx;
                } else {
                    ptrAppend(ptr, op(OpType::JUMP_BY_IF_TRUE, 2));
                    ptrAppend(ptr, op(OpType::JUMP_BY_IF_FALSE));
                    OpNode* begin = ptr;
                    child1->genOps(ptr);

                    // end of true branch
                    ptrAppend(ptr, op(OpType::JUMP_BY));
                    OpNode* begin2 = ptr;

                    // start of false branch
                    unsigned long long dx1 = begin->getLength();
                    begin->op.dataInt = dx1;

                    child2->genOps(ptr);
                    unsigned long long dx2 = begin2->getLength();
                    begin2->op.dataInt = dx2;

                }
            } else if (itype == While) {
                OpNode* beforeCondition = ptr;
                inner->genOps(ptr);
                ptrAppend(ptr, op(OpType::JUMP_BY_IF_FALSE));
                OpNode* beforeBody = ptr;
                child1->genOps(ptr);
                ptrAppend(ptr, op(OpType::JUMP_BY_REV));
                OpNode* afterBody = ptr;
                
                afterBody->op.dataInt = beforeCondition->getLength() - 2;
                beforeBody->op.dataInt = beforeBody->getLength();
            } else if (itype == ForRange) {
                child1->genOps(ptr);
                ptrAppend(ptr, op(OpType::SET, dataStr));
                
                OpNode* beforeCondition = ptr;
                ptrAppend(ptr, op(OpType::GET, dataStr));
                child2->genOps(ptr);
                ptrAppend(ptr, op(OpType::LT));
                ptrAppend(ptr, op(OpType::JUMP_BY_IF_FALSE));
                OpNode* beforeBody = ptr;
                child3->genOps(ptr);
                ptrAppend(ptr, op(OpType::GET, dataStr));
                ptrAppend(ptr, op(OpType::PUSH, Value(1)));
                ptrAppend(ptr, op(OpType::ADD));
                ptrAppend(ptr, op(OpType::SET, dataStr));
                ptrAppend(ptr, op(OpType::JUMP_BY_REV));
                OpNode* afterBody = ptr;
                
                afterBody->op.dataInt = beforeCondition->getLength() - 2;
                beforeBody->op.dataInt = beforeBody->getLength();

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
            // TODO
            // if (itype == BinaryOp) { child1->dump(); std::cout << dataChar; child2->dump(); }
            if (itype == Lookup) { std::cout << dataStr; }
            if (itype == FuncCallInternal || itype == FuncCall) {
                std::cout << dataStr << "(";
                if (child1 != nullptr) child1->dump();
                if (child2 != nullptr) { std::cout << ", "; child2->dump(); }
                if (child3 != nullptr) { std::cout << ", "; child3->dump(); }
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
            if (itype == FuncDef) {
                std::cout << "def " << dataStr << '(';
                if (child1 != nullptr) std::cout << child1->dataStr;
                if (child2 != nullptr) { std::cout << ", " << child2->dataStr; }
                if (child3 != nullptr) { std::cout << ", " << child3->dataStr; }
                std::cout << ":\n";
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

Node* num(long long x) {
    Node* node = new Node { Expression, Literal };
    node->dataValue = Value { x };
    return node;
}

Node* entity(Entities ent) {
    return num(static_cast<int>(ent));
}

#define defBinary(name, op) Node* name(Node* left, Node* right) { \
    Node* node = new Node { Expression, BinaryOp }; \
    node->dataOp = op; \
    node->child1 = left; \
    node->child2 = right; \
    return node; \
}

defBinary(add, OpType::ADD)
defBinary(sub, OpType::SUB)
defBinary(mul, OpType::MUL)
defBinary(eq, OpType::EQ)
defBinary(ne, OpType::NE)
defBinary(lt, OpType::LT)
defBinary(le, OpType::LE)
defBinary(gt, OpType::GT)
defBinary(ge, OpType::GE)
defBinary(land, OpType::LAND)
defBinary(lor, OpType::LOR)

#define defUnary(name, op) Node* name(Node* inner) { \
    Node* node = new Node { Expression, UnaryOp }; \
    node->dataOp = op; \
    node->inner = inner; \
    return node; \
}

defUnary(lnot, OpType::LNOT)
defUnary(neg, OpType::NEG)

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

Node* if_(Node* condition, Node* branchTrue, Node* branchFalse = nullptr) {
    Node* node = new Node { Instruction, If };
    node->inner = condition;
    node->child1 = branchTrue;
    node->child2 = branchFalse;
    return node;
}

Node* while_(Node* condition, Node* body) {
    Node* node = new Node { Instruction, While };
    node->inner = condition;
    node->child1 = body;
    return node;
}

Node* for_range(const char* varName, Node* start, Node* end, Node* body) {
    Node* node = new Node { Instruction, ForRange };
    node->dataStr = varName;
    node->child1 = start;
    node->child2 = end;
    node->child3 = body; // TODO: more consistent structure
    return node;
}

int main() {
    std::ios_base::sync_with_stdio(false);
    std::cin.tie(nullptr);
    // test(concurrency)
    // Node* func = stmt(call_internal("print", num(2)));
    // func->then(stmt(call_internal("sleep", num(400))))
    // ->then(stmt(call_internal("print", num(4))))
    // ->then(stmt(call_internal("sleep", num(400))))
    // ->then(stmt(call_internal("print", num(6))));

    // Node* program = def("my_func", 0, {}, func);
    // program
    // ->then(stmt(call_internal("print", num(0))))
    // ->then(stmt(call_internal("print", num(1))))
    // ->then(stmt(call_internal("spawn_drone", get("my_func"))))
    // ->then(stmt(call_internal("print", num(3))))
    // ->then(stmt(call_internal("sleep", num(400))))
    // ->then(stmt(call_internal("print", num(5))))
    // ->then(stmt(call_internal("print", call_internal("get_ground_type"))))
    // ;


    // test(growth)
    // Node* program = stmt(call_internal("print", eq(val(Entities::Apple), val(Entities::Apple))));
    // program
    //     ->then(stmt(call_internal("print", call_internal("get_ground_type"))))
    //     // ->then(stmt(call_internal("till")))
    //     ->then(stmt(call_internal("plant", val(Value(Entities::Grass)))))
    //     ->then(stmt(call_internal("harvest")))
    //     ->then(stmt(call_internal("plant", val(Value(Entities::Grass)))))
    //     ->then(stmt(call_internal("print", call_internal("get_entity_type"))))
    //     ->then(stmt(call_internal("sleep", num(400 * 6))))
    //     ->then(stmt(call_internal("harvest")))
    //     ->then(stmt(call_internal("print", call_internal("get_entity_type"))))
    // ;


    // Node* body = stmt(call_internal("harvest")); // 200 ticks
    // body
    // ->then(stmt(call_internal("swap", val(Value(Direction::South)))))
    // ->then(stmt(call_internal("move", val(Value(Direction::East)))))
    // ;

    // Node* funcBody = for_range("i", num(0), sub(mul(num(2), get("a")), num(1)), stmt(call_internal("move", val(Value(Direction::North)))));
    // funcBody->then(while_(lt(call_internal("num_items", val(Value(Items::Hay))), get("b")), body));

    // const char* argNames[] = { "a", "b" };

    // Node* program = def("process", 2, argNames, funcBody);

    // program
    // ->then(stmt(call_internal("spawn_drone", get("process"), num(1), num(10))))
    // ->then(stmt(call_internal("spawn_drone", get("process"), num(2), num(20))))
    // ->then(stmt(call_internal("spawn_drone", get("process"), num(3), num(30))))
    // ;


    // test(cactus)
    const char* rowArgNames[] = { "a", "b" };

    Node* rowFuncForLoop1 = stmt(call_internal("move", val(Value(Direction::East))));
    rowFuncForLoop1
    ->then(stmt(call_internal("till")))
    ->then(stmt(call_internal("plant", val(Value(Entities::Cactus)))))
    ;

    Node* rowFuncIfTrue = stmt(call_internal("swap", get("opp")));
    rowFuncIfTrue
    ->then(set("ok", num(0)))
    ;

    Node* rowFuncForLoop3 = stmt(call_internal("move", get("dir")));
    rowFuncForLoop3
    ->then(set("m", call_internal("measure")))
    ->then(if_(
        lor(land(eq(get("dir"), val(Value(Direction::East))), gt(get("last"), get("m"))), land(eq(get("dir"), val(Value(Direction::West))), lt(get("last"), get("m")))),
        rowFuncIfTrue,
        set("last", get("m"))
    ))
    ;

    Node* rowFuncTailTrue = stmt(set("dir", val(Value(Direction::West))));
    rowFuncTailTrue
    ->then(set("opp", val(Value(Direction::East))))
    ->then(set("r", sub(get("r"), num(1))))
    ->then(stmt(call_internal("move", get("dir"))))
    ;

    Node* rowFuncTailFalse = stmt(set("dir", val(Value(Direction::East))));
    rowFuncTailFalse
    ->then(set("opp", val(Value(Direction::West))))
    ->then(set("l", add(get("l"), num(1))))
    ->then(stmt(call_internal("move", get("dir"))))
    ;

    Node* rowFuncWhileLoop2 = set("last", call_internal("measure"));
    rowFuncWhileLoop2
    ->then(set("ok", num(1)))
    ->then(for_range("_", num(0), sub(get("r"), get("l")), rowFuncForLoop3))
    ->then(if_(
        eq(get("ok"), num(0)),
        if_(
            eq(get("dir"), val(Value(Direction::East))),
            rowFuncTailTrue,
            rowFuncTailFalse
        )
    ))
    ;

    Node* rowFuncBody = set("l", num(0));
    rowFuncBody
    ->then(set("r", num(7)))
    ->then(set("dir", val(Value(Direction::West))))
    ->then(set("opp", val(Value(Direction::East))))
    ->then(for_range("i", num(0), get("a"), stmt(call_internal("move", val(Value(Direction::North))))))
    ->then(stmt(call_internal("till")))
    ->then(stmt(call_internal("plant", val(Value(Entities::Cactus)))))
    ->then(for_range("i", num(0), num(7), rowFuncForLoop1))
    ->then(set("ok", num(0)))
    ->then(while_(
        land(eq(get("ok"), num(0)), lt(get("l"), get("r"))),
        rowFuncWhileLoop2
    ))
    
    ;



    
    Node* colFuncIfTrue = stmt(call_internal("swap", get("opp")));
    colFuncIfTrue
    ->then(set("ok", num(0)))
    ;

    Node* colFuncForLoop3 = stmt(call_internal("move", get("dir")));
    colFuncForLoop3
    ->then(set("m", call_internal("measure")))
    ->then(if_(
        lor(land(eq(get("dir"), val(Value(Direction::North))), gt(get("last"), get("m"))), land(eq(get("dir"), val(Value(Direction::South))), lt(get("last"), get("m")))),
        colFuncIfTrue,
        set("last", get("m"))
    ))
    ;

    Node* colFuncTailTrue = stmt(set("dir", val(Value(Direction::South))));
    colFuncTailTrue
    ->then(set("opp", val(Value(Direction::North))))
    ->then(set("r", sub(get("r"), num(1))))
    ->then(stmt(call_internal("move", get("dir"))))
    ;

    Node* colFuncTailFalse = stmt(set("dir", val(Value(Direction::North))));
    colFuncTailFalse
    ->then(set("opp", val(Value(Direction::South))))
    ->then(set("l", add(get("l"), num(1))))
    ->then(stmt(call_internal("move", get("dir"))))
    ;

    Node* colFuncWhileLoop2 = set("last", call_internal("measure"));
    colFuncWhileLoop2
    ->then(set("ok", num(1)))
    ->then(for_range("_", num(0), sub(get("r"), get("l")), colFuncForLoop3))
    ->then(if_(
        eq(get("ok"), num(0)),
        if_(
            eq(get("dir"), val(Value(Direction::North))),
            colFuncTailTrue,
            colFuncTailFalse
        )
    ))
    ;

    Node* colFuncBody = set("l", num(0));
    colFuncBody
    ->then(set("r", num(7)))
    ->then(set("dir", val(Value(Direction::North))))
    ->then(set("opp", val(Value(Direction::South))))
    ->then(for_range("i", num(0), get("a"), stmt(call_internal("move", val(Value(Direction::East))))))
    ->then(set("ok", num(0)))
    ->then(while_(
        land(eq(get("ok"), num(0)), lt(get("l"), get("r"))),
        colFuncWhileLoop2
    ))
    
    ;







    Node* program = def("row", 2, rowArgNames, rowFuncBody);
    program
    ->then(def("col", 2, rowArgNames, colFuncBody))
    ->then(for_range(
        "a",
        num(0),
        num(8),
        stmt(call_internal("spawn_drone", get("row"), get("a"), num(99999)))
    ))
    ->then(
        while_(
            gt(call_internal("num_drones"), num(1)),
            set("_wait", num(9))
        )
    )
    ->then(for_range(
        "a",
        num(0),
        num(8),
        stmt(call_internal("spawn_drone", get("col"), get("a"), num(99999)))
    ))
    ->then(
        while_(
            gt(call_internal("num_drones"), num(1)),
            set("_wait", num(9))
        )
    )
    ;

    std::cout << "Calling genOps\n";
    OpNode* ops = new OpNode;
    ops->op = op(OpType::START);
    OpNode* ptr = ops; // moving reference
    program->genOps(ptr);
    

    std::cout << "\nResolving ops:\n";
    Op* arr = nullptr;
    unsigned long long opsLen = ops->resolve(arr);
    std::cout << "Total ops len: " << opsLen << std::endl;
    for (unsigned long long i = 0; i < opsLen; i++) {
        std::cout << i << ' ' << arr[i] << '\n';
    }

    CONFIG_VERBOSE = false;
    // CONFIG_VIS = false;
    std::cout << "\n\nExecution begin\n";
    
    Global* global = new Global(arr);
    // std::cout << "\x1b[?1049h";
    global->run();
    // std::cout << "\x1b[?1049l";

    std::cout << "Execution ended, ticks = " << global->ticks << "; secs = " << std::fixed << std::setprecision(2) << (((double)global->ticks) / global->ticksPerSec) << std::endl;
    
    // std::cout << std::endl;
    // std::cout << "Construction:\n";
    // program->dump();

    delete program;
    delete global;

    std::cout << "Node count after cleanup: " << _Node_count << std::endl;

    return 0;
}

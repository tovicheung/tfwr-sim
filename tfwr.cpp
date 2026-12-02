#include <iostream>
#include <cstring>

enum InstructionType {
    IntegerLiteral,
    BinaryOp,
    Assignment,
    Lookup,
};

enum NodeType {
    Instruction,
    Expression,
};

const int NOT_FOUND = 2147483647;

enum ValueType { Int, Double, Unknown };

#define UNKNOWN Value { Unknown }

#define _inner(x) value ## x
#define _binaryNatural(thisType, _op, otherType) if (op == (#_op[0]) && type == thisType && other.type == otherType) { return Value { _inner(thisType) _op _inner(otherType) }; }

class Value {
    ValueType type;
    int valueInt;
    double valueDouble;

    public:
    Value(int value) { valueInt = value; }
    Value(double value) { valueDouble = value; }

    Value binaryOp(char op, Value other) {
        _binaryNatural(Int, +, Int)
        _binaryNatural(Int, +, Double)
        _binaryNatural(Double, +, Int)
        _binaryNatural(Double, +, Double)
        return UNKNOWN;
    }
};


struct STNode {
    char* name; // cstring
    Value data; // todo: other types
    STNode* next;

    ~STNode() {
        // delete [] name; // literals are in static storage
        delete next;
    }

    Value get(char* name) {
        if (strcmp(this->name, name) == 0) {
            return data;
        }
        if (next == nullptr) {
            return NOT_FOUND;
        }
        return next->get(name);
    }

    void set(char* name, Value value) {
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
};

class Runtime {
    STNode* symbolTable;
    unsigned long long ticks;

    public:
    Runtime() {
        symbolTable = new STNode { "@root", 0, nullptr };
        ticks = 0;
    }

    ~Runtime() {
        delete symbolTable;
    }

    void charge(unsigned long long ticksToAdd) {
        ticks += ticksToAdd;
    }

    Value varLookup(char* name) {
        return symbolTable->get(name);
    }

    void varAssign(char* name, Value value) {
        symbolTable->set(name, value);
    }

    unsigned long long getTicks() { return ticks; }
};

#define freep(ptr) if (ptr != nullptr) { delete ptr; ptr = nullptr; }

int _Node_count = 0;

class Node {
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
    char* dataStr = nullptr;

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
                case IntegerLiteral:
                    runtime->charge(0); // intentional, free
                    return Value { dataInt };
                case BinaryOp:
                    runtime->charge(1);
                    return (child1->execute(runtime)).binaryOp(dataChar, child2->execute(runtime));
            }
        } else {
            switch (itype) {
                case Assignment:
                    runtime->charge(0);
                    runtime->varAssign(dataStr, child1->execute(runtime));
            }
            if (next != nullptr) {
                next->execute(runtime);
            }
        }

        return UNKNOWN;
    }

    Node* then(Node* next) {
        this->next = next;
        return next;
    }

    void dump() {
        if (type == Expression) {
            std::cout << '('; 
            if (itype == IntegerLiteral) std::cout << dataInt;
            if (itype == BinaryOp) { child1->dump(); std::cout << dataChar; child2->dump(); }
            std::cout << ')';
        } else {
            std::cout << '\n';
        }
    }
};

Node* num(int x) {
    Node* node = new Node { Expression, IntegerLiteral };
    node->dataInt = x;
    return node;
}

Node* add(Node* left, Node* right) {
    Node* node = new Node { Expression, BinaryOp };
    node->dataChar = '+';
    node->child1 = left;
    node->child2 = right;
    return node;
}

Node* get(char* name) {
    Node* node = new Node { Instruction, Lookup };
    node->dataStr = name;
    return node;
}

Node* set(char* name, Node* data) {
    Node* node = new Node { Instruction, Assignment };
    node->dataStr = name;
    node->child1 = data;
    return node;
}

int main() {
    Node* program = set("x", add(num(3), num(9)));
    program
        ->then(set("y", add(num(9), get("x"))))
        ->then(set("z", num(5)));
    Runtime* runtime = new Runtime;

    program->execute(runtime);

    std::cout << "Tick count: " << runtime->getTicks() << std::endl;

    delete program;

    std::cout << "Node count: " << _Node_count << std::endl;

    return 0;
}

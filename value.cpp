#include <iostream>
#include "enums.cpp"

enum class ValueType { Bool, Int, Double, Func, Unknown, None, Entities, Grounds, Items, Direction };

const char* nameOfType(ValueType type) {
    switch (type) {
        case ValueType::Bool: return "Bool";
        case ValueType::Int: return "Int";
        case ValueType::Double: return "Double";
        case ValueType::Func: return "Func";
        case ValueType::Unknown: return "Unknown";
        case ValueType::None: return "None";
        case ValueType::Entities: return "Entities";
        case ValueType::Grounds: return "Grounds";
        case ValueType::Items: return "Items";
        case ValueType::Direction: return "Direction";
    }
    std::cout << "nameOfType: unknown ValueType" << std::endl;
    exit(-1);
}

#define UNKNOWN Value { }
#define FALSE Value { false }
#define TRUE Value { true }

#define _inner(x) value ## x
#define _binaryNatural(_optype, _cppop, thisType, otherType) if (op == _optype && type == ValueType::thisType && other.type == ValueType::otherType) { return Value { _inner(thisType) _cppop other._inner(otherType) }; }
#define _binaryBinary(optype, cppop, type1, type2) _binaryNatural(optype, cppop, type1, type1) _binaryNatural(optype, cppop, type1, type2) _binaryNatural(optype, cppop, type2, type1) _binaryNatural(optype, cppop, type2, type2)
#define _eqSingular(theType) if (op == OpType::EQ && type == ValueType::theType && other.type == ValueType::theType) return Value { 1 };
#define _unaryNatural(_optype, _cppop, theType) if (op == _optype && type == ValueType::theType) { return Value { _cppop _inner(theType) }; }

class Value {
    public:
    ValueType type;
    bool valueBool;
    long long valueInt;
    double valueDouble;
    unsigned long long valueFunc; // addr in instruction list
    Entities valueEntities;
    Grounds valueGrounds;
    Items valueItems;
    Direction valueDirection;

    Value() { type = ValueType::Unknown; }
    Value(bool value) { type = ValueType::Bool; valueBool = value; }
    Value(int value) { type = ValueType::Int; valueInt = value; }
    Value(long long value) { type = ValueType::Int; valueInt = value; }
    Value(double value) { type = ValueType::Double; valueDouble = value; }
    Value(unsigned long long value) { type = ValueType::Func; valueFunc = value; }
    Value(Entities value) { type = ValueType::Entities; valueEntities = value; }
    Value(Grounds value) { type = ValueType::Grounds; valueGrounds = value; }
    Value(Items value) { type = ValueType::Items; valueItems = value; }
    Value(Direction value) { type = ValueType::Direction; valueDirection = value; }

    ValueType getType() const { return type; }

    bool truth() {
        switch (type) {
            case ValueType::Unknown: return false;
            case ValueType::Bool: return valueBool;
            case ValueType::Int: return valueDouble != 0;
            case ValueType::Double: return valueInt != 0;
            case ValueType::Entities: case ValueType::Grounds: case ValueType::Items: case ValueType::Direction: return true;
        }
        return false;
    }

    Value unaryOp(OpType op) {
        // promote bool to int (Python: bool is subclass of int)
        if (type == ValueType::Bool) {
            Value conv = { static_cast<int>(valueBool) };
            return conv.unaryOp(op);
        }
        _unaryNatural(OpType::NEG, -, Int);
        _unaryNatural(OpType::NEG, -, Double);
        return UNKNOWN;
    }

    Value binaryOp(OpType op, Value other) {
        if (op == OpType::NE) {
            return Value(!binaryOp(OpType::EQ, other).truth());
        }
        if (op == OpType::LAND) {
            return Value(truth() && other.truth());
        }
        if (op == OpType::LOR) {
            return Value(truth() || other.truth());
        }
        // promote bool to int (Python: bool is subclass of int)
        if (type == ValueType::Bool) {
            Value conv = { static_cast<int>(valueBool) };
            return conv.binaryOp(op, other);
        }
        if (other.type == ValueType::Bool) {
            Value conv = { static_cast<int>(other.valueBool) };
            return binaryOp(op, conv);
        }
        _binaryBinary(OpType::ADD, +, Int, Double)
        _binaryBinary(OpType::SUB, -, Int, Double)
        _binaryBinary(OpType::MUL, *, Int, Double)
        _binaryBinary(OpType::EQ, ==, Int, Double)
        _binaryBinary(OpType::LT, <, Int, Double)
        _binaryBinary(OpType::LE, <=, Int, Double)
        _binaryBinary(OpType::GT, >, Int, Double)
        _binaryBinary(OpType::GE, >=, Int, Double)
        _binaryNatural(OpType::EQ, ==, Entities, Entities)
        _binaryNatural(OpType::EQ, ==, Grounds, Grounds)
        _binaryNatural(OpType::EQ, ==, Direction, Direction)
        _eqSingular(None)
        if (op == OpType::EQ) return FALSE;
        return UNKNOWN;
    }

    friend std::ostream& operator<<(std::ostream& os, const Value& value) {
        switch (value.type) {
            case ValueType::Bool:
                os << (value.valueBool ? "True" : "False");
                break;
            case ValueType::Int:
                os << value.valueInt;
                break;
            case ValueType::Double:
                os << value.valueDouble;
                break;
            case ValueType::Func:
                os << "<Func>";
                break;
            case ValueType::Unknown:
                os << "<Unknown>";
                break;
            case ValueType::None:
                os << "<None>";
                break;
            case ValueType::Entities:
                os << reprEntities(value.valueEntities);
                break;
            case ValueType::Grounds:
                os << reprGrounds(value.valueGrounds);
                break;
            case ValueType::Items:
                os << reprItems(value.valueItems);
                break;
            case ValueType::Direction:
                os << reprDirection(value.valueDirection);
                break;
        }
        return os;
    }

    static Value none() {
        Value v = UNKNOWN;
        v.type = ValueType::None;
        return v;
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

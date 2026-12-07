#include <iostream>
#include "enums.cpp"

enum class ValueType { Int, Double, Func, Unknown, None, Entities, Grounds, Direction };

#define UNKNOWN Value { }

#define _inner(x) value ## x
#define _binaryNatural(_opchar, _op, thisType, otherType) if (op == (#_opchar[0]) && type == ValueType::thisType && other.type == ValueType::otherType) { return Value { _inner(thisType) _op other._inner(otherType) }; }
#define _binaryBinary(opchar, op, type1, type2) _binaryNatural(opchar, op, type1, type1) _binaryNatural(opchar, op, type1, type2) _binaryNatural(opchar, op, type2, type1) _binaryNatural(opchar, op, type2, type2)
#define _eqSingular(theType) if (op == '=' && type == ValueType::theType && other.type == ValueType::theType) return Value { 1 };

class Value {
    public:
    ValueType type;
    int valueInt;
    double valueDouble;
    unsigned long long valueFunc; // addr in instruction list
    Entities valueEntities;
    Grounds valueGrounds;
    Direction valueDirection;

    Value() { type = ValueType::Unknown; }
    Value(int value) { type = ValueType::Int; valueInt = value; }
    Value(double value) { type = ValueType::Double; valueDouble = value; }
    Value(unsigned long long value) { type = ValueType::Func; valueFunc = value; }
    Value(Entities value) { type = ValueType::Entities; valueEntities = value; }
    Value(Grounds value) { type = ValueType::Grounds; valueGrounds = value; }
    Value(Direction value) { type = ValueType::Direction; valueDirection = value; }

    ValueType getType() const { return type; }

    Value binaryOp(char op, Value other) {
        _binaryBinary(+, +, Int, Double)
        _binaryBinary(-, -, Int, Double)
        _binaryBinary(*, *, Int, Double)
        _binaryBinary(=, ==, Int, Double)
        _binaryNatural(=, ==, Entities, Entities)
        _binaryNatural(=, ==, Grounds, Grounds)
        _binaryNatural(=, ==, Direction, Direction)
        _eqSingular(None)
        if (op == '=') return { 0 };
        return UNKNOWN;
    }

    friend std::ostream& operator<<(std::ostream& os, const Value& value) {
        switch (value.type) {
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

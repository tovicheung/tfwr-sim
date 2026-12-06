

enum class Entities {
    Empty,
    Apple,
    Bush,
    Cactus,
    Carrots,
    Dead_Pumpkin,
    Dinosaur,
    Grass,
    Hedge,
    Pumpkins,
    Sunflowers,
    Treasure,
};

enum class Grounds { Grassland, Soil };







enum class OpType {
    PUSH, // arg: value
    POP,

    // local vars
    GET, // arg: name
    SET, // arg: name

    // operators, no args
    ADD,
    SUB,
    MUL,
    EQ,
    NE,
    LT,
    LE,
    GT,
    GE,

    JUMP,
    JUMP_BY,
    JUMP_IF_FALSE,

    PUSH_FUNC_ADDR,

    CALL_INTERNAL, // arg: name, argc, pop args one by one from stack
    CALL, // arg: argc, pop args one by one from stack

    RET, // default is UNKNOWN which corresponds to None

    START,
    STOP,

    // below are compile-time markers, should not exist in runtime
    SECTION_BEGIN,
    SECTION_END,
};

// def my_func(): ...
// -> PUSH Value(Func, addr) SET my_func
// my_func() -> GET my_func, CALL

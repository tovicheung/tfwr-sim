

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

int idEntities(Entities e) {
    if (e == Entities::Empty) return 0;
    if (e == Entities::Apple) return 1;
    if (e == Entities::Bush) return 2;
    if (e == Entities::Cactus) return 3;
    if (e == Entities::Carrots) return 4;
    if (e == Entities::Dead_Pumpkin) return 5;
    if (e == Entities::Dinosaur) return 6;
    if (e == Entities::Grass) return 7;
    if (e == Entities::Hedge) return 8;
    if (e == Entities::Pumpkins) return 9;
    if (e == Entities::Sunflowers) return 10;
    if (e == Entities::Treasure) return 11;
    std::cout << "idEntities: unknown entity" << std::endl;
    exit(-1);
}

enum class Grounds { Grassland, Soil };

enum class Items {
    Bone,
    Cactus,
    Carrot,
    Fertilizer,
    Gold,
    Hay,
    Power,
    Pumpkin,
    Water,
    Weird_Substance,
    Wood,
};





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

#include <array>
#include <iostream>
#include <random>


std::random_device rd;
std::mt19937 gen(rd());

int randint(int a, int b) {
    std::uniform_int_distribution<int> dist(a, b);
    return dist(gen);
}

double rand(double a, double b) {
    std::uniform_real_distribution<double> dist(a, b);
    return dist(gen);
}

double randWithMean(double a, double b, double mean) {
    double mode = 3.0 * mean - a - b;
    std::array<double, 3> intervals{a, mode, b};
    std::array<double, 3> weights{0.0, 1.0, 0.0}; // Peaks at 'mode', 0 at ends

    std::piecewise_linear_distribution<double> dist(
        intervals.begin(), intervals.end(), weights.begin()
    );

    return dist(gen);
}

enum class Grounds { Grassland, Soil };

const char* reprGrounds(Grounds g) {
    if (g == Grounds::Grassland) return "Grounds.Grassland";
    if (g == Grounds::Soil) return "Grounds.Soil";
    std::cout << "reprGrounds: unknown ground" << std::endl;
    exit(-1);
}

enum class Entities {
    Empty,
    Apple,
    Bush,
    Cactus,
    Carrot,
    Dead_Pumpkin,
    Dinosaur,
    Grass,
    Hedge,
    Pumpkin,
    Sunflower,
    Treasure,
    Tree,
};

int idEntities(Entities e) {
    if (e == Entities::Empty) return 0;
    if (e == Entities::Apple) return 1;
    if (e == Entities::Bush) return 2;
    if (e == Entities::Cactus) return 3;
    if (e == Entities::Carrot) return 4;
    if (e == Entities::Dead_Pumpkin) return 5;
    if (e == Entities::Dinosaur) return 6;
    if (e == Entities::Grass) return 7;
    if (e == Entities::Hedge) return 8;
    if (e == Entities::Pumpkin) return 9;
    if (e == Entities::Sunflower) return 10;
    if (e == Entities::Treasure) return 11;
    if (e == Entities::Tree) return 12;
    std::cout << "idEntities: unknown entity" << std::endl;
    exit(-1);
}

bool entityIsPlantable(Entities e, Grounds g) {
    switch (e) {
        case Entities::Grass:
        case Entities::Bush:
        case Entities::Tree:
            return true;
        case Entities::Carrot:
        case Entities::Pumpkin:
        case Entities::Sunflower:
        case Entities::Cactus:
            return g == Grounds::Soil;
    }
    return false;
}

double genEntityGrowthDuration(Entities e) {
    switch (e) {
        case Entities::Grass: return 2.5;
        case Entities::Bush: return rand(3.2, 4.8);
        case Entities::Carrot: return rand(4.8, 7.2);
        case Entities::Tree: return rand(5.6, 8.4);
        case Entities::Pumpkin: return randWithMean(0.2, 3.8, 2.0);
        case Entities::Cactus: return 1.0;
        case Entities::Sunflower: return rand(5.6, 8.4);
        case Entities::Dinosaur: return rand(0.18, 0.22);
    }
    return 0;
}

int genCactusMeasurement() {
    return randint(0, 9);
}

const char* reprEntities(Entities e) {
    if (e == Entities::Empty) return "Entities.Empty";
    if (e == Entities::Apple) return "Entities.Apple";
    if (e == Entities::Bush) return "Entities.Bush";
    if (e == Entities::Cactus) return "Entities.Cactus";
    if (e == Entities::Carrot) return "Entities.Carrot";
    if (e == Entities::Dead_Pumpkin) return "Entities.Dead_Pumpkin";
    if (e == Entities::Dinosaur) return "Entities.Dinosaur";
    if (e == Entities::Grass) return "Entities.Grass";
    if (e == Entities::Hedge) return "Entities.Hedge";
    if (e == Entities::Pumpkin) return "Entities.Pumpkin";
    if (e == Entities::Sunflower) return "Entities.Sunflower";
    if (e == Entities::Treasure) return "Entities.Treasure";
    if (e == Entities::Tree) return "Entities.Tree";
    std::cout << "reprEntities: unknown entity" << std::endl;
    exit(-1);
}





enum class Direction { North, East, South, West };

const char* reprDirection(Direction d) {
    if (d == Direction::North) return "North";
    if (d == Direction::East) return "East";
    if (d == Direction::South) return "South";
    if (d == Direction::West) return "West";
    std::cout << "reprDirection: unknown direction" << std::endl;
    exit(-1);

}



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

const int NUM_ITEMS = 11;

const Items ITEMS[NUM_ITEMS] = {
    Items::Bone,
    Items::Cactus,
    Items::Carrot,
    Items::Fertilizer,
    Items::Gold,
    Items::Hay,
    Items::Power,
    Items::Pumpkin,
    Items::Water,
    Items::Weird_Substance,
    Items::Wood,
};

int idItems(Items item) {
    switch (item) {
        case Items::Bone: return 0;
        case Items::Cactus: return 1;
        case Items::Carrot: return 2;
        case Items::Fertilizer: return 3;
        case Items::Gold: return 4;
        case Items::Hay: return 5;
        case Items::Power: return 6;
        case Items::Pumpkin: return 7;
        case Items::Water: return 8;
        case Items::Weird_Substance: return 9;
        case Items::Wood: return 10;
    }
    std::cout << "idItems: unknown item" << std::endl;
    exit(-1);
}

const char* reprItems(Items item) {
    switch (item) {
        case Items::Bone: return "Items.Bone";
        case Items::Cactus: return "Items.Cactus";
        case Items::Carrot: return "Items.Carrot";
        case Items::Fertilizer: return "Items.Fertilizer";
        case Items::Gold: return "Items.Gold";
        case Items::Hay: return "Items.Hay";
        case Items::Power: return "Items.Power";
        case Items::Pumpkin: return "Items.Pumpkin";
        case Items::Water: return "Items.Water";
        case Items::Weird_Substance: return "Items.Weird_Substance";
        case Items::Wood: return "Items.Wood";
    }
    std::cout << "reprItems: unknown item" << std::endl;
    exit(-1);
}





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

    LAND,
    LOR,

    NEG,
    LNOT,

    JUMP,
    JUMP_BY,
    JUMP_BY_REV,
    JUMP_BY_IF_TRUE,
    JUMP_BY_IF_FALSE,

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

const char* getOpTypeRepr(OpType type) {
    switch (type) {
        case OpType::ADD: return "+";
        case OpType::SUB: return "-";
        case OpType::MUL: return "*";
        case OpType::EQ: return "==";
        case OpType::NE: return "!=";
        case OpType::LT: return "<";
        case OpType::LE: return "<=";
        case OpType::GT: return ">";
        case OpType::GE: return ">=";
        case OpType::NEG: return "-";
    }
    std::cout << "getOpTypeRepr: unknown op type" << std::endl;
    exit(-1);
}

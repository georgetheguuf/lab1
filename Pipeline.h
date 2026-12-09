#pragma once

#include "Console.h"
#include <cstdint>
#include <map>

using Id = std::uint64_t;

struct Pipe {
    std::string name;
    double length;
    int diameter;
    bool inRepair;

    static Pipe read(Console& console);
    void print(Id id) const;
};

struct Station {
    std::string name;
    int totalShops;
    int workingShops;
    int stationClass;

    static Station read(Console& console);
    void print(Id id) const;
    double idlePercent() const;
    bool changeWorkingShops(int change);
};

struct Pipeline {
    std::map<Id, Pipe> pipes;
    std::map<Id, Station> stations;
    Id nextId = 1;

    bool save(const std::string& filename) const;
    bool load(const std::string& filename);
};

#include "Pipeline.h"

#include <cmath>
#include <limits>
#include <utility>

Pipe Pipe::read(Console& console) {
    return {
        console.name("Название трубы: "),
        console.number("Длина, км: ", std::numeric_limits<double>::denorm_min(),
                       std::numeric_limits<double>::max()),
        console.number("Диаметр, мм: ", 1, std::numeric_limits<int>::max()),
        console.number("В ремонте (1 — да, 0 — нет): ", 0, 1) == 1
    };
}

void Pipe::print(Id id) const {
    std::cout << '#' << id << " Труба " << name << ", " << length << " км, "
              << diameter << " мм, " << (inRepair ? "в ремонте" : "в работе") << '\n';
}

Station Station::read(Console& console) {
    std::string name = console.name("Название КС: ");
    int total = console.number("Всего цехов: ", 1, std::numeric_limits<int>::max());
    int working = console.number("Цехов в работе: ", 0, total);
    int level = console.number("Класс станции: ", 1, std::numeric_limits<int>::max());
    return {name, total, working, level};
}

double Station::idlePercent() const {
    return 100.0 * (totalShops - workingShops) / totalShops;
}

void Station::print(Id id) const {
    std::cout << '#' << id << " КС " << name << ", в работе " << workingShops
              << '/' << totalShops << ", незадействовано " << idlePercent()
              << "%, класс " << stationClass << '\n';
}

bool Station::changeWorkingShops(int change) {
    if (change == 1 && workingShops < totalShops) {
        ++workingShops;
        return true;
    }
    if (change == -1 && workingShops > 0) {
        --workingShops;
        return true;
    }
    return false;
}

bool Pipeline::save(const std::string& filename) const {
    std::ofstream out(filename);
    out << "PIPELINE2 " << nextId << '\n'
        << std::setprecision(std::numeric_limits<double>::max_digits10);
    for (const auto& [id, pipe] : pipes) {
        out << "PIPE " << id << ' ' << std::quoted(pipe.name) << ' '
            << pipe.length << ' ' << pipe.diameter << ' ' << pipe.inRepair << '\n';
    }
    for (const auto& [id, station] : stations) {
        out << "KC " << id << ' ' << std::quoted(station.name) << ' '
            << station.totalShops << ' ' << station.workingShops << ' '
            << station.stationClass << '\n';
    }
    out.close();
    return out.good();
}

static bool readId(std::istream& in, Id& id) {
    in >> std::ws;
    return in.peek() >= '0' && in.peek() <= '9' && (in >> id) && id != 0;
}

bool Pipeline::load(const std::string& filename) {
    std::ifstream in(filename);
    std::string tag;
    if (!(in >> tag)) return false;

    Pipeline loaded;
    const bool legacy = tag != "PIPELINE2";
    if (!legacy) {
        if (!readId(in, loaded.nextId)) return false;
        tag.clear();
        in >> tag;
    }

    while (!tag.empty()) {
        Id id;
        std::string name;
        if (legacy) {
            id = loaded.nextId++;
            std::getline(in >> std::ws, name);
        } else {
            if (!readId(in, id) || id >= loaded.nextId ||
                loaded.pipes.count(id) || loaded.stations.count(id)) return false;
            in >> std::ws;
            if (in.peek() != '"' || !(in >> std::quoted(name))) return false;
        }
        if (name.find_first_not_of(" \t\r") == std::string::npos ||
            name.find_first_of("\r\n") != std::string::npos ||
            name.find('\0') != std::string::npos) return false;

        if (tag == "PIPE") {
            Pipe pipe{name, 0, 0, false};
            int repair;
            if (!(in >> pipe.length >> pipe.diameter >> repair) ||
                !std::isfinite(pipe.length) || pipe.length <= 0 ||
                pipe.diameter <= 0 || (repair != 0 && repair != 1)) return false;
            pipe.inRepair = repair == 1;
            loaded.pipes.emplace(id, pipe);
        } else if (tag == "KC") {
            Station station{name, 0, 0, 0};
            if (!(in >> station.totalShops >> station.workingShops >> station.stationClass) ||
                station.totalShops <= 0 || station.workingShops < 0 ||
                station.workingShops > station.totalShops || station.stationClass <= 0) return false;
            loaded.stations.emplace(id, station);
        } else {
            return false;
        }
        tag.clear();
        in >> tag;
    }

    if (!in.eof() || in.bad()) return false;
    *this = std::move(loaded);
    return true;
}

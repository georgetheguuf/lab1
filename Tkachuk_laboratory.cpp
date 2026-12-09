#include "Pipeline.h"

#include <algorithm>
#include <filesystem>
#include <limits>
#include <set>
#include <vector>

using namespace std;

template <typename Object, typename Predicate>
vector<Id> showMatches(const map<Id, Object>& objects, Predicate matches) {
    vector<Id> ids;
    for (const auto& [id, object] : objects) {
        if (matches(object)) {
            object.print(id);
            ids.push_back(id);
        }
    }
    if (ids.empty()) cout << "Объекты не найдены.\n";
    return ids;
}

vector<Id> findPipes(Console& console, const Pipeline& pipeline) {
    int filter = console.number("Трубы: 0 — все, 1 — название, 2 — ремонт: ", 0, 2);
    if (filter == 1) {
        string query = console.name("Часть названия (с учётом регистра): ");
        return showMatches(pipeline.pipes, [&](const Pipe& pipe) {
            return pipe.name.find(query) != string::npos;
        });
    }
    if (filter == 2) {
        bool inRepair = console.number("В ремонте (1 — да, 0 — нет): ", 0, 1) == 1;
        return showMatches(pipeline.pipes, [&](const Pipe& pipe) {
            return pipe.inRepair == inRepair;
        });
    }
    return showMatches(pipeline.pipes, [](const Pipe&) { return true; });
}

void findStations(Console& console, const Pipeline& pipeline) {
    int filter = console.number("КС: 1 — название, 2 — процент незадействованных цехов: ", 1, 2);
    if (filter == 1) {
        string query = console.name("Часть названия (с учётом регистра): ");
        showMatches(pipeline.stations, [&](const Station& station) {
            return station.name.find(query) != string::npos;
        });
    } else {
        double minimum = console.number("Процент от: ", 0.0, 100.0);
        double maximum = console.number("Процент до: ", minimum, 100.0);
        showMatches(pipeline.stations, [&](const Station& station) {
            double percent = station.idlePercent();
            return percent >= minimum && percent <= maximum;
        });
    }
}

void editPipes(Console& console, Pipeline& pipeline, const vector<Id>& ids, bool batch = true) {
    if (ids.empty()) {
        console.log("Пакетная операция: нет подходящих труб");
        return;
    }
    int selection = batch ? console.number("0 — отмена, 1 — все найденные, 2 — выбрать ID: ", 0, 2) : 1;
    if (selection == 0) return;
    vector<Id> selected = ids;
    if (selection == 2) {
        selected.clear();
        while (true) {
            istringstream input(console.line("Введите ID через пробел (пустая строка — отмена): "));
            if ((input >> ws).eof()) return;
            set<Id> chosen;
            while (input.peek() >= '0' && input.peek() <= '9') {
                Id id;
                if (!(input >> id) || !binary_search(ids.begin(), ids.end(), id)) break;
                chosen.insert(id);
                if (input.eof() || (input >> ws).eof()) {
                    selected.assign(chosen.begin(), chosen.end());
                    break;
                }
            }
            if (!selected.empty()) break;
            console.invalid();
        }
    }

    int action = console.number("0 — отмена, 1 — в ремонт, 2 — в работу, 3 — удалить: ", 0, 3);
    if (action == 0) return;
    if (action == 3 && console.number("Подтвердить удаление (1 — да, 0 — нет): ", 0, 1) == 0) return;

    for (Id id : selected) {
        string label = "Труба #" + to_string(id);
        if (action == 3) {
            pipeline.pipes.erase(id);
            console.log(label + " удалена");
        } else {
            pipeline.pipes.at(id).inRepair = action == 1;
            console.log(label + (action == 1 ? " переведена в ремонт" : " введена в работу"));
        }
    }
    console.result("Обработано труб: " + to_string(selected.size()));
}

void editStation(Console& console, Pipeline& pipeline) {
    if (showMatches(pipeline.stations, [](const Station&) { return true; }).empty()) return;
    Id id = console.number("ID станции (0 — отмена): ", Id{0}, numeric_limits<Id>::max());
    if (id == 0) return;
    auto found = pipeline.stations.find(id);
    if (found == pipeline.stations.end()) {
        console.result("КС с таким ID не найдена.");
        return;
    }
    int action = console.number("0 — отмена, 1 — запустить цех, 2 — остановить цех, 3 — удалить КС: ", 0, 3);
    if (action == 0) return;
    string label = "КС #" + to_string(id);
    if (action == 3) {
        if (console.number("Подтвердить удаление (1 — да, 0 — нет): ", 0, 1) == 1) {
            pipeline.stations.erase(found);
            console.result(label + " удалена.");
        }
        return;
    }
    if (found->second.changeWorkingShops(action == 1 ? 1 : -1)) {
        console.result(label + (action == 1 ? ": цех запущен." : ": цех остановлен."));
    } else {
        console.result(label + (action == 1 ? ": все цеха уже работают." : ": нет работающих цехов."));
    }
}

void transfer(Console& console, Pipeline& pipeline, bool saving) {
    string filename = console.name(saving ? "Имя файла для сохранения: " : "Имя файла для загрузки: ");
    error_code error;
    if (filesystem::equivalent(filename, "lab2-actions.log", error)) {
        console.result("Файл журнала зарезервирован.");
        return;
    }
    if (saving) {
        console.result(pipeline.save(filename) ? "Данные сохранены." : "Ошибка сохранения.");
    } else {
        console.result(pipeline.load(filename) ? "Данные загружены." : "Ошибка загрузки.");
    }
}

void run(Console& console) {
    Pipeline pipeline;
    while (true) {
        cout << "\n1. Добавить трубу       2. Добавить КС\n"
                "3. Просмотреть всё      4. Редактировать или удалить трубу по ID\n"
                "5. Редактировать КС     6. Сохранить\n"
                "7. Загрузить            8. Найти и пакетно обработать трубы\n"
                "9. Найти КС             0. Выход\n";
        int action = console.number("Выберите действие: ", 0, 9);
        if ((action == 1 || action == 2) && pipeline.nextId == numeric_limits<Id>::max()) {
            console.result("Свободные ID закончились.");
            continue;
        }

        switch (action) {
        case 0:
            return;
        case 1: {
            Pipe pipe = Pipe::read(console);
            Id id = pipeline.nextId++;
            pipeline.pipes.emplace(id, pipe);
            console.result("Добавлена труба #" + to_string(id));
            break;
        }
        case 2: {
            Station station = Station::read(console);
            Id id = pipeline.nextId++;
            pipeline.stations.emplace(id, station);
            console.result("Добавлена КС #" + to_string(id));
            break;
        }
        case 3:
            cout << "Трубы\n";
            showMatches(pipeline.pipes, [](const Pipe&) { return true; });
            cout << "КС\n";
            showMatches(pipeline.stations, [](const Station&) { return true; });
            break;
        case 4: {
            if (showMatches(pipeline.pipes, [](const Pipe&) { return true; }).empty()) break;
            Id id = console.number("ID трубы (0 — отмена): ", Id{0}, numeric_limits<Id>::max());
            if (id == 0) break;
            if (pipeline.pipes.count(id)) editPipes(console, pipeline, {id}, false);
            else console.result("Труба с таким ID не найдена.");
            break;
        }
        case 5:
            editStation(console, pipeline);
            break;
        case 6:
        case 7:
            transfer(console, pipeline, action == 6);
            break;
        case 8:
            editPipes(console, pipeline, findPipes(console, pipeline));
            break;
        case 9:
            findStations(console, pipeline);
            break;
        }
    }
}

int main() {
    Console console;
    if (!console.ready()) {
        cerr << "Не удалось открыть lab2-actions.log для записи.\n";
        return 1;
    }
    try {
        console.log("Начало сеанса");
        try {
            run(console);
        } catch (const EndOfInput&) {
            cout << '\n';
        }
        console.log("Конец сеанса");
    } catch (const ios_base::failure& error) {
        cerr << error.what() << '\n';
        return 1;
    }
}

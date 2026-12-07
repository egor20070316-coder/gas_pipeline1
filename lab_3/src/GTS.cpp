#define NOMINMAX
#include <windows.h>
#include <filesystem>
#include <fstream>
#include <limits>
#include <queue>
#include <set>
#include <algorithm>
#include <vector>
#include "GTS.h"
#include "utils.h"

using namespace std;

template<typename Object, typename Value>
using Filter = bool (*)(const Object&, const Value&);

template<typename Object, typename Value>
set<int> FindByFilter(const unordered_map<int, Object>& objects,
                     Filter<Object, Value> check, const Value& value)
{
    set<int> found;
    for (const auto& [id, object] : objects)
        if (check(object, value))
            found.insert(id);
    return found;
}

template<typename Object>
bool CheckName(const Object& object, const string& name)
{
    return object.getName().find(name) != string::npos;
}

bool CheckRepair(const Pipe& pipe, const bool& inRepair)
{
    return pipe.isInRepair() == inRepair;
}

bool CheckIdle(const CS& station, const double& percent)
{
    return station.getIdlePercent() >= percent;
}

template<typename Object>
void PrintFound(const unordered_map<int, Object>& objects, const set<int>& found)
{
    Report("Найдено объектов: " + to_string(found.size()));
    for (int id : found)
    {
        cout << objects.at(id) << '\n';
        cerr << "Найден ID " << id << '\n';
    }
}

set<int> SelectIds(const set<int>& found)
{
    Prompt("1 — выбрать все найденные, 2 — выбрать по ID: ");
    if (GetCorrectNumber(1, 2) == 1)
        return found;
    set<int> selected;
    while (true)
    {
        Prompt("ID объекта (0 — закончить выбор): ");
        int id = GetCorrectNumber(0, numeric_limits<int>::max() - 1);
        if (id == 0)
            return selected;
        if (!found.contains(id))
            Report("Этого ID нет среди найденных объектов.");
        else if (!selected.insert(id).second)
            Report("Этот ID уже выбран.");
    }
}

void GTS::AddPipe(const Pipe& pipe)
{
    if (pipe.getId() > 0 && pipes.emplace(pipe.getId(), pipe).second)
        Report("Добавлена труба ID " + to_string(pipe.getId()));
    else
        Report("Не удалось добавить трубу с этим ID.");
}

void GTS::AddCS(const CS& station)
{
    if (station.getId() > 0 && stations.emplace(station.getId(), station).second)
        Report("Добавлена КС ID " + to_string(station.getId()));
    else
        Report("Не удалось добавить КС с этим ID.");
}

void GTS::PrintAll() const
{
    Report("Трубы: " + to_string(pipes.size()));
    for (const auto& [id, pipe] : pipes)
        cout << pipe << '\n';
    Report("Компрессорные станции: " + to_string(stations.size()));
    for (const auto& [id, station] : stations)
        cout << station << '\n';
    Report("Соединения: " + to_string(connections.size()));
    for (const auto& [pipeId, connection] : connections)
        Report("КС " + to_string(connection.fromId) + " -> КС " + to_string(connection.toId) +
               " (труба ID " + to_string(pipeId) + ")");
}

void GTS::ConnectStations()
{
    if (stations.size() < 2)
    {
        Report("Для соединения нужны две компрессорные станции.");
        return;
    }

    Prompt("ID КС входа: ");
    int fromId = GetCorrectNumber(1, numeric_limits<int>::max() - 1);
    Prompt("ID КС выхода: ");
    int toId = GetCorrectNumber(1, numeric_limits<int>::max() - 1);
    if (!stations.contains(fromId) || !stations.contains(toId))
    {
        Report("КС с указанным ID не найдена.");
        return;
    }
    if (fromId == toId)
    {
        Report("Выберите две разные КС.");
        return;
    }

    int diameter = Pipe::ReadDiameter(cin);
    int pipeId = 0;
    for (const auto& [id, pipe] : pipes)
    {
        if (pipe.getDiameter() == diameter && !connections.contains(id))
        {
            pipeId = id;
            break;
        }
    }
    if (pipeId == 0)
    {
        Report("Свободной трубы такого диаметра нет. Создаём новую трубу.");
        Pipe pipe;
        pipe.Read(cin, diameter);
        AddPipe(pipe);
        pipeId = pipe.getId();
    }

    connections.emplace(pipeId, Connection{fromId, toId});
    Report("КС " + to_string(fromId) + " -> КС " + to_string(toId) +
           " (труба ID " + to_string(pipeId) + ")");
}

void GTS::TopologicalSort() const
{
    if (stations.empty())
    {
        Report("Компрессорные станции ещё не добавлены.");
        return;
    }

    map<int, int> incomingCount;
    unordered_map<int, vector<int>> outgoing;
    for (const auto& [id, station] : stations)
        incomingCount[id] = 0;
    for (const auto& [pipeId, connection] : connections)
    {
        outgoing[connection.fromId].push_back(connection.toId);
        ++incomingCount[connection.toId];
    }

    queue<int> ready;
    for (const auto& [id, count] : incomingCount)
        if (count == 0)
            ready.push(id);

    // Убираем станции без входящих труб и уменьшаем счётчики их соседей.
    vector<int> order;
    while (!ready.empty())
    {
        int id = ready.front();
        ready.pop();
        order.push_back(id);
        for (int neighborId : outgoing[id])
            if (--incomingCount[neighborId] == 0)
                ready.push(neighborId);
    }

    if (order.size() != stations.size())
    {
        Report("В сети есть цикл. Топологическая сортировка невозможна.");
        return;
    }

    string result = "Топологический порядок КС: " + to_string(order.front());
    for (size_t i = 1; i < order.size(); ++i)
        result += " -> " + to_string(order[i]);
    Report(result);
}

void GTS::SearchEditPipes()
{
    if (pipes.empty())
    {
        Report("Трубы ещё не добавлены.");
        return;
    }
    Prompt("Поиск труб: 1 — по названию, 2 — по ремонту, 3 — все: ");
    int filter = GetCorrectNumber(1, 3);
    set<int> found;
    if (filter == 2)
    {
        Prompt("В ремонте (1 — да, 0 — нет): ");
        bool inRepair = GetCorrectNumber(0, 1) == 1;
        found = FindByFilter(pipes, CheckRepair, inRepair);
    }
    else
    {
        string name;
        if (filter == 1)
            name = ReadText(cin, "Название или его часть: ");
        found = FindByFilter(pipes, CheckName<Pipe>, name);
    }
    PrintFound(pipes, found);
    if (found.empty())
        return;
    Prompt("1 — отправить в ремонт, 2 — вернуть в работу, 3 — удалить, 0 — назад: ");
    int action = GetCorrectNumber(0, 3);
    if (action == 0)
        return;
    set<int> selected = SelectIds(found);
    for (int id : selected)
    {
        if (action == 3)
        {
            connections.erase(id);
            pipes.erase(id);
            cerr << "Удалена труба ID " << id << '\n';
        }
        else
        {
            pipes.at(id).setRepair(action == 1);
            cerr << "Труба ID " << id << ": в ремонте = " << (action == 1) << '\n';
        }
    }
    Report("Обработано труб: " + to_string(selected.size()));
}

void GTS::SearchEditCS()
{
    if (stations.empty())
    {
        Report("Компрессорные станции ещё не добавлены.");
        return;
    }
    Prompt("Поиск КС: 1 — по названию, 2 — по проценту простаивающих цехов, 3 — все: ");
    int filter = GetCorrectNumber(1, 3);
    set<int> found;
    if (filter == 2)
    {
        Prompt("Минимальный процент простаивающих цехов (0..100): ");
        double percent = GetCorrectNumber(0.0, 100.0);
        found = FindByFilter(stations, CheckIdle, percent);
    }
    else
    {
        string name;
        if (filter == 1)
            name = ReadText(cin, "Название или его часть: ");
        found = FindByFilter(stations, CheckName<CS>, name);
    }
    PrintFound(stations, found);
    if (found.empty())
        return;
    Prompt("1 — запустить цех, 2 — остановить цех, 3 — удалить КС, 0 — назад: ");
    int action = GetCorrectNumber(0, 3);
    if (action == 0)
        return;
    set<int> selected = SelectIds(found);
    for (int id : selected)
    {
        string prefix = "КС ID " + to_string(id) + ": ";
        if (action == 3)
        {
            stations.erase(id);
            Report(prefix + "удалена.");
        }
        else if (action == 1)
            Report(prefix + (stations.at(id).startWorkshop() ? "цех запущен." : "все цеха уже работают."));
        else
            Report(prefix + (stations.at(id).stopWorkshop() ? "цех остановлен." : "все цеха уже остановлены."));
    }
    if (action == 3)
        erase_if(connections, [&selected](const auto& entry) {
            const Connection& connection = entry.second;
            return selected.contains(connection.fromId) || selected.contains(connection.toId);
        });
    Report("Обработано КС: " + to_string(selected.size()));
}

template<typename Object>
void SaveObjects(ostream& file, const unordered_map<int, Object>& objects)
{
    file << objects.size() << '\n';
    for (const auto& [id, object] : objects)
        object.save(file);
}

void GTS::SaveAll(const string& filename) const
{
    filesystem::path path(u8string(filename.begin(), filename.end()));
    filesystem::path directory = path.has_parent_path() ? path.parent_path() : L".";
    wchar_t temporary[MAX_PATH];
    if (!GetTempFileNameW(directory.c_str(), L"lab", 0, temporary))
    {
        Report("Не удалось создать файл для сохранения: " + filename);
        return;
    }
    ofstream file{filesystem::path(temporary)};
    file << "PIPELINE_LAB3\n" << Pipe::GetNextId() << '\n' << CS::GetNextId() << '\n';
    SaveObjects(file, pipes);
    SaveObjects(file, stations);
    file << connections.size() << '\n';
    for (const auto& [pipeId, connection] : connections)
        file << pipeId << '\n' << connection.fromId << '\n' << connection.toId << '\n';
    file.close();
    if (!file || !MoveFileExW(temporary, path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
    {
        DeleteFileW(temporary);
        Report("Ошибка сохранения: " + filename);
        return;
    }
    Report("Данные сохранены: " + filename);
}

template<typename Object>
bool LoadObjects(istream& file, unordered_map<int, Object>& objects, int nextId)
{
    int count;
    if (!ReadValue(file, count) || count < 0 || count >= nextId)
        return false;
    for (int i = 0; i < count; ++i)
    {
        Object object;
        if (!object.load(file) || object.getId() >= nextId ||
            !objects.emplace(object.getId(), object).second)
            return false;
    }
    return true;
}

void GTS::LoadAll(const string& filename)
{
    ifstream file{filesystem::path(u8string(filename.begin(), filename.end()))};
    if (!file)
    {
        Report("Не удалось открыть файл: " + filename);
        return;
    }
    string header;
    int nextPipeId, nextStationId;
    unordered_map<int, Pipe> loadedPipes;
    unordered_map<int, CS> loadedStations;
    if (!getline(file, header) || (header != "PIPELINE_LAB2" && header != "PIPELINE_LAB3") ||
        !ReadValue(file, nextPipeId) || nextPipeId < 1 ||
        !ReadValue(file, nextStationId) || nextStationId < 1 ||
        !LoadObjects(file, loadedPipes, nextPipeId) ||
        !LoadObjects(file, loadedStations, nextStationId))
    {
        Report("Ошибка формата файла: " + filename);
        return;
    }

    map<int, Connection> loadedConnections;
    if (header == "PIPELINE_LAB3")
    {
        int count;
        if (!ReadValue(file, count) || count < 0 || static_cast<size_t>(count) > loadedPipes.size())
        {
            Report("Ошибка формата файла: " + filename);
            return;
        }
        for (int i = 0; i < count; ++i)
        {
            int pipeId;
            Connection connection;
            if (!ReadValue(file, pipeId) || !loadedPipes.contains(pipeId) ||
                !Pipe::IsValidDiameter(loadedPipes.at(pipeId).getDiameter()) ||
                !ReadValue(file, connection.fromId) || !loadedStations.contains(connection.fromId) ||
                !ReadValue(file, connection.toId) || !loadedStations.contains(connection.toId) ||
                connection.fromId == connection.toId || !loadedConnections.emplace(pipeId, connection).second)
            {
                Report("Ошибка формата файла: " + filename);
                return;
            }
        }
    }

    if (!(file >> ws).eof() || file.bad())
    {
        Report("Ошибка формата файла: " + filename);
        return;
    }
    pipes.swap(loadedPipes);
    stations.swap(loadedStations);
    connections.swap(loadedConnections);
    Pipe::SetNextId(max(Pipe::GetNextId(), nextPipeId));
    CS::SetNextId(max(CS::GetNextId(), nextStationId));
    Report("Данные загружены: " + filename);
}

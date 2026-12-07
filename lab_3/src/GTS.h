#pragma once
#include <map>
#include <string>
#include <unordered_map>
#include "Pipe.h"
#include "CS.h"

using namespace std;

class GTS
{
private:
    struct Connection
    {
        int fromId;
        int toId;
    };

    unordered_map<int, Pipe> pipes;
    unordered_map<int, CS> stations;
    map<int, Connection> connections; // ID трубы -> две КС

public:
    void AddPipe(const Pipe& pipe);
    void AddCS(const CS& station);
    void PrintAll() const;
    void ConnectStations();
    void TopologicalSort() const;
    void SearchEditPipes();
    void SearchEditCS();
    void SaveAll(const string& filename) const;
    void LoadAll(const string& filename);
};

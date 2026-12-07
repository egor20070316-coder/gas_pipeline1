#pragma once
#include <iostream>
#include <string>

using namespace std;

class CS
{
private:
    int id = 0;
    string name;
    int workshopCount = 1;
    int workingCount = 0;
    int efficiencyClass = 1;
    static int nextId;

public:
    CS() = default;

    int getId() const { return id; }
    const string& getName() const { return name; }
    double getIdlePercent() const;
    bool startWorkshop();
    bool stopWorkshop();

    static int GetNextId() { return nextId; }
    static void SetNextId(int value);

    void save(ostream& out) const;
    bool load(istream& in);

    friend ostream& operator<<(ostream& out, const CS& station);
    friend istream& operator>>(istream& in, CS& station);
};

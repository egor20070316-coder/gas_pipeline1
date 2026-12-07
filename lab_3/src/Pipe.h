#pragma once
#include <iostream>
#include <string>

using namespace std;

class Pipe
{
private:
    int id = 0;
    string name;
    double length = 1.0;
    int diameter = 1;
    bool inRepair = false;
    static int nextId;

public:
    Pipe() = default;

    int getId() const { return id; }
    const string& getName() const { return name; }
    int getDiameter() const { return diameter; }
    bool isInRepair() const { return inRepair; }
    void setRepair(bool value) { inRepair = value; }

    static int GetNextId() { return nextId; }
    static void SetNextId(int value);
    static bool IsValidDiameter(int diameter);
    static int ReadDiameter(istream& in);

    void Read(istream& in, int chosenDiameter = 0);
    void save(ostream& out) const;
    bool load(istream& in);

    friend ostream& operator<<(ostream& out, const Pipe& pipe);
    friend istream& operator>>(istream& in, Pipe& pipe);
};

#include "Pipe.h"
#include "utils.h"
#include <limits>
#include <stdexcept>

int Pipe::nextId = 1;

void Pipe::SetNextId(int value)
{
    if (value < 1)
        throw invalid_argument("Следующий ID трубы должен быть положительным.");
    nextId = value;
}

bool Pipe::IsValidDiameter(int diameter)
{
    return diameter == 500 || diameter == 700 || diameter == 1000 || diameter == 1400;
}

int Pipe::ReadDiameter(istream& in)
{
    while (true)
    {
        Prompt("Диаметр трубы (500, 700, 1000 или 1400 мм): ");
        int diameter = GetCorrectNumber(500, 1400, in);
        if (IsValidDiameter(diameter))
            return diameter;
        Report("Выберите один из указанных диаметров.");
    }
}

void Pipe::Read(istream& in, int chosenDiameter)
{
    if (nextId == numeric_limits<int>::max())
        throw overflow_error("Свободные ID труб закончились.");

    Pipe entered;
    entered.name = ReadText(in, "Название трубы (км отметка): ");
    Prompt("Длина трубы, км: ");
    entered.length = GetCorrectNumber<double>(numeric_limits<double>::min(),
                                              numeric_limits<double>::max(), in);
    entered.diameter = chosenDiameter == 0 ? ReadDiameter(in) : chosenDiameter;
    Prompt("В ремонте (1 — да, 0 — нет): ");
    entered.inRepair = GetCorrectNumber(0, 1, in) == 1;
    entered.id = nextId++;
    *this = entered;
}

istream& operator>>(istream& in, Pipe& pipe)
{
    pipe.Read(in);
    return in;
}

ostream& operator<<(ostream& out, const Pipe& pipe)
{
    return out << "Труба ID " << pipe.id << "\nНазвание: " << pipe.name
               << "\nДлина: " << pipe.length << " км\nДиаметр: " << pipe.diameter
               << " мм\nВ ремонте: " << (pipe.inRepair ? "да" : "нет") << '\n';
}

void Pipe::save(ostream& out) const
{
    const auto previousPrecision = out.precision(numeric_limits<double>::max_digits10);
    out << id << '\n' << name << '\n' << length << '\n'
        << diameter << '\n' << int(inRepair) << '\n';
    out.precision(previousPrecision);
}

bool Pipe::load(istream& in)
{
    Pipe loaded;
    int repairFlag;
    if (!ReadValue(in, loaded.id) || loaded.id < 1 ||
        loaded.id == numeric_limits<int>::max() ||
        !ReadName(in, loaded.name) ||
        !ReadValue(in, loaded.length) || loaded.length <= 0 ||
        !ReadValue(in, loaded.diameter) || loaded.diameter < 1 ||
        !ReadValue(in, repairFlag) || (repairFlag != 0 && repairFlag != 1))
        return false;
    loaded.inRepair = repairFlag == 1;
    *this = loaded;
    return true;
}

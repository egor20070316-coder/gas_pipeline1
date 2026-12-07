#include "CS.h"
#include "utils.h"
#include <limits>
#include <stdexcept>

int CS::nextId = 1;

void CS::SetNextId(int value)
{
    if (value < 1)
        throw invalid_argument("Следующий ID КС должен быть положительным.");
    nextId = value;
}

istream& operator>>(istream& in, CS& station)
{
    if (CS::nextId == numeric_limits<int>::max())
        throw overflow_error("Свободные ID КС закончились.");

    CS entered;
    entered.name = ReadText(in, "Название КС: ");
    Prompt("Общее число цехов: ");
    entered.workshopCount = GetCorrectNumber(1, numeric_limits<int>::max(), in);
    Prompt("Число работающих цехов: ");
    entered.workingCount = GetCorrectNumber(0, entered.workshopCount, in);
    Prompt("Класс станции: ");
    entered.efficiencyClass = GetCorrectNumber(1, numeric_limits<int>::max(), in);
    entered.id = CS::nextId++;
    station = entered;
    return in;
}

ostream& operator<<(ostream& out, const CS& station)
{
    return out << "КС ID " << station.id << "\nНазвание: " << station.name
               << "\nЦехов в работе: " << station.workingCount << " из "
               << station.workshopCount << "\nНезадействованные цеха: "
               << station.getIdlePercent() << "%\nКласс: " << station.efficiencyClass << '\n';
}

double CS::getIdlePercent() const
{
    return 100.0 * (workshopCount - workingCount) / workshopCount;
}

bool CS::startWorkshop()
{
    if (workingCount == workshopCount)
        return false;
    ++workingCount;
    return true;
}

bool CS::stopWorkshop()
{
    if (workingCount == 0)
        return false;
    --workingCount;
    return true;
}

void CS::save(ostream& out) const
{
    out << id << '\n' << name << '\n' << workshopCount << '\n'
        << workingCount << '\n' << efficiencyClass << '\n';
}

bool CS::load(istream& in)
{
    CS loaded;
    if (!ReadValue(in, loaded.id) || loaded.id < 1 ||
        loaded.id == numeric_limits<int>::max() ||
        !ReadName(in, loaded.name) ||
        !ReadValue(in, loaded.workshopCount) || loaded.workshopCount < 1 ||
        !ReadValue(in, loaded.workingCount) || loaded.workingCount < 0 ||
        loaded.workingCount > loaded.workshopCount ||
        !ReadValue(in, loaded.efficiencyClass) || loaded.efficiencyClass < 1)
        return false;
    *this = loaded;
    return true;
}

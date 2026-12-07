#pragma once
#include <iostream>

#define INPUT_LINE(in, str) getline(in>>std::ws, str); \
						std::cerr << str << std::endl

#define PRINT_PARAM(out, x) out<< #x << "=" << x << std::endl

class redirect_output_wrapper
{
    std::ostream& stream;
    std::streambuf* const old_buf;
public:
	redirect_output_wrapper(std::ostream& src)
		:old_buf(src.rdbuf()), stream(src)
    {
    }

    ~redirect_output_wrapper() {
		stream.rdbuf(old_buf);
    }
	void redirect (std::ostream& dest)
	{
		stream.rdbuf(dest.rdbuf());
	}
};



// Макросы и redirect_output_wrapper выше взяты из https://github.com/papilinatm/cpp_lessons_2020/blob/master/cpp_lessons/utils.h
#include <cmath>
#include <sstream>
#include <stdexcept>
#include <string>

using namespace std;

inline void Prompt(const string& text)
{
    cout << text;
    cerr << text;
}

inline void Report(const string& text)
{
    cout << text << '\n';
    cerr << text << '\n';
}

template<typename T>
bool ParseNumber(const string& line, T& value)
{
    istringstream input(line);
    char extra;
    return (input >> value) && !(input >> extra) && isfinite(value);
}

template<typename T>
bool ReadValue(istream& in, T& value)
{
    string line;
    return getline(in, line) && ParseNumber(line, value);
}

inline bool ReadName(istream& in, string& name)
{
    return getline(in, name) && name.find_first_not_of(" \t\r") != string::npos;
}

template<typename T>
T GetCorrectNumber(T min, T max, istream& in = cin)
{
    T x;
    string line;
    while (true)
    {
        if (!getline(in, line))
            throw runtime_error("Ввод завершён.");
        if (ParseNumber(line, x) && x >= min && x <= max)
            break;
        cerr << "Ошибочный ввод: " << line << endl;
        Prompt("Введите число от " + to_string(min) + " до " + to_string(max) + ": ");
    }
    std::cerr << x << std::endl;
    return x;
}

inline string ReadText(istream& in, const string& prompt)
{
    Prompt(prompt);
    string text;
    INPUT_LINE(in, text);
    if (!in)
        throw runtime_error("Ввод завершён.");
    return text;
}

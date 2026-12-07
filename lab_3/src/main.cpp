#define NOMINMAX
#include <windows.h>
#include <fcntl.h>
#include <io.h>
#include <filesystem>
#include <format>
#include <fstream>
#include "GTS.h"
#include "utils.h"

using namespace std;
namespace fs = std::filesystem;

void PrintMenu()
{
    cout << "\n1. Добавить трубу\n"
         << "2. Добавить компрессорную станцию\n"
         << "3. Показать все объекты\n"
         << "4. Найти и изменить трубы\n"
         << "5. Найти и изменить КС\n"
         << "6. Сохранить в файл\n"
         << "7. Загрузить из файла\n"
         << "8. Соединить КС трубой\n"
         << "9. Топологическая сортировка КС\n"
         << "0. Выход\n";
    Prompt("Действие: ");
}

enum class FileAction { Save, Load };

string DataFile(const fs::path& directory, FileAction action)
{
    string name = ReadText(cin, action == FileAction::Save
        ? "Имя файла для сохранения (.txt): " : "Имя файла для загрузки: ");
    fs::path path = u8string(name.begin(), name.end());
    if (!path.has_parent_path() && !path.has_root_name())
        path = directory / path;
    if (path.has_filename() && path.filename() != L"." && path.filename() != L".." &&
        _wcsicmp(path.extension().c_str(), L".txt") != 0)
    {
        fs::path txt = path;
        txt.replace_extension(L".txt");
        std::error_code error;
        if (action == FileAction::Save ||
            (path.extension().empty() && fs::is_regular_file(txt, error)) ||
            !fs::exists(path, error))
            path = txt;
    }
    auto fullName = path.u8string();
    return string(fullName.begin(), fullName.end());
}

void Run(const fs::path& dataDir)
{
    GTS pipeline;
    while (true)
    {
        PrintMenu();
        switch (GetCorrectNumber(0, 9))
        {
        case 1:
        {
            Pipe pipe;
            cin >> pipe;
            pipeline.AddPipe(pipe);
            break;
        }
        case 2:
        {
            CS station;
            cin >> station;
            pipeline.AddCS(station);
            break;
        }
        case 3: pipeline.PrintAll(); break;
        case 4: pipeline.SearchEditPipes(); break;
        case 5: pipeline.SearchEditCS(); break;
        case 6: pipeline.SaveAll(DataFile(dataDir, FileAction::Save)); break;
        case 7: pipeline.LoadAll(DataFile(dataDir, FileAction::Load)); break;
        case 8: pipeline.ConnectStations(); break;
        case 9: pipeline.TopologicalSort(); break;
        case 0: Report("Работа завершена."); return;
        }
    }
}

fs::path ProgramDirectory()
{
    wstring path(32768, L'\0');
    DWORD size = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
    if (size == 0 || size >= path.size())
        throw runtime_error("Не удалось определить папку программы.");
    path.resize(size);
    fs::path directory = fs::path(path).parent_path();

    if (_wcsicmp(directory.filename().c_str(), L"logs") == 0 &&
        fs::is_regular_file(directory.parent_path() / L"lab_3.exe"))
        return directory.parent_path();
    return directory;
}

bool IsLogInput(const fs::path& logDir)
{
    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    if (GetFileType(input) != FILE_TYPE_DISK)
        return false;

    wstring name(32768, L'\0');
    DWORD length = GetFinalPathNameByHandleW(input, name.data(),
        static_cast<DWORD>(name.size()), FILE_NAME_OPENED);
    if (length == 0 || length >= name.size())
        return false;
    name.resize(length);
    fs::path file(name);
    if (_wcsicmp(file.extension().c_str(), L".txt") != 0)
        return false;

    error_code error;
    return _wcsnicmp(file.filename().c_str(), L"log_", 4) == 0 ||
           fs::equivalent(file.parent_path(), logDir, error);
}

int ShowLog()
{

    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
    char buffer[8192];
    while (cin && cout)
    {
        cin.read(buffer, sizeof(buffer));
        cout.write(buffer, cin.gcount());
    }
    cout.flush();
    return cin.eof() && !cin.bad() && cout ? 0 : 1;
}

fs::path OpenLog(const fs::path& directory, ofstream& log)
{
    fs::create_directories(directory);
    SYSTEMTIME now;
    GetLocalTime(&now);
    string stamp = format("log_{:04}-{:02}-{:02}_{:02}-{:02}-{:02}_{:03}",
        now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute, now.wSecond, now.wMilliseconds);
    for (int i = 0; ; ++i)
    {
        string suffix = i == 0 ? "" : "_" + to_string(i);
        fs::path path = directory / (stamp + suffix + ".txt");

        HANDLE handle = CreateFileW(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ,
                                    nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (handle == INVALID_HANDLE_VALUE)
        {
            if (GetLastError() == ERROR_FILE_EXISTS)
                continue;
            throw runtime_error("Не удалось создать файл журнала.");
        }
        CloseHandle(handle);
        log.open(path, ios::app);
        if (!log)
            throw runtime_error("Не удалось открыть файл журнала для записи.");
        return path;
    }
}

int main()
{
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
    ofstream logfile;
    redirect_output_wrapper journal(cerr);
    try
    {
        fs::path root = ProgramDirectory();
        fs::path logDir = root / "logs";
        if (IsLogInput(logDir))
            return ShowLog();

        DWORD kind = GetFileType(GetStdHandle(STD_ERROR_HANDLE));
        if (kind != FILE_TYPE_DISK && kind != FILE_TYPE_PIPE)
        {
            fs::path path = OpenLog(logDir, logfile);
            journal.redirect(logfile);
            auto name = path.u8string();
            cout << "Журнал: " << string(name.begin(), name.end()) << '\n';
        }
        cerr << "Начало сеанса.\n";
        fs::path dataDir = root / "data";
        fs::create_directories(dataDir);
        Run(dataDir);
    }
    catch (const exception& error)
    {
        Report(error.what());
        return cin.eof() ? 0 : 1;
    }
}

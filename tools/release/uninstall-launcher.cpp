// The installed Uninstall.exe starts Inno Setup's generated uninstaller in the same folder
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <string>
#include <vector>

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR arguments, int)
{
    std::vector<wchar_t> module(32768);
    const DWORD size = GetModuleFileNameW(nullptr, module.data(), DWORD(module.size()));
    if (!size || size >= module.size())
    {
        MessageBoxW(nullptr, L"The MotionForge installation folder could not be located.", L"MotionForge uninstall", MB_OK | MB_ICONERROR);
        return 1;
    }
    const std::wstring path(module.data(), size);
    const auto slash = path.find_last_of(L"\\/");
    if (slash == std::wstring::npos) return 1;
    const std::wstring folder = path.substr(0, slash);
    const std::wstring uninstaller = folder + L"\\unins000.exe";
    const DWORD attributes = GetFileAttributesW(uninstaller.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES || (attributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)))
    {
        MessageBoxW(nullptr, L"The generated uninstaller is missing. Keep your project and data folders; use Windows Installed apps if an uninstall entry is still available.", L"MotionForge uninstall", MB_OK | MB_ICONERROR);
        return 1;
    }
    std::wstring command = L"\"" + uninstaller + L"\"";
    if (arguments && *arguments) command += L" " + std::wstring(arguments);
    std::vector<wchar_t> mutableCommand(command.begin(), command.end());
    mutableCommand.push_back(0);
    STARTUPINFOW startup{};
    startup.cb = DWORD(sizeof(startup));
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(uninstaller.c_str(), mutableCommand.data(), nullptr, nullptr, FALSE, 0, nullptr, folder.c_str(), &startup, &process))
    {
        MessageBoxW(nullptr, L"The MotionForge uninstaller could not start. Close MotionForge and try again.", L"MotionForge uninstall", MB_OK | MB_ICONERROR);
        return 1;
    }
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    // Exit so the generated uninstaller can remove this launcher without an in-use file
    return 0;
}

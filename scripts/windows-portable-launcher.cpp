#include <windows.h>
#include <string>
#include <vector>

// Preserve the runtime's native-prototype/bin layout while offering one entry point.
int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR arguments, int) {
    // Heap-allocate the path buffer instead of placing 64 KB on the stack,
    // and grow dynamically if a long Windows path exceeds MAX_PATH.
    std::vector<wchar_t> module(MAX_PATH);
    DWORD length = 0;
    while (true) {
        length = GetModuleFileNameW(nullptr, module.data(), static_cast<DWORD>(module.size()));
        if (length == 0) {
            MessageBoxW(nullptr, L"Unable to locate Tanktics.exe on disk.", L"Tanktics", MB_OK | MB_ICONERROR);
            return 1;
        }
        if (length < module.size()) {
            break;
        }
        if (module.size() >= 32768) {
            MessageBoxW(nullptr, L"Tanktics installation path is too long.", L"Tanktics", MB_OK | MB_ICONERROR);
            return 1;
        }
        module.resize(module.size() * 2);
    }

    const std::wstring path(module.data(), length);
    const size_t sep = path.find_last_of(L"\\/");
    // Guard against npos so we never append \native-prototype\bin onto the executable filename.
    if (sep == std::wstring::npos) {
        MessageBoxW(nullptr, L"Extract the entire Tanktics ZIP before opening Tanktics.exe.",
                    L"Tanktics", MB_OK | MB_ICONERROR);
        return 1;
    }

    const std::wstring folder = path.substr(0, sep) + L"\\native-prototype\\bin";
    const std::wstring executable = folder + L"\\tanktics-menu.exe";
    std::wstring command = L"\"" + executable + L"\"";
    if (arguments && *arguments) {
        command += L" " + std::wstring(arguments);
    }

    STARTUPINFOW start{};
    start.cb = sizeof(start);
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(executable.c_str(), command.data(), nullptr, nullptr, FALSE, 0,
                        nullptr, folder.c_str(), &start, &process)) {
        // Surface the actual Win32 error code alongside the extraction guidance for diagnostics.
        const DWORD err = GetLastError();
        const std::wstring message =
            L"Unable to launch native-prototype\\bin\\tanktics-menu.exe (Win32 error " +
            std::to_wstring(err) + L").\n\nExtract the entire Tanktics ZIP before opening Tanktics.exe.";
        MessageBoxW(nullptr, message.c_str(), L"Tanktics", MB_OK | MB_ICONERROR);
        return 1;
    }
    CloseHandle(process.hThread);
    WaitForSingleObject(process.hProcess, INFINITE);
    DWORD result = 1;
    GetExitCodeProcess(process.hProcess, &result);
    CloseHandle(process.hProcess);
    return static_cast<int>(result);
}

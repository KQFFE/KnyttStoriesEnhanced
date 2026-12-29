#include <windows.h>
#include <tlhelp32.h>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace
{
    void ReportError(const wchar_t* message, DWORD error)
    {
        wchar_t text[1024];
        if (error) {
            swprintf_s(text, L"%s\n\nWindows error: %lu", message, error);
        } else {
            swprintf_s(text, L"%s", message);
        }
        MessageBoxW(nullptr, text, L"Knytt Enhanced", MB_OK | MB_ICONERROR);
    }

    std::wstring Directory(const std::wstring& path)
    {
        const size_t separator = path.find_last_of(L"\\/");
        return separator == std::wstring::npos ? L"" : path.substr(0, separator);
    }

    bool IsFile(const std::wstring& path)
    {
        const DWORD attributes = GetFileAttributesW(path.c_str());
        return attributes != INVALID_FILE_ATTRIBUTES && !(attributes & FILE_ATTRIBUTE_DIRECTORY);
    }

    std::wstring ModulePath(HMODULE module)
    {
        std::vector<wchar_t> buffer(32768);
        const DWORD length = GetModuleFileNameW(module, buffer.data(), static_cast<DWORD>(buffer.size()));
        if (length == 0 || length >= buffer.size()) return L"";
        return std::wstring(buffer.data(), length);
    }

    DWORD FindRuntime(DWORD parentId)
    {
        HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snapshot == INVALID_HANDLE_VALUE) return 0;
        PROCESSENTRY32W entry = {};
        entry.dwSize = sizeof(entry);
        DWORD result = 0;
        if (Process32FirstW(snapshot, &entry)) {
            do {
                if (entry.th32ParentProcessID == parentId && _wcsicmp(entry.szExeFile, L"stdrt.exe") == 0) {
                    result = entry.th32ProcessID;
                    break;
                }
            } while (Process32NextW(snapshot, &entry));
        }
        CloseHandle(snapshot);
        return result;
    }

    uintptr_t RemoteModuleBase(DWORD processId, const wchar_t* name)
    {
        HANDLE snapshot = INVALID_HANDLE_VALUE;
        for (int attempt = 0; attempt < 10; ++attempt) {
            snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, processId);
            if (snapshot != INVALID_HANDLE_VALUE || GetLastError() != ERROR_BAD_LENGTH) break;
            Sleep(10);
        }
        if (snapshot == INVALID_HANDLE_VALUE) return 0;
        MODULEENTRY32W entry = {};
        entry.dwSize = sizeof(entry);
        uintptr_t result = 0;
        if (Module32FirstW(snapshot, &entry)) {
            do {
                if (_wcsicmp(entry.szModule, name) == 0) {
                    result = reinterpret_cast<uintptr_t>(entry.modBaseAddr);
                    break;
                }
            } while (Module32NextW(snapshot, &entry));
        }
        CloseHandle(snapshot);
        return result;
    }

    LPTHREAD_START_ROUTINE RemoteLoadLibrary(DWORD processId)
    {
        FARPROC address = GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "LoadLibraryW");
        HMODULE owner = nullptr;
        if (!address || !GetModuleHandleExW(
                GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                reinterpret_cast<LPCWSTR>(address), &owner)) return nullptr;
        const std::wstring path = ModulePath(owner);
        const size_t separator = path.find_last_of(L"\\/");
        if (path.empty() || separator == std::wstring::npos) return nullptr;
        const uintptr_t base = RemoteModuleBase(processId, path.c_str() + separator + 1);
        if (!base) return nullptr;
        const uintptr_t offset = reinterpret_cast<uintptr_t>(address) - reinterpret_cast<uintptr_t>(owner);
        return reinterpret_cast<LPTHREAD_START_ROUTINE>(base + offset);
    }

    bool StartController(DWORD processId, const std::wstring& dllPath, uintptr_t exportOffset)
    {
        HANDLE process = OpenProcess(PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION |
            PROCESS_VM_OPERATION | PROCESS_VM_WRITE | PROCESS_VM_READ | SYNCHRONIZE, FALSE, processId);
        if (!process) {
            ReportError(L"Could not open the game runtime.", GetLastError());
            return false;
        }

        // The runtime may still be initializing its module list right after it starts.
        LPTHREAD_START_ROUTINE loadLibrary = nullptr;
        const ULONGLONG moduleDeadline = GetTickCount64() + 10000;
        for (;;) {
            SetLastError(0);
            loadLibrary = RemoteLoadLibrary(processId);
            if (loadLibrary || GetTickCount64() >= moduleDeadline) break;
            Sleep(50);
        }
        if (!loadLibrary) {
            ReportError(L"Could not locate LoadLibraryW in the game runtime.", GetLastError());
            CloseHandle(process);
            return false;
        }
        const SIZE_T bytes = (dllPath.size() + 1) * sizeof(wchar_t);
        void* remotePath = VirtualAllocEx(process, nullptr, bytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        if (!remotePath) {
            ReportError(L"Could not allocate memory in the game runtime.", GetLastError());
            CloseHandle(process);
            return false;
        }
        if (!WriteProcessMemory(process, remotePath, dllPath.c_str(), bytes, nullptr)) {
            ReportError(L"Could not pass the DLL path to the game runtime.", GetLastError());
            VirtualFreeEx(process, remotePath, 0, MEM_RELEASE);
            CloseHandle(process);
            return false;
        }
        HANDLE thread = CreateRemoteThread(process, nullptr, 0, loadLibrary, remotePath, 0, nullptr);
        if (!thread) {
            ReportError(L"Could not load the controller DLL into the game runtime.", GetLastError());
            VirtualFreeEx(process, remotePath, 0, MEM_RELEASE);
            CloseHandle(process);
            return false;
        }
        DWORD wait = WaitForSingleObject(thread, 15000);
        if (wait != WAIT_OBJECT_0) {
            ReportError(L"Timed out or failed while loading the controller DLL.",
                        wait == WAIT_FAILED ? GetLastError() : 0);
            CloseHandle(thread);
            CloseHandle(process);
            return false;
        }
        DWORD remoteModule = 0;
        const BOOL gotResult = GetExitCodeThread(thread, &remoteModule);
        const DWORD resultError = gotResult ? 0 : GetLastError();
        CloseHandle(thread);
        VirtualFreeEx(process, remotePath, 0, MEM_RELEASE);
        if (!gotResult || !remoteModule) {
            ReportError(L"The game runtime could not load KnyttEnhanced.dll.", resultError);
            CloseHandle(process);
            return false;
        }
        const auto start = reinterpret_cast<LPTHREAD_START_ROUTINE>(
            static_cast<uintptr_t>(remoteModule) + exportOffset);
        thread = CreateRemoteThread(process, nullptr, 0, start, nullptr, 0, nullptr);
        if (!thread) {
            ReportError(L"Could not start the controller input thread.", GetLastError());
            CloseHandle(process);
            return false;
        }
        wait = WaitForSingleObject(thread, 250);
        if (wait != WAIT_TIMEOUT) {
            ReportError(L"The controller input thread stopped during startup.",
                        wait == WAIT_FAILED ? GetLastError() : 0);
            CloseHandle(thread);
            CloseHandle(process);
            return false;
        }
        CloseHandle(thread);
        CloseHandle(process);
        return true;
    }
}

int main()
{
    const std::wstring launcherDirectory = Directory(ModulePath(nullptr));
    if (launcherDirectory.empty()) {
        ReportError(L"Could not determine the launcher directory.", GetLastError());
        return 1;
    }
    const std::wstring dllPath = launcherDirectory + L"\\KnyttEnhanced.dll";
    if (!IsFile(dllPath)) {
        ReportError(L"KnyttEnhanced.dll must be next to the launcher.", 0);
        return 1;
    }
    std::wstring gameDirectory = launcherDirectory;
    if (!IsFile(gameDirectory + L"\\Knytt Stories.exe")) {
        gameDirectory = Directory(Directory(launcherDirectory));
    }
    const std::wstring gamePath = gameDirectory + L"\\Knytt Stories.exe";
    if (gameDirectory.empty() || !IsFile(gamePath)) {
        ReportError(L"Could not find Knytt Stories.exe. Place the launcher and DLL in the game folder, or run them from KnyttEnhanced\\Release.", 0);
        return 1;
    }
    HMODULE localDll = LoadLibraryExW(dllPath.c_str(), nullptr, DONT_RESOLVE_DLL_REFERENCES);
    if (!localDll) {
        ReportError(L"Could not inspect KnyttEnhanced.dll.", GetLastError());
        return 1;
    }
    FARPROC entry = GetProcAddress(localDll, "_StartController@4");
    if (!entry) {
        ReportError(L"KnyttEnhanced.dll does not contain the controller entry point.", GetLastError());
        FreeLibrary(localDll);
        return 1;
    }
    const uintptr_t entryOffset = reinterpret_cast<uintptr_t>(entry) - reinterpret_cast<uintptr_t>(localDll);
    FreeLibrary(localDll);

    STARTUPINFOW startup = {};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process = {};
    std::wstring commandLine = L"\"" + gamePath + L"\"";
    if (!CreateProcessW(gamePath.c_str(), &commandLine[0], nullptr, nullptr, FALSE, 0, nullptr,
                        gameDirectory.c_str(), &startup, &process)) {
        ReportError(L"Could not start Knytt Stories.exe.", GetLastError());
        return 1;
    }
    DWORD runtimeId = 0;
    const ULONGLONG deadline = GetTickCount64() + 30000;
    do {
        runtimeId = FindRuntime(process.dwProcessId);
        if (runtimeId) break;
        Sleep(50);
    } while (GetTickCount64() < deadline);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    if (!runtimeId) {
        ReportError(L"Could not find the Knytt Stories runtime. The original game may still be running without controller support.", 0);
        return 1;
    }
    return StartController(runtimeId, dllPath, entryOffset) ? 0 : 1;
}

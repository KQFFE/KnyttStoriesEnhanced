#include <windows.h>
#include <stdio.h>
#include <tlhelp32.h>
#include <tchar.h>

#pragma comment(lib, "kernel32.lib")

// Simple DLL injection function
BOOL InjectDLL(DWORD dwPID, const char* pszDLLPath)
{
    HANDLE hProcess = nullptr;
    HANDLE hThread = nullptr;
    LPVOID pDllPath = nullptr;
    HMODULE hKernel32 = nullptr;
    FARPROC pLoadLibraryA = nullptr;
    
    // Open the process
    hProcess = OpenProcess(PROCESS_ALL_ACCESS, FALSE, dwPID);
    if (!hProcess) {
        printf("Failed to open process: %lu\n", GetLastError());
        return FALSE;
    }

    // Allocate memory in the target process for the DLL path
    pDllPath = VirtualAllocEx(hProcess, nullptr, strlen(pszDLLPath) + 1, 
                              MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!pDllPath) {
        printf("Failed to allocate memory: %lu\n", GetLastError());
        CloseHandle(hProcess);
        return FALSE;
    }

    // Write the DLL path to the allocated memory
    if (!WriteProcessMemory(hProcess, pDllPath, (void*)pszDLLPath, 
                            strlen(pszDLLPath) + 1, nullptr)) {
        printf("Failed to write process memory: %lu\n", GetLastError());
        VirtualFreeEx(hProcess, pDllPath, 0, MEM_RELEASE);
        CloseHandle(hProcess);
        return FALSE;
    }

    // Get the address of LoadLibraryA
    hKernel32 = GetModuleHandleA("Kernel32.dll");
    if (!hKernel32) {
        printf("Failed to get kernel32 handle\n");
        VirtualFreeEx(hProcess, pDllPath, 0, MEM_RELEASE);
        CloseHandle(hProcess);
        return FALSE;
    }

    pLoadLibraryA = GetProcAddress(hKernel32, "LoadLibraryA");
    if (!pLoadLibraryA) {
        printf("Failed to get LoadLibraryA address\n");
        VirtualFreeEx(hProcess, pDllPath, 0, MEM_RELEASE);
        CloseHandle(hProcess);
        return FALSE;
    }

    // Create a remote thread to load the DLL
    hThread = CreateRemoteThread(hProcess, nullptr, 0, 
                                 (LPTHREAD_START_ROUTINE)pLoadLibraryA, 
                                 pDllPath, 0, nullptr);
    if (!hThread) {
        printf("Failed to create remote thread: %lu\n", GetLastError());
        VirtualFreeEx(hProcess, pDllPath, 0, MEM_RELEASE);
        CloseHandle(hProcess);
        return FALSE;
    }

    // Wait for the thread to finish
    WaitForSingleObject(hThread, INFINITE);

    // Clean up
    VirtualFreeEx(hProcess, pDllPath, 0, MEM_RELEASE);
    CloseHandle(hThread);
    CloseHandle(hProcess);

    return TRUE;
}

DWORD FindProcessByName(const char* processName)
{
    PROCESSENTRY32 pe32;
    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    
    if (hSnapshot == INVALID_HANDLE_VALUE) {
        return 0;
    }

    pe32.dwSize = sizeof(PROCESSENTRY32);
    
    if (Process32First(hSnapshot, &pe32)) {
        do {
            if (_stricmp(pe32.szExeFile, processName) == 0) {
                CloseHandle(hSnapshot);
                return pe32.th32ProcessID;
            }
        } while (Process32Next(hSnapshot, &pe32));
    }

    CloseHandle(hSnapshot);
    return 0;
}

int main(int argc, char* argv[])
{
    STARTUPINFOA si = {0};
    PROCESS_INFORMATION pi = {0};
    si.cb = sizeof(si);

    char dllPath[MAX_PATH];
    char exePath[MAX_PATH];
    
    // Get the directory of this launcher
    GetModuleFileNameA(nullptr, exePath, MAX_PATH);
    char* lastBackslash = strrchr(exePath, '\\');
    if (lastBackslash) {
        *lastBackslash = '\0';
    }

    // Build DLL path
    sprintf_s(dllPath, MAX_PATH, "%s\\KnyttEnhanced.dll", exePath);

    printf("[KnyttEnhanced Launcher] Starting Knytt Stories...\n");
    printf("[KnyttEnhanced Launcher] DLL Path: %s\n", dllPath);

    // Start the game process
    if (!CreateProcessA(
        "Knytt Stories.exe",
        nullptr,
        nullptr,
        nullptr,
        FALSE,
        CREATE_SUSPENDED,  // Start suspended so we can inject DLL
        nullptr,
        nullptr,
        &si,
        &pi))
    {
        MessageBoxA(nullptr, "Failed to start Knytt Stories.exe\nMake sure it's in the same directory as this launcher.", 
                    "Error", MB_OK | MB_ICONERROR);
        return 1;
    }

    printf("[KnyttEnhanced Launcher] Process created with PID: %lu\n", pi.dwProcessId);

    // Inject the DLL
    printf("[KnyttEnhanced Launcher] Injecting DLL...\n");
    if (!InjectDLL(pi.dwProcessId, dllPath)) {
        MessageBoxA(nullptr, "Failed to inject KnyttEnhanced.dll into the game process.", 
                    "Error", MB_OK | MB_ICONERROR);
        TerminateProcess(pi.hProcess, 1);
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
        return 1;
    }

    printf("[KnyttEnhanced Launcher] DLL injected successfully!\n");

    // Resume the main thread
    ResumeThread(pi.hThread);

    printf("[KnyttEnhanced Launcher] Game started. Launcher will exit.\n");

    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);

    return 0;
}


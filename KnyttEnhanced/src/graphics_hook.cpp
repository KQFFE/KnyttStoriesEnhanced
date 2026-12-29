#include "graphics_hook.h"

#include <windows.h>
#include <intrin.h>
#include <algorithm>
#include <cmath>
#include <cwchar>
#include <cstring>
#include <string>
#include <vector>

namespace GraphicsHook
{
    Viewport FitViewport(int width, int height, int sourceWidth, int sourceHeight)
    {
        if (width <= 0 || height <= 0 || sourceWidth <= 0 || sourceHeight <= 0)
            return { 0, 0, 0, 0 };
        int outputWidth = width;
        int outputHeight = height;
        if (static_cast<int64_t>(width) * sourceHeight >
            static_cast<int64_t>(height) * sourceWidth)
            outputWidth = static_cast<int>(static_cast<int64_t>(height) * sourceWidth / sourceHeight);
        else
            outputHeight = static_cast<int>(static_cast<int64_t>(width) * sourceHeight / sourceWidth);
        return { (width - outputWidth) / 2, (height - outputHeight) / 2, outputWidth, outputHeight };
    }

    int ScaleMouseCoordinate(int coordinate, int sourceSize, int displayedSize)
    {
        return static_cast<int>(static_cast<int64_t>(coordinate) * sourceSize / displayedSize);
    }

    void PositionHistory::Reset()
    {
        m_sizes[0] = 0;
        m_sizes[1] = 0;
        m_current = 0;
    }

    void PositionHistory::BeginFrame()
    {
        m_current ^= 1;
        m_sizes[m_current] = 0;
    }

    bool PositionHistory::Add(const SpritePosition& position)
    {
        if (m_sizes[m_current] == Capacity) return false;
        InterpolatedSprite entry = { position, position.x, position.y, false };
        const unsigned int previous = m_current ^ 1;
        const InterpolatedSprite* first = m_frames[previous];
        const InterpolatedSprite* last = first + m_sizes[previous];
        const InterpolatedSprite* found = std::lower_bound(first, last, position.sprite,
            [](const InterpolatedSprite& item, uintptr_t sprite) { return item.current.sprite < sprite; });
        if (found != last && found->current.sprite == position.sprite &&
            found->current.identity == position.identity && found->current.layer == position.layer) {
            const int64_t dx = static_cast<int64_t>(position.x) - found->current.x;
            const int64_t dy = static_cast<int64_t>(position.y) - found->current.y;
            if (dx >= -32 && dx <= 32 && dy >= -32 && dy <= 32) {
                entry.previousX = found->current.x;
                entry.previousY = found->current.y;
                entry.interpolate = true;
            }
        }
        m_frames[m_current][m_sizes[m_current]++] = entry;
        return true;
    }

    void PositionHistory::EndFrame()
    {
        std::sort(m_frames[m_current], m_frames[m_current] + m_sizes[m_current],
            [](const InterpolatedSprite& a, const InterpolatedSprite& b) {
                return a.current.sprite < b.current.sprite;
            });
    }

    size_t PositionHistory::Size() const
    {
        return m_sizes[m_current];
    }

    const InterpolatedSprite& PositionHistory::At(size_t index) const
    {
        return m_frames[m_current][index];
    }

    const InterpolatedSprite* PositionHistory::Find(uintptr_t sprite) const
    {
        const InterpolatedSprite* first = m_frames[m_current];
        const InterpolatedSprite* last = first + m_sizes[m_current];
        const InterpolatedSprite* found = std::lower_bound(first, last, sprite,
            [](const InterpolatedSprite& item, uintptr_t key) { return item.current.sprite < key; });
        return found != last && found->current.sprite == sprite ? found : nullptr;
    }

    int PositionHistory::Interpolate(int previous, int current, double fraction)
    {
        fraction = (std::max)(0.0, (std::min)(1.0, fraction));
        return static_cast<int>(std::lround(previous +
            (static_cast<double>(current) - previous) * fraction));
    }
}

namespace
{
    struct RuntimeSprite
    {
        char object[16];
        RuntimeSprite* next;
        DWORD flags;
        WORD layer;
        short angle;
        int z;
        int x, y;
        int bounds[4];
        int newX, newY;
        int newBounds[4];
        char details[36];
        DWORD image, newImage;
        char more[32];
        LPARAM identity;
    };
    static_assert(sizeof(void*) == 4, "The game runtime is 32-bit.");
    static_assert(offsetof(RuntimeSprite, flags) == 0x14, "Unexpected sprite layout.");
    static_assert(offsetof(RuntimeSprite, newX) == 0x38, "Unexpected sprite layout.");
    static_assert(offsetof(RuntimeSprite, newImage) == 0x78, "Unexpected sprite layout.");
    static_assert(offsetof(RuntimeSprite, identity) == 0x9c, "Unexpected sprite layout.");

    using ScreenFunction = void (WINAPI*)(void*);
    using FirstSpriteFunction = RuntimeSprite* (WINAPI*)(void*, int, DWORD);
    using NextSpriteFunction = RuntimeSprite* (WINAPI*)(void*, RuntimeSprite*, DWORD);
    using ModifySpriteFunction = RuntimeSprite* (WINAPI*)(void*, RuntimeSprite*, int, int, DWORD);
    using WaitFunction = DWORD (WINAPI*)(DWORD, const HANDLE*, BOOL, DWORD, DWORD);
    using ScreenToClientFunction = BOOL (WINAPI*)(HWND, LPPOINT);

    constexpr DWORD ExcludedFlags = 0x20 | 0x80 | 0x800 | 0x2000 | 0x80000;
    constexpr uintptr_t GameScreenReturn = 0x1a13e;
    constexpr uintptr_t GameWaitReturn = 0x297d;
    constexpr uintptr_t GameMouseReturn = 0x192d1;
    constexpr int DefaultFps = 120;
    constexpr int GameUpdatesPerSecond = 50;

    ScreenFunction screen = nullptr, clearSprites = nullptr, updateSprites = nullptr, drawSprites = nullptr;
    FirstSpriteFunction firstSprite = nullptr;
    NextSpriteFunction nextSprite = nullptr;
    ModifySpriteFunction modifySprite = nullptr;
    WaitFunction waitForMessages = nullptr;
    ScreenToClientFunction screenToClient = nullptr;
    GraphicsHook::PositionHistory history;
    volatile LONG gameThread = 0;
    void* currentWindow = nullptr;
    LONGLONG frequency = 0, lastUpdate = 0, nextFrame = 0, lastPresentation = 0;
    volatile LONG failure = 0;
    volatile LONG disabled = 0;
    volatile LONG active = 0;
    volatile LONG gameUpdates = 0, presentations = 0, interpolatedFrames = 0;
    volatile LONG menuStatus = 0, menuWindowThread = 0;
    std::wstring settingsPath;
    int outputFps = DefaultFps;
    HWND menuWindow = nullptr;
    HMENU frameMenu = nullptr;
    WNDPROC previousWindowProc = nullptr;
    UINT menuBase = 0;
    bool menuAttempted = false;
    bool showFps = false;
    HHOOK keyboardHook = nullptr;
    LONGLONG fpsWindowStart = 0;
    unsigned fpsFrames = 0;
    std::wstring fpsTitle;
    bool borderless = false;
    bool borderlessRequested = true;
    bool borderlessAttempted = false;
    LONG_PTR windowStyle = 0;
    HMENU originalMenu = nullptr;
    WINDOWPLACEMENT originalPlacement = { sizeof(WINDOWPLACEMENT) };
    HWND contentWindow = nullptr;
    RECT originalContentRect = {};
    int sourceWidth = 0, sourceHeight = 0;

    LONGLONG Counter()
    {
        LARGE_INTEGER value = {};
        return QueryPerformanceCounter(&value) ? value.QuadPart : 0;
    }

    void ResetHistory()
    {
        currentWindow = nullptr;
        lastUpdate = 0;
        nextFrame = 0;
        lastPresentation = 0;
        history.Reset();
    }

    void Fail(LONG reason)
    {
        InterlockedExchange(&disabled, 1);
        InterlockedExchange(&active, 0);
        InterlockedCompareExchange(&failure, reason, 0);
        OutputDebugStringW(L"[KnyttEnhanced] Position smoothing stopped; using the original renderer.\n");
        ResetHistory();
    }

    void ReportFailure(LONG reason)
    {
        InterlockedCompareExchange(&failure, reason, 0);
        OutputDebugStringW(L"[KnyttEnhanced] A graphics operation failed.\n");
    }

    std::wstring ParentDirectory(const std::wstring& path)
    {
        const size_t separator = path.find_last_of(L"\\/");
        return separator == std::wstring::npos ? L"" : path.substr(0, separator);
    }

    bool IsFile(const std::wstring& path)
    {
        const DWORD attributes = GetFileAttributesW(path.c_str());
        return attributes != INVALID_FILE_ATTRIBUTES && !(attributes & FILE_ATTRIBUTE_DIRECTORY);
    }

    bool LoadFrameLimit()
    {
        HMODULE module = nullptr;
        if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
            GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(&GraphicsHook::Install), &module)) return false;
        std::vector<wchar_t> path(32768);
        const DWORD length = GetModuleFileNameW(module, path.data(), static_cast<DWORD>(path.size()));
        if (!length || length >= path.size()) return false;
        std::wstring directory = ParentDirectory(std::wstring(path.data(), length));
        if (!IsFile(directory + L"\\Knytt Stories.exe"))
            directory = ParentDirectory(ParentDirectory(directory));
        if (directory.empty() || !IsFile(directory + L"\\Knytt Stories.exe")) return false;
        settingsPath = directory + L"\\KnyttEnhanced.ini";
        wchar_t value[32] = {};
        const DWORD read = GetPrivateProfileStringW(L"Graphics", L"FrameLimit", L"120",
            value, static_cast<DWORD>(sizeof(value) / sizeof(value[0])), settingsPath.c_str());
        if (!read || read >= sizeof(value) / sizeof(value[0]) - 1) return false;
        if (!std::wcscmp(value, L"60")) outputFps = 60;
        else if (!std::wcscmp(value, L"120")) outputFps = 120;
        else if (!std::wcscmp(value, L"144")) outputFps = 144;
        else if (!std::wcscmp(value, L"240")) outputFps = 240;
        else if (!std::wcscmp(value, L"0")) outputFps = 0;
        else return false;
        const DWORD displayRead = GetPrivateProfileStringW(L"Display", L"Borderless", L"1",
            value, static_cast<DWORD>(sizeof(value) / sizeof(value[0])), settingsPath.c_str());
        if (!displayRead || displayRead >= sizeof(value) / sizeof(value[0]) - 1) return false;
        if (!std::wcscmp(value, L"1")) borderlessRequested = true;
        else if (!std::wcscmp(value, L"0")) borderlessRequested = false;
        else return false;
        showFps = GetPrivateProfileIntW(L"Display", L"ShowFps", 0, settingsPath.c_str()) != 0;
        return true;
    }

    void CountFrame()
    {
        if (!showFps || !menuWindow) return;
        const LONGLONG now = Counter();
        if (!now || !frequency) return;
        if (!fpsWindowStart) fpsWindowStart = now;
        ++fpsFrames;
        if (now - fpsWindowStart < frequency) return;
        if (fpsTitle.empty()) {
            wchar_t title[256] = {};
            GetWindowTextW(menuWindow, title, 256);
            fpsTitle = title;
        }
        const double fps = fpsFrames * static_cast<double>(frequency) / (now - fpsWindowStart);
        wchar_t text[320] = {};
        swprintf_s(text, L"%s - %.0f FPS", fpsTitle.c_str(), fps);
        SetWindowTextW(menuWindow, text);
        fpsWindowStart = now;
        fpsFrames = 0;
    }

    bool ReadSurfaceSize(void* gameWindow, int& width, int& height)
    {
        void* surface = nullptr;
        std::memcpy(&surface, static_cast<unsigned char*>(gameWindow) + 0x32, sizeof(surface));
        if (!surface) return false;
        std::memcpy(&width, static_cast<unsigned char*>(surface) + 4, sizeof(width));
        std::memcpy(&height, static_cast<unsigned char*>(surface) + 8, sizeof(height));
        return width > 0 && width <= 8192 && height > 0 && height <= 8192;
    }

    bool ChangeStyle(HWND window, LONG_PTR style)
    {
        SetLastError(ERROR_SUCCESS);
        const LONG_PTR previous = SetWindowLongPtrA(window, GWL_STYLE, style);
        return previous != 0 || GetLastError() == ERROR_SUCCESS;
    }

    bool RestoreWindow()
    {
        borderless = false;
        const bool styleRestored = ChangeStyle(menuWindow, windowStyle);
        const bool menuRestored = SetMenu(menuWindow, originalMenu) != FALSE;
        const bool placementRestored = SetWindowPlacement(menuWindow, &originalPlacement) != FALSE;
        const bool frameRestored = SetWindowPos(menuWindow, nullptr, 0, 0, 0, 0,
            SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED) != FALSE;
        const bool contentRestored = !contentWindow || !IsWindow(contentWindow) ||
            SetWindowPos(contentWindow, nullptr, originalContentRect.left, originalContentRect.top,
                originalContentRect.right - originalContentRect.left,
                originalContentRect.bottom - originalContentRect.top,
                SWP_NOZORDER | SWP_NOACTIVATE) != FALSE;
        contentWindow = nullptr;
        if (menuRestored) DrawMenuBar(menuWindow);
        return styleRestored && menuRestored && placementRestored && frameRestored && contentRestored;
    }

    bool ResizeContent(void* gameWindow)
    {
        if (!ReadSurfaceSize(gameWindow, sourceWidth, sourceHeight)) return false;
        HWND child = nullptr;
        std::memcpy(&child, static_cast<unsigned char*>(gameWindow) + 4, sizeof(child));
        if (!child || GetParent(child) != menuWindow || !IsWindow(child)) return false;
        RECT bounds = {};
        if (!GetWindowRect(child, &bounds)) return false;
        SetLastError(ERROR_SUCCESS);
        if (!MapWindowPoints(HWND_DESKTOP, menuWindow, reinterpret_cast<POINT*>(&bounds), 2) &&
            GetLastError() != ERROR_SUCCESS) return false;
        contentWindow = child;
        RECT parent = {};
        if (!GetClientRect(menuWindow, &parent)) return false;
        const GraphicsHook::Viewport viewport = GraphicsHook::FitViewport(
            parent.right, parent.bottom, sourceWidth, sourceHeight);
        if (viewport.width <= 0 || viewport.height <= 0) return false;
        if (bounds.left == viewport.x && bounds.top == viewport.y &&
            bounds.right - bounds.left == viewport.width &&
            bounds.bottom - bounds.top == viewport.height) return true;
        return SetWindowPos(child, nullptr, viewport.x, viewport.y, viewport.width, viewport.height,
            SWP_NOZORDER | SWP_NOACTIVATE) != FALSE;
    }

    bool EnterBorderless(void* gameWindow)
    {
        if (!menuWindow || !gameWindow || !ReadSurfaceSize(gameWindow, sourceWidth, sourceHeight)) return false;
        HWND child = nullptr;
        std::memcpy(&child, static_cast<unsigned char*>(gameWindow) + 4, sizeof(child));
        if (!child || GetParent(child) != menuWindow || !GetWindowRect(child, &originalContentRect)) return false;
        SetLastError(ERROR_SUCCESS);
        if (!MapWindowPoints(HWND_DESKTOP, menuWindow, reinterpret_cast<POINT*>(&originalContentRect), 2) &&
            GetLastError() != ERROR_SUCCESS) return false;
        contentWindow = child;
        MONITORINFO monitor = { sizeof(monitor) };
        if (!GetMonitorInfoW(MonitorFromWindow(menuWindow, MONITOR_DEFAULTTONEAREST), &monitor)) return false;
        originalPlacement.length = sizeof(originalPlacement);
        if (!GetWindowPlacement(menuWindow, &originalPlacement)) return false;
        SetLastError(ERROR_SUCCESS);
        windowStyle = GetWindowLongPtrA(menuWindow, GWL_STYLE);
        if (!windowStyle && GetLastError() != ERROR_SUCCESS) return false;
        originalMenu = GetMenu(menuWindow);
        if (!originalMenu || !SetMenu(menuWindow, nullptr)) return false;
        borderless = true;
        const LONG_PTR style = (windowStyle & ~(WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX |
            WS_MAXIMIZEBOX | WS_SYSMENU)) | WS_POPUP;
        if (!ChangeStyle(menuWindow, style | WS_CLIPCHILDREN) || !SetWindowPos(menuWindow, HWND_TOP,
            monitor.rcMonitor.left, monitor.rcMonitor.top,
            monitor.rcMonitor.right - monitor.rcMonitor.left, monitor.rcMonitor.bottom - monitor.rcMonitor.top,
            SWP_NOACTIVATE | SWP_FRAMECHANGED) || !ResizeContent(gameWindow)) {
            if (!RestoreWindow()) OutputDebugStringW(L"[KnyttEnhanced] Could not restore the game window.\n");
            return false;
        }
        return true;
    }

    void Present(void* window)
    {
        CountFrame();
        if (!borderless || !window) {
            screen(window);
            return;
        }
        unsigned char* flags = static_cast<unsigned char*>(window) + 0x1c;
        const bool wasScaled = (*flags & 2) != 0;
        *flags |= 2;
        screen(window);
        if (!wasScaled) *flags &= ~2;
    }

    BOOL WINAPI ScreenToClientHook(HWND window, LPPOINT point)
    {
        const BOOL converted = screenToClient(window, point);
        const uintptr_t base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
        if (!converted || reinterpret_cast<uintptr_t>(_ReturnAddress()) - base != GameMouseReturn ||
            static_cast<LONG>(GetCurrentThreadId()) != InterlockedCompareExchange(&gameThread, 0, 0) ||
            !borderless || window != contentWindow) return converted;
        const auto game = *reinterpret_cast<unsigned char**>(base + 0x504fc);
        const auto app = *reinterpret_cast<unsigned char**>(base + 0x504f4);
        if (game && app && (game[0x28] & 0x40) && (app[0x14] & 0x10)) return converted;
        RECT client = {};
        if (!GetClientRect(window, &client) || client.right <= 0 || client.bottom <= 0) {
            ReportFailure(8);
            return converted;
        }
        point->x = GraphicsHook::ScaleMouseCoordinate(point->x, sourceWidth, client.right);
        point->y = GraphicsHook::ScaleMouseCoordinate(point->y, sourceHeight, client.bottom);
        return converted;
    }

    void SetBorderless(bool enabled)
    {
        if (enabled == borderless) return;
        const bool success = enabled ? EnterBorderless(currentWindow) : RestoreWindow();
        if (!success) {
            MessageBoxW(menuWindow, L"Could not change the borderless display mode.",
                        L"Knytt Enhanced", MB_OK | MB_ICONERROR);
            return;
        }
        if (!WritePrivateProfileStringW(L"Display", L"Borderless", enabled ? L"1" : L"0", settingsPath.c_str()))
            MessageBoxW(menuWindow, L"The display mode changed, but could not be saved.",
                        L"Knytt Enhanced", MB_OK | MB_ICONWARNING);
        if (frameMenu && CheckMenuItem(frameMenu, menuBase + 5,
            MF_BYCOMMAND | (enabled ? MF_CHECKED : MF_UNCHECKED)) == static_cast<DWORD>(-1))
            OutputDebugStringW(L"[KnyttEnhanced] Could not update the borderless menu checkmark.\n");
    }

    bool MenuUsesCommand(HMENU menu, UINT command)
    {
        const int count = GetMenuItemCount(menu);
        for (int i = 0; i < count; ++i) {
            if (GetMenuItemID(menu, i) == command) return true;
            HMENU submenu = GetSubMenu(menu, i);
            if (submenu && MenuUsesCommand(submenu, command)) return true;
        }
        return false;
    }

    // A thread keyboard hook sees F11 whichever window of the game has focus.
    LRESULT CALLBACK KeyboardHook(int code, WPARAM wParam, LPARAM lParam)
    {
        if (code == HC_ACTION && wParam == VK_F11 && !(lParam & (1L << 30)) && !(lParam & (1L << 31)) &&
            menuWindow && (borderless || currentWindow)) {
            SetBorderless(!borderless);
            return 1;
        }
        return CallNextHookEx(nullptr, code, wParam, lParam);
    }

    LRESULT CALLBACK SettingsWindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
    {
        if (borderless && message == WM_ERASEBKGND) {
            RECT client = {};
            if (GetClientRect(window, &client) &&
                FillRect(reinterpret_cast<HDC>(wParam), &client,
                    static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)))) return 1;
            OutputDebugStringW(L"[KnyttEnhanced] Could not paint the borderless background.\n");
        }
        if (message == WM_COMMAND && !HIWORD(wParam) && !lParam && LOWORD(wParam) == menuBase + 5) {
            SetBorderless(!borderless);
            return 0;
        }
        if (message == WM_COMMAND && !HIWORD(wParam) && !lParam &&
            LOWORD(wParam) >= menuBase && LOWORD(wParam) < menuBase + 5) {
            const int limits[] = { 60, 120, 144, 240, 0 };
            const int index = LOWORD(wParam) - menuBase;
            wchar_t value[16] = {};
            swprintf_s(value, L"%d", limits[index]);
            if (!WritePrivateProfileStringW(L"Graphics", L"FrameLimit", value, settingsPath.c_str())) {
                MessageBoxW(window, L"Could not save the frame limit. The setting was not changed.",
                            L"Knytt Enhanced", MB_OK | MB_ICONERROR);
                return 0;
            }
            outputFps = limits[index];
            nextFrame = Counter();
            if (!CheckMenuRadioItem(frameMenu, menuBase, menuBase + 4, menuBase + index, MF_BYCOMMAND))
                OutputDebugStringW(L"[KnyttEnhanced] Could not update the frame-limit menu checkmark.\n");
            return 0;
        }
        if (message == WM_CLOSE && borderless && !RestoreWindow())
            OutputDebugStringW(L"[KnyttEnhanced] Could not restore the window before closing.\n");
        WNDPROC previous = previousWindowProc;
        if (message == WM_NCDESTROY && window == menuWindow) {
            if (keyboardHook) UnhookWindowsHookEx(keyboardHook);
            keyboardHook = nullptr;
            menuWindow = nullptr;
            frameMenu = nullptr;
            previousWindowProc = nullptr;
            menuAttempted = false;
        }
        return CallWindowProcA(previous, window, message, wParam, lParam);
    }

    void InstallSettingsMenu(void* gameWindow)
    {
        if (menuAttempted || !gameWindow) return;
        HWND window = nullptr;
        std::memcpy(&window, static_cast<unsigned char*>(gameWindow) + 4, sizeof(window));
        DWORD process = 0;
        const DWORD thread = window ? GetWindowThreadProcessId(window, &process) : 0;
        InterlockedExchange(&menuWindowThread, static_cast<LONG>(thread));
        if (!window || !IsWindow(window) || thread != GetCurrentThreadId() || process != GetCurrentProcessId()) {
            InterlockedExchange(&menuStatus, !window ? 1 : !IsWindow(window) ? 2 :
                thread != GetCurrentThreadId() ? 3 : 4);
            return;
        }
        HWND rootWindow = GetAncestor(window, GA_ROOT);
        HMENU root = rootWindow ? GetMenu(rootWindow) : nullptr;
        if (!root || GetWindowThreadProcessId(rootWindow, nullptr) != GetCurrentThreadId()) {
            InterlockedExchange(&menuStatus, !root ? 5 : 6);
            menuAttempted = true;
            ReportFailure(5);
            return;
        }
        window = rootWindow;
        menuAttempted = true;
        UINT base = 0xe000;
        for (; base <= 0xeff9; base += 6) {
            bool used = false;
            for (UINT id = base; id < base + 6; ++id) used |= MenuUsesCommand(root, id);
            if (!used) break;
        }
        if (base > 0xeff9) {
            InterlockedExchange(&menuStatus, 7);
            ReportFailure(5);
            return;
        }
        HMENU popup = CreatePopupMenu();
        if (!popup) {
            InterlockedExchange(&menuStatus, 8);
            ReportFailure(5);
            return;
        }
        const wchar_t* labels[] = { L"60 FPS", L"120 FPS", L"144 FPS", L"240 FPS", L"Uncapped" };
        bool success = true;
        int selected = 1;
        const int limits[] = { 60, 120, 144, 240, 0 };
        for (int i = 0; i < 5; ++i) {
            if (!AppendMenuW(popup, MF_STRING, base + i, labels[i])) success = false;
            if (limits[i] == outputFps) selected = i;
        }
        if (!AppendMenuW(popup, MF_SEPARATOR, 0, nullptr) ||
            !AppendMenuW(popup, MF_STRING, base + 5, L"Borderless fullscreen\tF11")) success = false;
        if (!success || !CheckMenuRadioItem(popup, base, base + 4, base + selected, MF_BYCOMMAND)) {
            InterlockedExchange(&menuStatus, 9);
            DestroyMenu(popup);
            ReportFailure(5);
            return;
        }
        SetLastError(0);
        WNDPROC previous = reinterpret_cast<WNDPROC>(SetWindowLongPtrA(
            window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&SettingsWindowProc)));
        if (!previous) {
            InterlockedExchange(&menuStatus, 10);
            DestroyMenu(popup);
            ReportFailure(5);
            return;
        }
        menuWindow = window;
        previousWindowProc = previous;
        frameMenu = popup;
        menuBase = base;
        if (!AppendMenuW(root, MF_POPUP, reinterpret_cast<UINT_PTR>(popup), L"&Enhanced")) {
            InterlockedExchange(&menuStatus, 11);
            SetWindowLongPtrA(window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(previous));
            menuWindow = nullptr;
            previousWindowProc = nullptr;
            frameMenu = nullptr;
            DestroyMenu(popup);
            ReportFailure(5);
            return;
        }
        InterlockedExchange(&menuStatus, 12);
        HMODULE self = nullptr;
        if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
            GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&KeyboardHook), &self))
            keyboardHook = SetWindowsHookExW(WH_KEYBOARD, KeyboardHook, self, GetCurrentThreadId());
        if (!keyboardHook) OutputDebugStringW(L"[KnyttEnhanced] Could not install the F11 keyboard hook.\n");
        if (!DrawMenuBar(window)) ReportFailure(5);
    }

    GraphicsHook::SpritePosition Position(RuntimeSprite* sprite)
    {
        return { reinterpret_cast<uintptr_t>(sprite), static_cast<uintptr_t>(sprite->identity),
                 sprite->layer, sprite->newX, sprite->newY, sprite->newImage };
    }

    bool Eligible(RuntimeSprite* sprite)
    {
        return (sprite->flags & ExcludedFlags) == 0;
    }

    bool Capture(void* window)
    {
        history.BeginFrame();
        RuntimeSprite* sprite = firstSprite(window, -1, 0);
        size_t visited = 0;
        while (sprite && visited < GraphicsHook::PositionHistory::Capacity) {
            ++visited;
            if (Eligible(sprite) && !history.Add(Position(sprite))) return false;
            sprite = nextSprite(window, sprite, 0);
        }
        if (sprite) return false;
        history.EndFrame();
        return true;
    }

    bool ValidateSprites(void* window)
    {
        RuntimeSprite* sprite = firstSprite(window, -1, 0);
        size_t visited = 0;
        size_t matched = 0;
        while (sprite && visited < GraphicsHook::PositionHistory::Capacity) {
            ++visited;
            if (Eligible(sprite)) {
                const GraphicsHook::SpritePosition position = Position(sprite);
                const GraphicsHook::InterpolatedSprite* stored = history.Find(position.sprite);
                if (!stored || stored->current.identity != position.identity ||
                    stored->current.layer != position.layer || stored->current.x != position.x ||
                    stored->current.y != position.y || stored->current.image != position.image) return false;
                ++matched;
            }
            sprite = nextSprite(window, sprite, 0);
        }
        return !sprite && matched == history.Size();
    }

    void DrawIntermediate(LONGLONG now)
    {
        if (!currentWindow || !lastUpdate || !history.Size()) return;
        if (!ValidateSprites(currentWindow)) {
            Present(currentWindow);
            ResetHistory();
            return;
        }
        const double fraction = static_cast<double>(now - lastUpdate) * GameUpdatesPerSecond / frequency;
        bool interpolated = false;
        for (size_t i = 0; i < history.Size(); ++i) {
            const auto& item = history.At(i);
            if (!item.interpolate) continue;
            const int x = GraphicsHook::PositionHistory::Interpolate(item.previousX, item.current.x, fraction);
            const int y = GraphicsHook::PositionHistory::Interpolate(item.previousY, item.current.y, fraction);
            if (x != item.current.x || y != item.current.y) {
                interpolated = true;
                modifySprite(currentWindow, reinterpret_cast<RuntimeSprite*>(item.current.sprite),
                    x, y, item.current.image);
            }
        }
        clearSprites(currentWindow);
        updateSprites(currentWindow);
        drawSprites(currentWindow);
        Present(currentWindow);
        InterlockedIncrement(&presentations);
        if (interpolated) InterlockedIncrement(&interpolatedFrames);
        for (size_t i = 0; i < history.Size(); ++i) {
            const auto& item = history.At(i);
            if (item.interpolate) {
                modifySprite(currentWindow, reinterpret_cast<RuntimeSprite*>(item.current.sprite),
                    item.current.x, item.current.y, item.current.image);
            }
        }
        lastPresentation = now;
    }

    void WINAPI ScreenHook(void* window)
    {
        const uintptr_t caller = reinterpret_cast<uintptr_t>(_ReturnAddress());
        const uintptr_t base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
        const LONG thread = static_cast<LONG>(GetCurrentThreadId());
        const LONG ownerThread = InterlockedCompareExchange(&gameThread, 0, 0);
        if (ownerThread && thread != ownerThread) {
            screen(window);
            return;
        }
        if (caller - base != GameScreenReturn || InterlockedCompareExchange(&disabled, 0, 0)) {
            if (ownerThread == thread) ResetHistory();
            Present(window);
            return;
        }
        if (!ownerThread && InterlockedCompareExchange(&gameThread, thread, 0) != 0) {
            Present(window);
            return;
        }
        InstallSettingsMenu(window);
        if (currentWindow && currentWindow != window) ResetHistory();
        currentWindow = window;
        if (!borderlessAttempted && menuWindow) {
            borderlessAttempted = true;
            if (borderlessRequested && !EnterBorderless(window)) ReportFailure(7);
        } else if (borderless && !ResizeContent(window)) {
            if (!RestoreWindow()) OutputDebugStringW(L"[KnyttEnhanced] Could not restore the game window.\n");
            ReportFailure(7);
        }
        if (!Capture(window)) {
            Fail(1);
            Present(window);
            return;
        }
        InterlockedIncrement(&gameUpdates);
        const LONGLONG now = Counter();
        if (!now) {
            Fail(2);
            Present(window);
            InterlockedIncrement(&presentations);
            return;
        }
        lastUpdate = now;
        if (!nextFrame || !history.Size() || (lastPresentation && now - lastPresentation > frequency / 10)) {
            Present(window);
            lastPresentation = now;
            nextFrame = now + (outputFps ? (frequency + outputFps - 1) / outputFps : 0);
        }
    }

    DWORD WINAPI WaitHook(DWORD count, const HANDLE* handles, BOOL all, DWORD milliseconds, DWORD wake)
    {
        const uintptr_t caller = reinterpret_cast<uintptr_t>(_ReturnAddress());
        const uintptr_t base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
        if (caller - base != GameWaitReturn ||
            static_cast<LONG>(GetCurrentThreadId()) != InterlockedCompareExchange(&gameThread, 0, 0) ||
            !currentWindow || milliseconds == INFINITE || !frequency) {
            return waitForMessages(count, handles, all, milliseconds, wake);
        }
        LONGLONG now = Counter();
        if (!now) {
            Fail(2);
            return waitForMessages(count, handles, all, milliseconds, wake);
        }
        const LONGLONG deadline = now + static_cast<LONGLONG>(milliseconds) * frequency / 1000;
        const LONGLONG interval = outputFps ? (frequency + outputFps - 1) / outputFps : 0;
        for (;;) {
            if (now >= nextFrame) {
                DrawIntermediate(now);
                now = Counter();
                if (!now) {
                    Fail(2);
                    return waitForMessages(count, handles, all, milliseconds, wake);
                }
                if (!currentWindow) return waitForMessages(count, handles, all, 0, wake);
                nextFrame += interval;
                if (nextFrame <= now) nextFrame = now + interval;
            }
            if (now >= deadline) return WAIT_TIMEOUT;
            const LONGLONG until = (std::min)(deadline, nextFrame) - now;
            const DWORD wait = static_cast<DWORD>((until * 1000 + frequency - 1) / frequency);
            const DWORD result = waitForMessages(count, handles, all, wait, wake);
            if (result != WAIT_TIMEOUT) return result;
            now = Counter();
            if (!now) {
                Fail(2);
                return waitForMessages(count, handles, all, milliseconds, wake);
            }
        }
    }

    void** FindImport(HMODULE module, const char* dll, const char* name, WORD ordinal)
    {
        const auto base = reinterpret_cast<unsigned char*>(module);
        const auto dos = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
        const auto nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
        const DWORD rva = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress;
        if (!rva) return nullptr;
        auto descriptor = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(base + rva);
        for (; descriptor->Name; ++descriptor) {
            if (_stricmp(reinterpret_cast<char*>(base + descriptor->Name), dll) ||
                !descriptor->OriginalFirstThunk) continue;
            auto names = reinterpret_cast<IMAGE_THUNK_DATA*>(base + descriptor->OriginalFirstThunk);
            auto addresses = reinterpret_cast<IMAGE_THUNK_DATA*>(base + descriptor->FirstThunk);
            for (; names->u1.AddressOfData; ++names, ++addresses) {
                if (name && !IMAGE_SNAP_BY_ORDINAL(names->u1.Ordinal)) {
                    const auto imported = reinterpret_cast<IMAGE_IMPORT_BY_NAME*>(base + names->u1.AddressOfData);
                    if (!std::strcmp(reinterpret_cast<char*>(imported->Name), name))
                        return reinterpret_cast<void**>(&addresses->u1.Function);
                } else if (!name && IMAGE_SNAP_BY_ORDINAL(names->u1.Ordinal) &&
                           IMAGE_ORDINAL(names->u1.Ordinal) == ordinal) {
                    return reinterpret_cast<void**>(&addresses->u1.Function);
                }
            }
        }
        return nullptr;
    }

    bool ReplaceImport(void** slot, void* expected, void* replacement)
    {
        DWORD oldProtection = 0;
        if (!VirtualProtect(slot, sizeof(*slot), PAGE_READWRITE, &oldProtection)) return false;
        void* observed = InterlockedCompareExchangePointer(slot, replacement, expected);
        DWORD ignored = 0;
        if (!VirtualProtect(slot, sizeof(*slot), oldProtection, &ignored)) {
            if (observed == expected) InterlockedCompareExchangePointer(slot, expected, replacement);
            OutputDebugStringW(L"[KnyttEnhanced] Could not restore import-page protection.\n");
            return false;
        }
        return observed == expected;
    }

    bool MouseInputCompatible(const unsigned char* base)
    {
        const unsigned char mouseCall[] = { 0xff, 0x15 };
        const unsigned char mouseGameFlag[] = { 0xf6, 0x40, 0x28, 0x40 };
        const unsigned char mouseAppFlag[] = { 0xf6, 0x41, 0x14, 0x10 };
        uintptr_t gameGlobal = 0, appGlobal = 0;
        std::memcpy(&gameGlobal, base + 0x192d2, sizeof(gameGlobal));
        std::memcpy(&appGlobal, base + 0x192e2, sizeof(appGlobal));
        return std::memcmp(base + 0x192cb, mouseCall, sizeof(mouseCall)) == 0 &&
            std::memcmp(base + 0x192d6, mouseGameFlag, sizeof(mouseGameFlag)) == 0 &&
            std::memcmp(base + 0x192e6, mouseAppFlag, sizeof(mouseAppFlag)) == 0 &&
            gameGlobal == reinterpret_cast<uintptr_t>(base) + 0x504fc &&
            appGlobal == reinterpret_cast<uintptr_t>(base) + 0x504f4;
    }

    bool SupportedRuntime(HMODULE executable, HMODULE runtime)
    {
        const auto base = reinterpret_cast<unsigned char*>(executable);
        const auto dos = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
        if (dos->e_magic != IMAGE_DOS_SIGNATURE) return false;
        const auto nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
        const auto runtimeBase = reinterpret_cast<unsigned char*>(runtime);
        const auto runtimeDos = reinterpret_cast<IMAGE_DOS_HEADER*>(runtimeBase);
        if (runtimeDos->e_magic != IMAGE_DOS_SIGNATURE) return false;
        const auto runtimeNt = reinterpret_cast<IMAGE_NT_HEADERS*>(runtimeBase + runtimeDos->e_lfanew);
        const unsigned char screenCall[] = { 0xe8, 0xc0, 0xf1, 0x02, 0x00 };
        const unsigned char waitCall[] = { 0x68, 0xff, 0x00, 0x00, 0x00, 0x51,
                                            0x6a, 0x00, 0x6a, 0x00, 0x6a, 0x00, 0xff, 0xd5 };
        return nt->Signature == IMAGE_NT_SIGNATURE && runtimeNt->Signature == IMAGE_NT_SIGNATURE &&
            nt->FileHeader.Machine == IMAGE_FILE_MACHINE_I386 &&
            runtimeNt->FileHeader.Machine == IMAGE_FILE_MACHINE_I386 &&
            nt->FileHeader.TimeDateStamp == 0x46a21d9a && nt->OptionalHeader.SizeOfImage == 0x59000 &&
            runtimeNt->FileHeader.TimeDateStamp == 0x46a2178a && runtimeNt->OptionalHeader.SizeOfImage == 0x4b000 &&
            std::memcmp(base + 0x1a139, screenCall, sizeof(screenCall)) == 0 &&
            std::memcmp(base + 0x296f, waitCall, sizeof(waitCall)) == 0 &&
            MouseInputCompatible(base);
    }
}

bool GraphicsHook::Install()
{
    HMODULE executable = GetModuleHandleW(nullptr);
    HMODULE runtime = GetModuleHandleW(L"MMFS2.dll");
    if (!executable || !runtime || !SupportedRuntime(executable, runtime)) {
        InterlockedExchange(&failure, 3);
        return false;
    }
    if (!LoadFrameLimit()) {
        InterlockedExchange(&failure, 6);
        return false;
    }
    screen = reinterpret_cast<ScreenFunction>(GetProcAddress(runtime, MAKEINTRESOURCEA(62)));
    clearSprites = reinterpret_cast<ScreenFunction>(GetProcAddress(runtime, MAKEINTRESOURCEA(59)));
    drawSprites = reinterpret_cast<ScreenFunction>(GetProcAddress(runtime, MAKEINTRESOURCEA(60)));
    updateSprites = reinterpret_cast<ScreenFunction>(GetProcAddress(runtime, MAKEINTRESOURCEA(61)));
    modifySprite = reinterpret_cast<ModifySpriteFunction>(GetProcAddress(runtime, MAKEINTRESOURCEA(75)));
    firstSprite = reinterpret_cast<FirstSpriteFunction>(GetProcAddress(runtime, MAKEINTRESOURCEA(819)));
    nextSprite = reinterpret_cast<NextSpriteFunction>(GetProcAddress(runtime, MAKEINTRESOURCEA(820)));
    const uintptr_t runtimeBase = reinterpret_cast<uintptr_t>(runtime);
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    waitForMessages = user32 ? reinterpret_cast<WaitFunction>(
        GetProcAddress(user32, "MsgWaitForMultipleObjects")) : nullptr;
    screenToClient = user32 ? reinterpret_cast<ScreenToClientFunction>(
        GetProcAddress(user32, "ScreenToClient")) : nullptr;
    void** screenSlot = FindImport(executable, "MMFS2.dll", nullptr, 62);
    void** waitSlot = FindImport(executable, "USER32.dll", "MsgWaitForMultipleObjects", 0);
    void** mouseSlot = FindImport(executable, "USER32.dll", "ScreenToClient", 0);
    uintptr_t mouseCallTarget = 0;
    std::memcpy(&mouseCallTarget, reinterpret_cast<unsigned char*>(executable) + 0x192cd,
        sizeof(mouseCallTarget));
    LARGE_INTEGER counterFrequency = {};
    if (reinterpret_cast<uintptr_t>(screen) != runtimeBase + 0x6e60 ||
        reinterpret_cast<uintptr_t>(clearSprites) != runtimeBase + 0xcd30 ||
        reinterpret_cast<uintptr_t>(drawSprites) != runtimeBase + 0xd200 ||
        reinterpret_cast<uintptr_t>(updateSprites) != runtimeBase + 0xccc0 ||
        reinterpret_cast<uintptr_t>(modifySprite) != runtimeBase + 0xb6b0 ||
        reinterpret_cast<uintptr_t>(firstSprite) != runtimeBase + 0xad40 ||
        reinterpret_cast<uintptr_t>(nextSprite) != runtimeBase + 0xad90 ||
        !waitForMessages || !screenToClient || !screenSlot || !waitSlot || !mouseSlot ||
        mouseCallTarget != reinterpret_cast<uintptr_t>(mouseSlot) ||
        !QueryPerformanceFrequency(&counterFrequency) || counterFrequency.QuadPart < 240) {
        InterlockedExchange(&failure, 4);
        return false;
    }
    frequency = counterFrequency.QuadPart;
    if (!ReplaceImport(mouseSlot, reinterpret_cast<void*>(screenToClient), reinterpret_cast<void*>(&ScreenToClientHook))) {
        InterlockedExchange(&failure, 4);
        return false;
    }
    if (!ReplaceImport(waitSlot, reinterpret_cast<void*>(waitForMessages), reinterpret_cast<void*>(&WaitHook))) {
        if (!ReplaceImport(mouseSlot, reinterpret_cast<void*>(&ScreenToClientHook), reinterpret_cast<void*>(screenToClient)))
            OutputDebugStringW(L"[KnyttEnhanced] Could not restore the mouse-coordinate import.\n");
        InterlockedExchange(&failure, 4);
        return false;
    }
    InterlockedExchange(&active, 1);
    if (!ReplaceImport(screenSlot, reinterpret_cast<void*>(screen), reinterpret_cast<void*>(&ScreenHook))) {
        InterlockedExchange(&active, 0);
        if (!ReplaceImport(waitSlot, reinterpret_cast<void*>(&WaitHook), reinterpret_cast<void*>(waitForMessages)))
            OutputDebugStringW(L"[KnyttEnhanced] Could not restore the message-wait import.\n");
        if (!ReplaceImport(mouseSlot, reinterpret_cast<void*>(&ScreenToClientHook), reinterpret_cast<void*>(screenToClient)))
            OutputDebugStringW(L"[KnyttEnhanced] Could not restore the mouse-coordinate import.\n");
        InterlockedExchange(&failure, 4);
        return false;
    }
    return true;
}

const wchar_t* GraphicsHook::TakeFailure()
{
    switch (InterlockedExchange(&failure, 0)) {
    case 1: return L"Too many sprites for position smoothing. The original renderer will be used.";
    case 2: return L"The performance timer failed. The original renderer will be used.";
    case 3: return L"This game runtime is not supported by position smoothing. The original renderer will be used.";
    case 4: return L"Position smoothing could not be initialized. The original renderer will be used.";
    case 5: return L"The frame-limit menu could not be created. Position smoothing remains active.";
    case 6: return L"Could not load valid graphics settings or locate KnyttEnhanced.ini. The original renderer will be used.";
    case 7: return L"Could not start borderless mode. The game will remain windowed.";
    case 8: return L"Could not translate mouse coordinates in borderless mode.";
    default: return nullptr;
    }
}

void GraphicsHook::ReadStatistics(Statistics& statistics)
{
    statistics.gameUpdates = static_cast<unsigned long>(InterlockedCompareExchange(&gameUpdates, 0, 0));
    statistics.presentations = static_cast<unsigned long>(InterlockedCompareExchange(&presentations, 0, 0));
    statistics.interpolatedFrames = static_cast<unsigned long>(InterlockedCompareExchange(&interpolatedFrames, 0, 0));
    statistics.active = InterlockedCompareExchange(&active, 0, 0) != 0;
    statistics.menuStatus = static_cast<unsigned long>(InterlockedCompareExchange(&menuStatus, 0, 0));
    statistics.renderThread = static_cast<unsigned long>(InterlockedCompareExchange(&gameThread, 0, 0));
    statistics.windowThread = static_cast<unsigned long>(InterlockedCompareExchange(&menuWindowThread, 0, 0));
}

// Minimale Win32-Deklarationen fuer den freistehenden Build (clang + lld, ohne Windows-SDK).
#pragma once
#include <stdint.h>
#include <stddef.h>

typedef int BOOL;
typedef uint8_t BYTE;
typedef uint16_t WORD;
typedef uint32_t DWORD;
typedef int32_t LONG;
typedef uint32_t UINT;
typedef void* HANDLE;
typedef void* HWND;
typedef void* HMODULE;
typedef void* HINSTANCE;
typedef void* HICON;
typedef void* HCURSOR;
typedef void* HBRUSH;
typedef void* HMENU;
typedef uint64_t WPARAM;
typedef int64_t LPARAM;
typedef int64_t LRESULT;
typedef long HRESULT;
typedef wchar_t WCHAR;
typedef uint64_t SIZE_T;
typedef void* FARPROC;
typedef LRESULT(__stdcall* WNDPROC)(HWND, UINT, WPARAM, LPARAM);
typedef DWORD(__stdcall* THREADPROC)(void*);

#define WINAPI __stdcall
#define IMPORT extern "C" __declspec(dllimport)

#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)
#define GENERIC_READ 0x80000000u
#define GENERIC_WRITE 0x40000000u
#define FILE_SHARE_READ 1
#define FILE_SHARE_WRITE 2
#define FILE_SHARE_DELETE 4
#define CREATE_ALWAYS 2
#define OPEN_EXISTING 3
#define OPEN_ALWAYS 4
#define FILE_ATTRIBUTE_NORMAL 0x80
#define FILE_END 2
#define INVALID_FILE_ATTRIBUTES 0xFFFFFFFFu
#define FILE_ATTRIBUTE_DIRECTORY 0x10
#define MOVEFILE_REPLACE_EXISTING 1
#define PAGE_READWRITE 4
#define PAGE_EXECUTE_READWRITE 0x40
#define MEM_COMMIT 0x1000
#define HANDLE_FLAG_INHERIT 1
#define STARTF_USESTDHANDLES 0x100
#define STARTF_USESHOWWINDOW 1
#define CREATE_NO_WINDOW 0x08000000
#define INFINITE 0xFFFFFFFFu
#define WAIT_OBJECT_0 0
#define CP_UTF8 65001

#define PM_NOREMOVE 0
#define PM_REMOVE 1
#define WM_NULL 0
#define WM_DESTROY 2
#define WM_CLOSE 0x10
#define WM_QUIT 0x12
#define WM_ENDSESSION 0x16
#define WM_KEYDOWN 0x100
#define WM_KEYUP 0x101
#define WM_CHAR 0x102
#define WM_SYSKEYDOWN 0x104
#define WM_SYSKEYUP 0x105
#define WM_SYSCHAR 0x106
#define WM_SYSCOMMAND 0x112
#define WM_INPUT 0x00FF
#define WM_MOUSEFIRST 0x200
#define WM_MOUSELAST 0x20E
#define WM_KEYFIRST 0x100
#define WM_KEYLAST 0x109
#define WM_PAINT 0x0F
#define WM_ACTIVATE 6
#define SC_KEYMENU 0xF100
#define SC_CLOSE 0xF060
#define WS_OVERLAPPEDWINDOW 0x00CF0000
#define WS_VISIBLE 0x10000000
#define WS_POPUP 0x80000000
#define WS_EX_TOPMOST 0x8
#define WS_EX_APPWINDOW 0x40000
#define SW_SHOW 5
#define SW_SHOWNORMAL 1
#define CW_USEDEFAULT ((int)0x80000000)
#define KEYEVENTF_KEYUP 2
#define GWLP_WNDPROC (-4)
#define SM_CXSCREEN 0
#define SM_CYSCREEN 1

#define VK_BACK 0x08
#define VK_TAB 0x09
#define VK_RETURN 0x0D
#define VK_SHIFT 0x10
#define VK_CONTROL 0x11
#define VK_MENU 0x12
#define VK_ESCAPE 0x1B
#define VK_SPACE 0x20
#define VK_PRIOR 0x21
#define VK_NEXT 0x22
#define VK_END 0x23
#define VK_HOME 0x24
#define VK_LEFT 0x25
#define VK_UP 0x26
#define VK_RIGHT 0x27
#define VK_DOWN 0x28
#define VK_F1 0x70
#define VK_LWIN 0x5B
#define VK_RWIN 0x5C

#define XINPUT_GAMEPAD_DPAD_UP 0x0001
#define XINPUT_GAMEPAD_DPAD_DOWN 0x0002
#define XINPUT_GAMEPAD_DPAD_LEFT 0x0004
#define XINPUT_GAMEPAD_DPAD_RIGHT 0x0008
#define XINPUT_GAMEPAD_START 0x0010
#define XINPUT_GAMEPAD_BACK 0x0020
#define XINPUT_GAMEPAD_LEFT_THUMB 0x0040
#define XINPUT_GAMEPAD_RIGHT_THUMB 0x0080
#define XINPUT_GAMEPAD_LEFT_SHOULDER 0x0100
#define XINPUT_GAMEPAD_RIGHT_SHOULDER 0x0200
#define XINPUT_GAMEPAD_A 0x1000
#define XINPUT_GAMEPAD_B 0x2000
#define XINPUT_GAMEPAD_X 0x4000
#define XINPUT_GAMEPAD_Y 0x8000

struct POINT { LONG x, y; };
struct RECT { LONG left, top, right, bottom; };
struct MSG { HWND hwnd; UINT message; WPARAM wParam; LPARAM lParam; DWORD time; POINT pt; DWORD lPrivate; };
struct WNDCLASSEXW {
    UINT cbSize; UINT style; WNDPROC lpfnWndProc; int cbClsExtra; int cbWndExtra; HINSTANCE hInstance;
    HICON hIcon; HCURSOR hCursor; HBRUSH hbrBackground; const WCHAR* lpszMenuName; const WCHAR* lpszClassName; HICON hIconSm;
};
struct SECURITY_ATTRIBUTES { DWORD nLength; void* lpSecurityDescriptor; BOOL bInheritHandle; };
struct STARTUPINFOW {
    DWORD cb; WCHAR* lpReserved; WCHAR* lpDesktop; WCHAR* lpTitle; DWORD dwX, dwY, dwXSize, dwYSize, dwXCountChars, dwYCountChars,
        dwFillAttribute, dwFlags; WORD wShowWindow; WORD cbReserved2; BYTE* lpReserved2; HANDLE hStdInput, hStdOutput, hStdError;
};
struct PROCESS_INFORMATION { HANDLE hProcess; HANDLE hThread; DWORD dwProcessId; DWORD dwThreadId; };
struct SYSTEMTIME { WORD wYear, wMonth, wDayOfWeek, wDay, wHour, wMinute, wSecond, wMilliseconds; };
struct CRITICAL_SECTION { void* a; LONG b; LONG c; HANDLE d; HANDLE e; uint64_t f; };
struct MEMORY_BASIC_INFORMATION { void* BaseAddress; void* AllocationBase; DWORD AllocationProtect; WORD PartitionId; SIZE_T RegionSize; DWORD State; DWORD Protect; DWORD Type; };
struct XINPUT_GAMEPAD { WORD wButtons; BYTE bLeftTrigger; BYTE bRightTrigger; short sThumbLX, sThumbLY, sThumbRX, sThumbRY; };
struct XINPUT_STATE { DWORD dwPacketNumber; XINPUT_GAMEPAD Gamepad; };
struct GUID { uint32_t d1; uint16_t d2, d3; uint8_t d4[8]; };
struct LARGE_INTEGER_ { int64_t q; };

// PE-Strukturen (nur was der IAT-Hook braucht)
struct IMAGE_IMPORT_DESCRIPTOR { DWORD OriginalFirstThunk; DWORD TimeDateStamp; DWORD ForwarderChain; DWORD Name; DWORD FirstThunk; };

IMPORT HMODULE WINAPI GetModuleHandleW(const WCHAR*);
IMPORT DWORD WINAPI GetModuleFileNameW(HMODULE, WCHAR*, DWORD);
IMPORT HMODULE WINAPI LoadLibraryW(const WCHAR*);
IMPORT FARPROC WINAPI GetProcAddress(HMODULE, const char*);
IMPORT UINT WINAPI GetSystemDirectoryW(WCHAR*, UINT);
IMPORT HANDLE WINAPI CreateFileW(const WCHAR*, DWORD, DWORD, SECURITY_ATTRIBUTES*, DWORD, DWORD, HANDLE);
IMPORT BOOL WINAPI WriteFile(HANDLE, const void*, DWORD, DWORD*, void*);
IMPORT BOOL WINAPI ReadFile(HANDLE, void*, DWORD, DWORD*, void*);
IMPORT BOOL WINAPI CloseHandle(HANDLE);
IMPORT DWORD WINAPI GetFileSize(HANDLE, DWORD*);
IMPORT DWORD WINAPI SetFilePointer(HANDLE, LONG, LONG*, DWORD);
IMPORT BOOL WINAPI CreateDirectoryW(const WCHAR*, SECURITY_ATTRIBUTES*);
IMPORT BOOL WINAPI MoveFileExW(const WCHAR*, const WCHAR*, DWORD);
IMPORT BOOL WINAPI DeleteFileW(const WCHAR*);
IMPORT DWORD WINAPI GetFileAttributesW(const WCHAR*);
IMPORT BOOL WINAPI CreatePipe(HANDLE*, HANDLE*, SECURITY_ATTRIBUTES*, DWORD);
IMPORT BOOL WINAPI SetHandleInformation(HANDLE, DWORD, DWORD);
IMPORT BOOL WINAPI CreateProcessW(const WCHAR*, WCHAR*, SECURITY_ATTRIBUTES*, SECURITY_ATTRIBUTES*, BOOL, DWORD, void*, const WCHAR*, STARTUPINFOW*, PROCESS_INFORMATION*);
IMPORT BOOL WINAPI TerminateProcess(HANDLE, UINT);
IMPORT DWORD WINAPI WaitForSingleObject(HANDLE, DWORD);
IMPORT HANDLE WINAPI CreateThread(SECURITY_ATTRIBUTES*, SIZE_T, THREADPROC, void*, DWORD, DWORD*);
IMPORT void WINAPI Sleep(DWORD);
IMPORT uint64_t WINAPI GetTickCount64();
IMPORT void WINAPI GetLocalTime(SYSTEMTIME*);
IMPORT DWORD WINAPI GetCurrentThreadId();
IMPORT DWORD WINAPI GetCurrentProcessId();
IMPORT BOOL WINAPI VirtualProtect(void*, SIZE_T, DWORD, DWORD*);
IMPORT SIZE_T WINAPI VirtualQuery(const void*, MEMORY_BASIC_INFORMATION*, SIZE_T);
IMPORT HANDLE WINAPI GetProcessHeap();
IMPORT void* WINAPI HeapAlloc(HANDLE, DWORD, SIZE_T);
IMPORT void* WINAPI HeapReAlloc(HANDLE, DWORD, void*, SIZE_T);
IMPORT BOOL WINAPI HeapFree(HANDLE, DWORD, void*);
IMPORT void WINAPI InitializeCriticalSection(CRITICAL_SECTION*);
IMPORT void WINAPI EnterCriticalSection(CRITICAL_SECTION*);
IMPORT void WINAPI LeaveCriticalSection(CRITICAL_SECTION*);
IMPORT DWORD WINAPI GetEnvironmentVariableW(const WCHAR*, WCHAR*, DWORD);
IMPORT int WINAPI MultiByteToWideChar(UINT, DWORD, const char*, int, WCHAR*, int);
IMPORT int WINAPI WideCharToMultiByte(UINT, DWORD, const WCHAR*, int, char*, int, const char*, BOOL*);
IMPORT WORD WINAPI GetUserDefaultUILanguage();
IMPORT DWORD WINAPI GetLastError();
IMPORT BOOL WINAPI PeekNamedPipe(HANDLE, void*, DWORD, DWORD*, DWORD*, DWORD*);
IMPORT BOOL WINAPI GetExitCodeProcess(HANDLE, DWORD*);
IMPORT BOOL WINAPI QueryPerformanceCounter(LARGE_INTEGER_*);
IMPORT BOOL WINAPI QueryPerformanceFrequency(LARGE_INTEGER_*);
IMPORT BOOL WINAPI FlushFileBuffers(HANDLE);
IMPORT void WINAPI OutputDebugStringW(const WCHAR*);
IMPORT DWORD WINAPI GetModuleFileNameA(HMODULE, char*, DWORD);

IMPORT short WINAPI GetAsyncKeyState(int);
IMPORT BOOL WINAPI PeekMessageA(MSG*, HWND, UINT, UINT, UINT);
IMPORT BOOL WINAPI PeekMessageW(MSG*, HWND, UINT, UINT, UINT);
IMPORT BOOL WINAPI TranslateMessage(const MSG*);
IMPORT LRESULT WINAPI DispatchMessageW(const MSG*);
IMPORT LRESULT WINAPI DispatchMessageA(const MSG*);
IMPORT HWND WINAPI CreateWindowExW(DWORD, const WCHAR*, const WCHAR*, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, void*);
IMPORT LRESULT WINAPI DefWindowProcW(HWND, UINT, WPARAM, LPARAM);
IMPORT WORD WINAPI RegisterClassExW(const WNDCLASSEXW*);
IMPORT BOOL WINAPI ShowWindow(HWND, int);
IMPORT BOOL WINAPI UpdateWindow(HWND);
IMPORT BOOL WINAPI SetForegroundWindow(HWND);
IMPORT HWND WINAPI GetForegroundWindow();
IMPORT DWORD WINAPI GetWindowThreadProcessId(HWND, DWORD*);
IMPORT BOOL WINAPI AttachThreadInput(DWORD, DWORD, BOOL);
IMPORT BOOL WINAPI BringWindowToTop(HWND);
IMPORT HWND WINAPI SetFocus(HWND);
IMPORT HWND WINAPI SetActiveWindow(HWND);
IMPORT BOOL WINAPI DestroyWindow(HWND);
IMPORT void WINAPI keybd_event(BYTE, BYTE, DWORD, uint64_t);
IMPORT int WINAPI GetClassNameW(HWND, WCHAR*, int);
IMPORT BOOL WINAPI IsWindow(HWND);
IMPORT BOOL WINAPI SetWindowTextW(HWND, const WCHAR*);
IMPORT int WINAPI GetSystemMetrics(int);
IMPORT BOOL WINAPI PostMessageW(HWND, UINT, WPARAM, LPARAM);
IMPORT HCURSOR WINAPI LoadCursorW(HINSTANCE, const WCHAR*);

IMPORT HINSTANCE WINAPI ShellExecuteW(HWND, const WCHAR*, const WCHAR*, const WCHAR*, const WCHAR*, int);

IMPORT HRESULT WINAPI CoInitializeEx(void*, DWORD);
IMPORT void WINAPI CoUninitialize();
IMPORT HRESULT WINAPI CoCreateInstance(const GUID*, void*, DWORD, const GUID*, void**);
IMPORT void WINAPI CoTaskMemFree(void*);

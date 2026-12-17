/*
 * Sign checker - Win32 GUI front end for the inline-assembly check_sign().
 *
 * Build (MinGW / MSYS2 gcc on Windows):
 *     gcc sign_gui.c -o sign_gui.exe -mwindows
 */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <limits.h>

#define ID_EDIT   101
#define ID_BUTTON 102
#define ID_RESULT 103

/* Same assembly routine as the original: returns 1, -1 or 0 */
int check_sign(int num) {
    int status = 0;

    __asm__ __volatile__ (
        "testl %1, %1\n\t"
        "js 1f\n\t"
        "jz 2f\n\t"
        "movl $1, %0\n\t"
        "jmp 3f\n"
        "1:\n\t"
        "movl $-1, %0\n\t"
        "jmp 3f\n"
        "2:\n\t"
        "movl $0, %0\n"
        "3:\n\t"
        : "=r" (status)
        : "r" (num)
        : "cc"
    );

    return status;
}

static HWND hEdit, hResult;

static void do_check(HWND hwnd) {
    char buf[64], out[128];
    char *end;
    long v;

    GetWindowTextA(hEdit, buf, sizeof buf);

    errno = 0;
    v = strtol(buf, &end, 10);
    while (*end == ' ' || *end == '\t') end++;

    if (buf[0] == '\0' || end == buf || *end != '\0' || errno == ERANGE ||
        v > INT_MAX || v < INT_MIN) {
        SetWindowTextA(hResult, "Invalid input. Enter a valid integer.");
        SetFocus(hEdit);
        SendMessageA(hEdit, EM_SETSEL, 0, -1);
        return;
    }

    int value  = (int)v;
    int result = check_sign(value);

    if (result > 0)      snprintf(out, sizeof out, "%d is positive (+ve).", value);
    else if (result < 0) snprintf(out, sizeof out, "%d is negative (-ve).", value);
    else                 snprintf(out, sizeof out, "%d is zero.", value);

    SetWindowTextA(hResult, out);
    (void)hwnd;
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        HFONT font = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
        HWND h;

        h = CreateWindowA("STATIC", "Enter an integer:", WS_CHILD | WS_VISIBLE,
                          20, 20, 300, 20, hwnd, NULL, NULL, NULL);
        SendMessageA(h, WM_SETFONT, (WPARAM)font, TRUE);

        hEdit = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
                          WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                          20, 45, 200, 24, hwnd, (HMENU)ID_EDIT, NULL, NULL);
        SendMessageA(hEdit, WM_SETFONT, (WPARAM)font, TRUE);

        h = CreateWindowA("BUTTON", "Check Sign",
                          WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
                          235, 44, 100, 26, hwnd, (HMENU)ID_BUTTON, NULL, NULL);
        SendMessageA(h, WM_SETFONT, (WPARAM)font, TRUE);

        hResult = CreateWindowA("STATIC", "Result will appear here.",
                          WS_CHILD | WS_VISIBLE | SS_LEFT,
                          20, 90, 315, 24, hwnd, (HMENU)ID_RESULT, NULL, NULL);
        SendMessageA(hResult, WM_SETFONT, (WPARAM)font, TRUE);

        SetFocus(hEdit);
        return 0;
    }
    case WM_COMMAND:
        if (LOWORD(wp) == ID_BUTTON || LOWORD(wp) == IDOK)
            do_check(hwnd);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR cmd, int show) {
    WNDCLASSA wc = {0};
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInst;
    wc.hCursor       = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = "SignCheckerWnd";
    RegisterClassA(&wc);

    RECT r = {0, 0, 360, 140};
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    AdjustWindowRect(&r, style, FALSE);

    HWND hwnd = CreateWindowA("SignCheckerWnd", "Sign Checker (inline asm)", style,
                              CW_USEDEFAULT, CW_USEDEFAULT,
                              r.right - r.left, r.bottom - r.top,
                              NULL, NULL, hInst, NULL);
    ShowWindow(hwnd, show);
    UpdateWindow(hwnd);

    MSG m;
    while (GetMessageA(&m, NULL, 0, 0) > 0) {
        if (!IsDialogMessageA(hwnd, &m)) {
            TranslateMessage(&m);
            DispatchMessageA(&m);
        }
    }
    return (int)m.wParam;
}

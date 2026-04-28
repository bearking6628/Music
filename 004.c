#include <windows.h>
#include <stdio.h>

#define ID_BTN_RUN   1
#define ID_BTN_PASTE 2
#define ID_CHK_HIDE  3

HWND hEdit, hCheckHide;
HANDLE hProcess = NULL; // 用來追蹤 yt-dlp 狀態
int g_status = 0;       // 0: 待機中, 1: 執行中, 2: 背景執行中

// --- 狀態燈繪製函數 ---
void DrawStatusLight(HWND hwnd) {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hwnd, &ps);
    RECT rect;
    GetClientRect(hwnd, &rect);

    // 計算位置：右上角距離邊界 40
    int boxW = 150; // 五個全形字約 150 像素
    int boxH = 30;
    RECT statusRect = { rect.right - boxW - 40, 40, rect.right - 40, 40 + boxH };

    HBRUSH hBrush;
    COLORREF textColor;
    const char* text;

    if (g_status == 0) {
        hBrush = CreateSolidBrush(RGB(255, 0, 0)); // 紅底
        textColor = RGB(255, 255, 255);           // 白字
        text = "　待機中　"; 
    } else if (g_status == 1) {
        hBrush = CreateSolidBrush(RGB(0, 255, 0)); // 綠底
        textColor = RGB(0, 0, 0);                 // 黑字
        text = "　執行中　";
    } else {
        hBrush = CreateSolidBrush(RGB(255, 255, 0)); // 黃底
        textColor = RGB(0, 0, 0);                   // 黑字
        text = "背景執行中";
    }

    FillRect(hdc, &statusRect, hBrush);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, textColor);

    // 設置粗體字
    HFONT hFont = CreateFont(20, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 
                             OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, 
                             VARIABLE_PITCH, "Microsoft JhengHei");
    SelectObject(hdc, hFont);

    DrawText(hdc, text, -1, &statusRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    DeleteObject(hBrush);
    DeleteObject(hFont);
    EndPaint(hwnd, &ps);
}

// --- 執行 yt-dlp ---
void RunYTDLP(HWND hwnd) {
    char url[512], args[1024];
    GetWindowText(hEdit, url, sizeof(url));
    if (strlen(url) == 0) return;

    int isHidden = (SendMessage(hCheckHide, BM_GETCHECK, 0, 0) == BST_CHECKED);
    sprintf(args, "yt-dlp --live-from-start --output \"Z:%%(title)s.%%(ext)s\" -f bv+ba \"%s\"", url);

    STARTUPINFO si = { sizeof(si) };
    PROCESS_INFORMATION pi;
    if (isHidden) {
        si.dwFlags = STARTF_USESHOWWINDOW;
        si.wShowWindow = SW_HIDE;
    }

    // 建立行程
    if (CreateProcess(NULL, args, NULL, NULL, FALSE, isHidden ? CREATE_NO_WINDOW : 0, NULL, NULL, &si, &pi)) {
        hProcess = pi.hProcess;
        CloseHandle(pi.hThread);
        g_status = isHidden ? 2 : 1;
        InvalidateRect(hwnd, NULL, TRUE); // 觸發重繪狀態燈
        SetTimer(hwnd, 1, 1000, NULL);    // 開啟計時器檢查狀態
    }
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch(msg) {
        case WM_CREATE:
            CreateWindow("STATIC", "YouTube 網址：", WS_VISIBLE | WS_CHILD, 20, 20, 100, 20, hwnd, NULL, NULL, NULL);
            hEdit = CreateWindow("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL, 20, 45, 250, 25, hwnd, NULL, NULL, NULL);
            CreateWindow("BUTTON", "貼上網址", WS_VISIBLE | WS_CHILD, 20, 80, 80, 30, hwnd, (HMENU)ID_BTN_PASTE, NULL, NULL);
            CreateWindow("BUTTON", "開始執行", WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON, 110, 80, 100, 30, hwnd, (HMENU)ID_BTN_RUN, NULL, NULL);
            hCheckHide = CreateWindow("BUTTON", "隱藏執行視窗", WS_VISIBLE | WS_CHILD | BS_AUTOCHECKBOX, 20, 120, 150, 25, hwnd, (HMENU)ID_CHK_HIDE, NULL, NULL);
            break;

        case WM_TIMER: // 每秒檢查一次行程是否結束
            if (hProcess) {
                DWORD exitCode;
                GetExitCodeProcess(hProcess, &exitCode);
                if (exitCode != STILL_ACTIVE) {
                    CloseHandle(hProcess);
                    hProcess = NULL;
                    g_status = 0;
                    KillTimer(hwnd, 1);
                    InvalidateRect(hwnd, NULL, TRUE);
                    MessageBox(hwnd, "執行完成！", "通知", MB_OK);
                }
            }
            break;

        case WM_COMMAND:
            if (LOWORD(wParam) == ID_BTN_PASTE) {
                OpenClipboard(NULL);
                HANDLE hData = GetClipboardData(CF_TEXT);
                if (hData) { SetWindowText(hEdit, (char*)GlobalLock(hData)); GlobalUnlock(hData); }
                CloseClipboard();
            }
            if (LOWORD(wParam) == ID_BTN_RUN && g_status == 0) RunYTDLP(hwnd);
            break;

        case WM_PAINT:
            DrawStatusLight(hwnd);
            break;

        case WM_DESTROY:
            PostQuitMessage(0);
            break;

        default:
            return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR lpCmd, int nShow) {
    WNDCLASS wc = {0};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW+1);
    wc.lpszClassName = "YTDLP_STATUS";
    RegisterClass(&wc);
    HWND hwnd = CreateWindow("YTDLP_STATUS", "yt-dlp 指令工具", WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, 500, 220, NULL, NULL, hInst, NULL);
    MSG msg;
    while(GetMessage(&msg, NULL, 0, 0)) { TranslateMessage(&msg); DispatchMessage(&msg); }
    return 0;
}

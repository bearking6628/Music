#include <windows.h>
#include <stdio.h>
#include <commctrl.h> // 必須包含此標頭檔處理拉桿

#pragma comment(lib, "comctl32.lib") // 告訴連結器使用通用控制項庫

#define ID_BTN_RUN   1
#define ID_BTN_PASTE 2
#define ID_CHK_HIDE  3
#define ID_CHK_TOP   4
#define ID_SLIDER_ALPHA 5

HWND hEdit, hCheckHide, hCheckTop, hTrack;
HANDLE hProcess = NULL; 
int g_status = 0; // 0: 待機, 1: 執行, 2: 背景執行

// --- 調整透明度的函數 ---
void SetOpacity(HWND hwnd, int value) {
    // value 為 0-255，其中 255 是完全不透明
    SetLayeredWindowAttributes(hwnd, 0, (BYTE)value, LWA_ALPHA);
}

// --- 繪製狀態燈 ---
void DrawStatusLight(HWND hwnd) {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hwnd, &ps);
    RECT rect;
    GetClientRect(hwnd, &rect);
    int boxW = 150, boxH = 35;
    RECT statusRect = { rect.right - boxW - 40, 40, rect.right - 40, 40 + boxH };
    HBRUSH hBrush;
    COLORREF textColor;
    const char* text;

    if (g_status == 0) { hBrush = CreateSolidBrush(RGB(255, 0, 0)); textColor = RGB(255, 255, 255); text = "　待機中　"; }
    else if (g_status == 1) { hBrush = CreateSolidBrush(RGB(0, 255, 0)); textColor = RGB(0, 0, 0); text = "　執行中　"; }
    else { hBrush = CreateSolidBrush(RGB(255, 255, 0)); textColor = RGB(0, 0, 0); text = "背景執行中"; }

    FillRect(hdc, &statusRect, hBrush);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, textColor);
    HFONT hFont = CreateFont(22, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, VARIABLE_PITCH, "Microsoft JhengHei");
    SelectObject(hdc, hFont);
    DrawText(hdc, text, -1, &statusRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    DeleteObject(hBrush); DeleteObject(hFont);
    EndPaint(hwnd, &ps);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch(msg) {
        case WM_CREATE: {
            // 初始化通用控制項 (Trackbar 需要)
            InitCommonControls();

            // 1. YouTube 網址標籤 (增加寬度到 200 避免遮擋)
            CreateWindow("STATIC", "YouTube 網址：", WS_VISIBLE | WS_CHILD, 20, 20, 200, 20, hwnd, NULL, NULL, NULL);
            hEdit = CreateWindow("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL, 20, 45, 250, 25, hwnd, NULL, NULL, NULL);
            
            // 2. 按鈕
            CreateWindow("BUTTON", "貼上網址", WS_VISIBLE | WS_CHILD, 20, 80, 80, 30, hwnd, (HMENU)ID_BTN_PASTE, NULL, NULL);
            CreateWindow("BUTTON", "開始執行", WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON, 110, 80, 100, 30, hwnd, (HMENU)ID_BTN_RUN, NULL, NULL);
            
            // 3. 勾選框
            hCheckHide = CreateWindow("BUTTON", "隱藏執行視窗", WS_VISIBLE | WS_CHILD | BS_AUTOCHECKBOX, 20, 120, 120, 25, hwnd, (HMENU)ID_CHK_HIDE, NULL, NULL);
            hCheckTop = CreateWindow("BUTTON", "視窗最上層顯示", WS_VISIBLE | WS_CHILD | BS_AUTOCHECKBOX, 150, 120, 150, 25, hwnd, (HMENU)ID_CHK_TOP, NULL, NULL);
            
            // 4. 透明度拉桿 (Trackbar)
            CreateWindow("STATIC", "透明度：", WS_VISIBLE | WS_CHILD, 20, 160, 60, 20, hwnd, NULL, NULL, NULL);
            hTrack = CreateWindow(TRACKBAR_CLASS, "Trackbar", WS_VISIBLE | WS_CHILD | TBS_AUTOTICKS, 80, 155, 200, 30, hwnd, (HMENU)ID_SLIDER_ALPHA, NULL, NULL);
            
            // 設定拉桿範圍 50-255 (避免完全透明看不見視窗)
            SendMessage(hTrack, TBM_SETRANGE, TRUE, MAKELONG(50, 255));
            SendMessage(hTrack, TBM_SETPOS, TRUE, 255);
            break;
        }

        case WM_HSCROLL: // 監聽拉桿移動
            if ((HWND)lParam == hTrack) {
                int pos = SendMessage(hTrack, TBM_GETPOS, 0, 0);
                SetOpacity(hwnd, pos);
            }
            break;

        case WM_TIMER:
            if (hProcess) {
                DWORD exitCode;
                GetExitCodeProcess(hProcess, &exitCode);
                if (exitCode != STILL_ACTIVE) {
                    CloseHandle(hProcess); hProcess = NULL; g_status = 0;
                    KillTimer(hwnd, 1); InvalidateRect(hwnd, NULL, TRUE);
                }
            }
            break;

        case WM_COMMAND:
            if (LOWORD(wParam) == ID_BTN_PASTE) {
                if (OpenClipboard(NULL)) {
                    HANDLE hData = GetClipboardData(CF_TEXT);
                    if (hData) { SetWindowText(hEdit, (char*)GlobalLock(hData)); GlobalUnlock(hData); }
                    CloseClipboard();
                }
            }
            if (LOWORD(wParam) == ID_BTN_RUN && g_status == 0) {
                char url[512], args[1024];
                GetWindowText(hEdit, url, sizeof(url));
                if (strlen(url) > 0) {
                    int isHidden = (SendMessage(hCheckHide, BM_GETCHECK, 0, 0) == BST_CHECKED);
                    sprintf(args, "yt-dlp --live-from-start --output \"Z:%%(title)s.%%(ext)s\" -f bv+ba \"%s\"", url);
                    STARTUPINFO si = { sizeof(si) }; PROCESS_INFORMATION pi;
                    if (isHidden) { si.dwFlags = STARTF_USESHOWWINDOW; si.wShowWindow = SW_HIDE; }
                    if (CreateProcess(NULL, args, NULL, NULL, FALSE, isHidden ? CREATE_NO_WINDOW : 0, NULL, NULL, &si, &pi)) {
                        hProcess = pi.hProcess; CloseHandle(pi.hThread);
                        g_status = isHidden ? 2 : 1; InvalidateRect(hwnd, NULL, TRUE); SetTimer(hwnd, 1, 1000, NULL);
                    }
                }
            }
            if (LOWORD(wParam) == ID_CHK_TOP) {
                int isTop = (SendMessage(hCheckTop, BM_GETCHECK, 0, 0) == BST_CHECKED);
                SetWindowPos(hwnd, isTop ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
            }
            break;

        case WM_PAINT: DrawStatusLight(hwnd); break;
        case WM_DESTROY: PostQuitMessage(0); break;
        default: return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR lpCmd, int nShow) {
    WNDCLASS wc = {0};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW+1);
    wc.lpszClassName = "YTDLP_ALPHA";
    RegisterClass(&wc);

    // 關鍵：使用 WS_EX_LAYERED 擴展樣式才能調整透明度
    HWND hwnd = CreateWindowEx(WS_EX_LAYERED, "YTDLP_ALPHA", "yt-dlp 工具 Pro Max", 
                               WS_OVERLAPPEDWINDOW | WS_VISIBLE, 
                               CW_USEDEFAULT, CW_USEDEFAULT, 550, 250, 
                               NULL, NULL, hInst, NULL);

    SetOpacity(hwnd, 255); // 預設不透明

    MSG msg;
    while(GetMessage(&msg, NULL, 0, 0)) { TranslateMessage(&msg); DispatchMessage(&msg); }
    return 0;
}

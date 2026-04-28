#include <windows.h>
#include <stdio.h>
#include <commctrl.h>

// 連結通用控制項庫（用於拉桿）
#pragma comment(lib, "comctl32.lib")

#define ID_BTN_RUN      1
#define ID_BTN_PASTE    2
#define ID_CHK_HIDE     3
#define ID_CHK_TOP      4
#define ID_SLIDER_ALPHA 5
#define ID_EDIT_URL     6
#define ID_EDIT_PREVIEW 7

HWND hEdit, hPreview, hCheckHide, hCheckTop, hTrack;
HANDLE hProcess = NULL; 
int g_status = 0; // 0: 待機, 1: 執行, 2: 背景執行

// --- 更新指令預覽 ---
void UpdatePreview() {
    char url[512];
    char preview[1024];
    GetWindowText(hEdit, url, sizeof(url));
    
    if (strlen(url) > 0) {
        // 使用 %% 輸出單個 %，確保預覽顯示為正確的指令格式
        sprintf(preview, "yt-dlp --live-from-start --output \"Z:%%(title)s.%%(ext)s\" -f bv+ba \"%s\"", url);
    } else {
        sprintf(preview, "等待網址輸入...");
    }
    SetWindowText(hPreview, preview);
}

// --- 調整透明度 ---
void SetOpacity(HWND hwnd, int value) {
    SetLayeredWindowAttributes(hwnd, 0, (BYTE)value, LWA_ALPHA);
}

// --- 處理背景透明與文字顯示 ---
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

    HFONT hFont = CreateFont(22, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 
                             OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, 
                             VARIABLE_PITCH, "Microsoft JhengHei");
    SelectObject(hdc, hFont);

    DrawText(hdc, text, -1, &statusRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    DeleteObject(hBrush);
    DeleteObject(hFont);
    EndPaint(hwnd, &ps);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch(msg) {
        case WM_CTLCOLORSTATIC: { // 讓標籤文字背景透明，防止遮擋
            HDC hdcStatic = (HDC)wParam;
            SetBkMode(hdcStatic, TRANSPARENT);
            return (LRESULT)GetStockObject(NULL_BRUSH);
        }
        case WM_CREATE: {
            InitCommonControls();
            
            // 標籤與網址輸入框
            CreateWindow("STATIC", "YouTube 網址：", WS_VISIBLE | WS_CHILD, 20, 20, 200, 20, hwnd, NULL, NULL, NULL);
            hEdit = CreateWindow("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL, 20, 45, 250, 25, hwnd, (HMENU)ID_EDIT_URL, NULL, NULL);
            
            // 按鈕
            CreateWindow("BUTTON", "貼上網址", WS_VISIBLE | WS_CHILD, 20, 80, 80, 30, hwnd, (HMENU)ID_BTN_PASTE, NULL, NULL);
            CreateWindow("BUTTON", "開始執行", WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON, 110, 80, 100, 30, hwnd, (HMENU)ID_BTN_RUN, NULL, NULL);
            
            // 勾選框
            hCheckHide = CreateWindow("BUTTON", "隱藏執行視窗", WS_VISIBLE | WS_CHILD | BS_AUTOCHECKBOX, 20, 120, 120, 25, hwnd, (HMENU)ID_CHK_HIDE, NULL, NULL);
            hCheckTop = CreateWindow("BUTTON", "視窗最上層顯示", WS_VISIBLE | WS_CHILD | BS_AUTOCHECKBOX, 150, 120, 150, 25, hwnd, (HMENU)ID_CHK_TOP, NULL, NULL);
            
            // 透明度拉桿
            CreateWindow("STATIC", "透明度：", WS_VISIBLE | WS_CHILD, 20, 160, 60, 20, hwnd, NULL, NULL, NULL);
            hTrack = CreateWindow(TRACKBAR_CLASS, "Trackbar", WS_VISIBLE | WS_CHILD | TBS_AUTOTICKS, 80, 155, 200, 30, hwnd, (HMENU)ID_SLIDER_ALPHA, NULL, NULL);
            SendMessage(hTrack, TBM_SETRANGE, TRUE, MAKELONG(50, 255));
            SendMessage(hTrack, TBM_SETPOS, TRUE, 255);

            // 指令預覽
            CreateWindow("STATIC", "CMD 指令預覽：", WS_VISIBLE | WS_CHILD, 20, 195, 200, 20, hwnd, NULL, NULL, NULL);
            hPreview = CreateWindow("EDIT", "等待網址輸入...", WS_VISIBLE | WS_CHILD | WS_BORDER | ES_READONLY | ES_AUTOHSCROLL, 20, 215, 480, 25, hwnd, (HMENU)ID_EDIT_PREVIEW, NULL, NULL);
            break;
        }

        case WM_HSCROLL:
            if ((HWND)lParam == hTrack) SetOpacity(hwnd, SendMessage(hTrack, TBM_GETPOS, 0, 0));
            break;

        case WM_TIMER:
            if (hProcess) {
                DWORD exitCode;
                GetExitCodeProcess(hProcess, &exitCode);
                if (exitCode != STILL_ACTIVE) {
                    CloseHandle(hProcess); hProcess = NULL; g_status = 0;
                    KillTimer(hwnd, 1);
                    InvalidateRect(hwnd, NULL, TRUE);
                }
            }
            break;

        case WM_COMMAND:
            // 監控輸入變動即時更新預覽
            if (HIWORD(wParam) == EN_CHANGE && LOWORD(wParam) == ID_EDIT_URL) UpdatePreview();

            if (LOWORD(wParam) == ID_BTN_PASTE) {
                if (OpenClipboard(NULL)) {
                    HANDLE hData = GetClipboardData(CF_TEXT);
                    if (hData) { SetWindowText(hEdit, (char*)GlobalLock(hData)); GlobalUnlock(hData); UpdatePreview(); }
                    CloseClipboard();
                }
            }
            
            if (LOWORD(wParam) == ID_BTN_RUN && g_status == 0) {
                char url[512], args[1024];
                GetWindowText(hEdit, url, sizeof(url));
                if (strlen(url) > 0) {
                    int isHidden = (SendMessage(hCheckHide, BM_GETCHECK, 0, 0) == BST_CHECKED);
                    // 關鍵修正：%%(title)s 確保輸出正確的單個 % 給系統執行
                    sprintf(args, "yt-dlp --live-from-start --output \"Z:%%(title)s.%%(ext)s\" -f bv+ba \"%s\"", url);
                    
                    STARTUPINFO si = { sizeof(si) };
                    PROCESS_INFORMATION pi;
                    DWORD flags = isHidden ? CREATE_NO_WINDOW : 0;
                    if (isHidden) { si.dwFlags = STARTF_USESHOWWINDOW; si.wShowWindow = SW_HIDE; }

                    if (CreateProcess(NULL, args, NULL, NULL, FALSE, flags, NULL, NULL, &si, &pi)) {
                        hProcess = pi.hProcess; CloseHandle(pi.hThread);
                        g_status = isHidden ? 2 : 1;
                        InvalidateRect(hwnd, NULL, TRUE);
                        SetTimer(hwnd, 1, 1000, NULL);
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
    wc.lpszClassName = "YTDLP_FINAL_FIX";
    RegisterClass(&wc);

    HWND hwnd = CreateWindowEx(WS_EX_LAYERED, "YTDLP_FINAL_FIX", "yt-dlp 工具 Pro Max", 
                               WS_OVERLAPPEDWINDOW | WS_VISIBLE, 
                               CW_USEDEFAULT, CW_USEDEFAULT, 550, 320, 
                               NULL, NULL, hInst, NULL);

    SetOpacity(hwnd, 255);
    MSG msg;
    while(GetMessage(&msg, NULL, 0, 0)) { TranslateMessage(&msg); DispatchMessage(&msg); }
    return 0;
}

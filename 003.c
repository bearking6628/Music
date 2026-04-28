#include <windows.h>
#include <stdio.h>

#define ID_BTN_RUN   1
#define ID_BTN_PASTE 2
#define ID_CHK_HIDE  3
#define ID_EDIT      4

HWND hEdit, hCheckHide;

// --- 核心功能：獲取剪貼簿文字 ---
void PasteFromClipboard() {
    if (!OpenClipboard(NULL)) return;
    HANDLE hData = GetClipboardData(CF_TEXT);
    if (hData != NULL) {
        char *pszText = (char *)GlobalLock(hData);
        if (pszText != NULL) {
            SetWindowText(hEdit, pszText);
            GlobalUnlock(hData);
        }
    }
    CloseClipboard();
}

// --- 核心功能：執行指令 ---
void RunYTDLP() {
    char url[512];
    char args[1024];
    GetWindowText(hEdit, url, sizeof(url));

    if (strlen(url) == 0) {
        MessageBox(NULL, "請先輸入或貼上網址！", "提示", MB_ICONWARNING);
        return;
    }

    // 判斷勾選框狀態 (BST_CHECKED 代表已勾選)
    int isHidden = (SendMessage(hCheckHide, BM_GETCHECK, 0, 0) == BST_CHECKED);

    // 組合參數：注意 % 號在 C 字串中要寫成 %%
    sprintf(args, "--live-from-start --output \"Z:%%(title)s.%%(ext)s\" -f bv+ba \"%s\"", url);

    // 使用 ShellExecute 執行指令
    // 如果勾選隱藏，傳入 SW_HIDE；否則傳入 SW_SHOW
    ShellExecute(NULL, "open", "yt-dlp.exe", args, NULL, isHidden ? SW_HIDE : SW_SHOW);
    
    if (isHidden) {
        MessageBox(NULL, "指令已在後台開始執行！", "通知", MB_OK);
    }
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch(msg) {
        case WM_CREATE:
            CreateWindow("STATIC", "YouTube 網址：", WS_VISIBLE | WS_CHILD, 20, 20, 100, 20, hwnd, NULL, NULL, NULL);
            
            // 輸入框
            hEdit = CreateWindow("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL, 20, 45, 440, 25, hwnd, (HMENU)ID_EDIT, NULL, NULL);

            // 貼上按鈕
            CreateWindow("BUTTON", "貼上網址", WS_VISIBLE | WS_CHILD, 20, 80, 80, 30, hwnd, (HMENU)ID_BTN_PASTE, NULL, NULL);

            // 執行按鈕
            CreateWindow("BUTTON", "開始執行", WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON, 110, 80, 100, 30, hwnd, (HMENU)ID_BTN_RUN, NULL, NULL);

            // 隱藏 CMD 勾選框
            hCheckHide = CreateWindow("BUTTON", "隱藏執行視窗 (後台執行)", WS_VISIBLE | WS_CHILD | BS_AUTOCHECKBOX, 230, 82, 220, 25, hwnd, (HMENU)ID_CHK_HIDE, NULL, NULL);
            break;

        case WM_COMMAND:
            if (LOWORD(wParam) == ID_BTN_PASTE) PasteFromClipboard();
            if (LOWORD(wParam) == ID_BTN_RUN) RunYTDLP();
            break;

        case WM_DESTROY:
            PostQuitMessage(0);
            break;

        default:
            return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrev, LPSTR lpCmdLine, int nCmdShow) {
    WNDCLASS wc = {0};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW+1);
    wc.lpszClassName = "YTDLP_ADV";
    RegisterClass(&wc);

    HWND hwnd = CreateWindow("YTDLP_ADV", "yt-dlp 進階工具", WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, 500, 170, NULL, NULL, hInstance, NULL);

    MSG msg;
    while(GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}

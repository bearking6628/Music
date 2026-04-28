#include <windows.h>
#include <stdio.h>

#define ID_BUTTON 1
#define ID_EDIT 2

HWND hEdit; // 輸入框的控制代碼

// 按下按鈕後的動作
void RunYTDLP() {
    char url[1024];
    char command[2048];

    // 1. 取得輸入框內的網址
    GetWindowText(hEdit, url, sizeof(url));

    if (strlen(url) == 0) {
        MessageBox(NULL, "請先輸入網址！", "提示", MB_ICONWARNING);
        return;
    }

    // 2. 組合指令
    // 注意：在 C 語言 sprintf 中，% 號要寫成 %% 才能正確輸出
    // 指令解析：start cmd /k 會開新視窗並保留，方便你看進度
    sprintf(command, "start cmd /k yt-dlp --live-from-start --output \"Z:%%%%(title)s.%%%%(ext)s\" -f bv+ba \"%s\"", url);
    
    // 3. 執行指令
    system(command);
}

// 視窗訊息處理
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch(msg) {
        case WM_CREATE:
            // 建立提示文字
            CreateWindow("STATIC", "請貼上 YouTube 網址：", WS_VISIBLE | WS_CHILD, 
                         20, 20, 200, 20, hwnd, NULL, NULL, NULL);
            
            // 建立輸入框
            hEdit = CreateWindow("EDIT", "", 
                                 WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL, 
                                 20, 50, 440, 25, hwnd, (HMENU)ID_EDIT, NULL, NULL);

            // 建立按鈕
            CreateWindow("BUTTON", "開始執行", 
                         WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON, 
                         20, 90, 100, 35, hwnd, (HMENU)ID_BUTTON, NULL, NULL);
            break;

        case WM_COMMAND:
            if (LOWORD(wParam) == ID_BUTTON) {
                RunYTDLP();
            }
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
    wc.lpszClassName = "YTDLP_GUI";
    RegisterClass(&wc);

    HWND hwnd = CreateWindow("YTDLP_GUI", "yt-dlp 指令工具", 
                             WS_OVERLAPPEDWINDOW | WS_VISIBLE, 
                             CW_USEDEFAULT, CW_USEDEFAULT, 500, 200, 
                             NULL, NULL, hInstance, NULL);

    MSG msg;
    while(GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}

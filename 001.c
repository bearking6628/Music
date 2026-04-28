#include <windows.h>

// 點擊按鈕後要做的動作
void RunMyCommand() {
    // 執行 ipconfig 並保持視窗開啟 (/k)
    // 如果想要執行完自動關閉，請將 /k 改為 /c
    ShellExecute(NULL, "open", "cmd.exe", "/k ipconfig", NULL, SW_SHOW);
}

// 視窗訊息處理
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch(msg) {
        case WM_CREATE:
            // 建立按鈕：參數分別為類別、文字、樣式、座標(x,y)、大小(w,h)
            CreateWindow("BUTTON", "查詢 IP 資訊 (ipconfig)", 
                         WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
                         20, 40, 240, 40, hwnd, (HMENU)1, NULL, NULL);
            break;
        case WM_COMMAND:
            if (LOWORD(wParam) == 1) {
                RunMyCommand();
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
    wc.lpszClassName = "MyWindowClass";
    RegisterClass(&wc);

    HWND hwnd = CreateWindow("MyWindowClass", "指令工具", 
                             WS_OVERLAPPEDWINDOW | WS_VISIBLE, 
                             CW_USEDEFAULT, CW_USEDEFAULT, 300, 180, 
                             NULL, NULL, hInstance, NULL);

    MSG msg;
    while(GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}

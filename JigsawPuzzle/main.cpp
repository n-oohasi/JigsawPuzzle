#include <windows.h>
#include <windowsx.h>
#include <shlwapi.h>
#include "PuzzleManager.h"
#include "Constants.h"
#include "InputManager.h"
#include "RenderPipeline.h"

#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "shlwapi.lib")

PuzzleManager* g_Puzzle  = nullptr;
RenderPipeline g_Render;          // GDI+ 初期化は g_Render 構築時に自動実行
InputManager   g_Input;
HWND           g_hWnd    = nullptr;

//**************************
//*  IN    :HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam
//*  OUT   :LRESULT CALLBACK
//*  ABOUT :ウィンドウプロシージャ。
//*          入力は InputManager へ、描画は RenderPipeline へ委譲する。
//*          main.cpp 自身は描画ロジックを一切持たない。
//**************************
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {

    // ── 入力処理を InputManager へ委譲 ──
    if (g_Input.ProcessMessage(hWnd, message, wParam, lParam)) {
        if (message == WM_LBUTTONDOWN || message == WM_LBUTTONUP ||
            message == WM_RBUTTONDOWN || message == WM_MOUSEWHEEL) {
            InvalidateRect(hWnd, NULL, FALSE);
        }
        return 0;
    }

    // ── システムメッセージ処理 ──
    switch (message) {
    case WM_CREATE:
        DragAcceptFiles(hWnd, TRUE);
        CreateDirectoryW(L"PazzuleImage", NULL);
        break;

    case WM_PAINT:
        // 描画は RenderPipeline が GDI / D3D を自動選択する
        g_Render.OnPaint(hWnd);
        break;

    case WM_ERASEBKGND:
        return 1;   // ちらつき防止：背景消去をスキップ

    case WM_DESTROY:
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProcW(hWnd, message, wParam, lParam);
    }
    return 0;
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR pCmdLine, int nCmdShow);

//**************************
//*  IN    :なし
//*  OUT   :int
//*  ABOUT :コンソールエントリポイント。wWinMain を呼び出す。
//**************************
int main() {
    return wWinMain(GetModuleHandleW(NULL), NULL, GetCommandLineW(), SW_SHOW);
}

//**************************
//*  IN    :HINSTANCE hInstance, HINSTANCE, PWSTR pCmdLine, int nCmdShow
//*  OUT   :int WINAPI
//*  ABOUT :アプリケーションのエントリポイント。
//*          ウィンドウ生成・各マネージャーの初期化・メインループを担う。
//*          描画ロジックはメインループ内の RenderPipeline::Tick() が一元管理する。
//**************************
int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR pCmdLine, int nCmdShow) {
    // GDI+ は g_Render（RenderPipeline）のコンストラクタで初期化済み

    const WCHAR CLASS_NAME[] = L"JigsawPuzzleClass";
    WNDCLASSW wc = {0};
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor       = LoadCursor(NULL, IDC_ARROW);
    RegisterClassW(&wc);

    RECT wr = { 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT };
    AdjustWindowRect(&wr, WS_OVERLAPPEDWINDOW, FALSE);

    g_hWnd = CreateWindowExW(
        WS_EX_ACCEPTFILES,
        CLASS_NAME, L"Drag and Drop Jigsaw Puzzle",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, wr.right - wr.left, wr.bottom - wr.top,
        NULL, NULL, hInstance, NULL
    );
    if (g_hWnd == NULL) return 0;

    g_Puzzle = new PuzzleManager();
    g_Render.Init(g_hWnd, WINDOW_WIDTH, WINDOW_HEIGHT, g_Puzzle);
    g_Puzzle->Init(&g_Render.GetD3D());

    // ── InputManager コールバック登録 ──
    g_Input.SetOnButtonDown([](const MouseButtonEvent& e) {
        if (!g_Puzzle) return;
        switch (e.button) {
        case MouseButton::Left:   g_Puzzle->OnLButtonDown(e.x, e.y, e.clientW, e.clientH); break;
        case MouseButton::Middle: g_Puzzle->OnMButtonDown(e.x, e.y); break;
        case MouseButton::Right:  g_Puzzle->OnRButtonDown(e.x, e.y); break;
        }
    });

    g_Input.SetOnButtonUp([](const MouseButtonEvent& e) {
        if (!g_Puzzle) return;
        switch (e.button) {
        case MouseButton::Left:   g_Puzzle->OnLButtonUp(e.x, e.y); break;
        case MouseButton::Middle: g_Puzzle->OnMButtonUp(e.x, e.y); break;
        default: break;
        }
    });

    g_Input.SetOnMouseMove([](const MouseMoveEvent& e) {
        if (g_Puzzle) g_Puzzle->OnMouseMove(e.x, e.y, e.clientW, e.clientH);
    });

    g_Input.SetOnWheel([](const MouseWheelEvent& e) {
        if (g_Puzzle) g_Puzzle->OnMouseWheel(e.delta);
    });

    g_Input.SetOnDropFile([](const DropFileEvent& e) {
        if (!g_Puzzle) return;
        g_Puzzle->RefreshGallery();
        g_Puzzle->LoadPuzzleImage(e.destPath);
        if (g_hWnd) InvalidateRect(g_hWnd, NULL, FALSE);
    });

    ShowWindow(g_hWnd, nCmdShow);

    // ── メインループ ──
    MSG msg = {0};
    while (true) {
        if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) break;
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        } else {
            // RenderPipeline が状態に応じて D3D / Sleep を自動選択
            g_Render.Tick(g_hWnd);
        }
    }

    g_Render.Shutdown();
    delete g_Puzzle;
    return 0;
}

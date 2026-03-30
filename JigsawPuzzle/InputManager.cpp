#include "InputManager.h"
#include <windowsx.h>
#include <shlwapi.h>

//**************************
//*  IN    :HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam
//*  OUT   :bool  (true = 処理済み、false = 未処理)
//*  ABOUT :Windowsメッセージをイベント構造体に変換し、対応するコールバックを呼び出す。
//*          対応していないメッセージは false を返す。
//**************************
bool InputManager::ProcessMessage(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {

    case WM_LBUTTONDOWN: {
        int cw, ch;
        GetClientSize(hWnd, cw, ch);
        if (onButtonDown) {
            onButtonDown({ MouseButton::Left, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam), cw, ch });
        }
        SetCapture(hWnd);
        return true;
    }

    case WM_LBUTTONUP: {
        int cw, ch;
        GetClientSize(hWnd, cw, ch);
        if (onButtonUp) {
            onButtonUp({ MouseButton::Left, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam), cw, ch });
        }
        ReleaseCapture();
        return true;
    }

    case WM_MBUTTONDOWN: {
        int cw, ch;
        GetClientSize(hWnd, cw, ch);
        if (onButtonDown) {
            onButtonDown({ MouseButton::Middle, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam), cw, ch });
        }
        SetCapture(hWnd);
        return true;
    }

    case WM_MBUTTONUP: {
        int cw, ch;
        GetClientSize(hWnd, cw, ch);
        if (onButtonUp) {
            onButtonUp({ MouseButton::Middle, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam), cw, ch });
        }
        ReleaseCapture();
        return true;
    }

    case WM_RBUTTONDOWN: {
        int cw, ch;
        GetClientSize(hWnd, cw, ch);
        if (onButtonDown) {
            onButtonDown({ MouseButton::Right, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam), cw, ch });
        }
        return true;
    }

    case WM_MOUSEMOVE: {
        int cw, ch;
        GetClientSize(hWnd, cw, ch);
        if (onMouseMove) {
            onMouseMove({ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam), cw, ch });
        }
        return true;
    }

    case WM_MOUSEWHEEL: {
        if (onWheel) {
            onWheel({ GET_WHEEL_DELTA_WPARAM(wParam) });
        }
        return true;
    }

    case WM_DROPFILES: {
        if (onDropFile) {
            HDROP hDrop = (HDROP)wParam;
            WCHAR srcPath[MAX_PATH];
            if (DragQueryFileW(hDrop, 0, srcPath, MAX_PATH)) {
                DropFileEvent ev;
                lstrcpyW(ev.destPath, L"PazzuleImage\\");
                lstrcatW(ev.destPath, PathFindFileNameW(srcPath));
                CopyFileW(srcPath, ev.destPath, FALSE);
                onDropFile(ev);
            }
            DragFinish(hDrop);
        }
        return true;
    }

    default:
        return false;
    }
}

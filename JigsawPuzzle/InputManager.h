#pragma once
#include <windows.h>
#include <functional>

//**************************
//*  IN    :なし
//*  OUT   :なし
//*  ABOUT :マウスの各ボタン種別を表す列挙型。
//**************************
enum class MouseButton {
    Left,
    Middle,
    Right
};

//**************************
//*  IN    :なし
//*  OUT   :なし
//*  ABOUT :マウスボタン押下・離上イベントを表す構造体。
//**************************
struct MouseButtonEvent {
    MouseButton button;  // 操作されたマウスボタン
    int x;               // クライアント座標 X
    int y;               // クライアント座標 Y
    int clientW;         // クライアント領域の幅
    int clientH;         // クライアント領域の高さ
};

//**************************
//*  IN    :なし
//*  OUT   :なし
//*  ABOUT :マウス移動イベントを表す構造体。
//**************************
struct MouseMoveEvent {
    int x;      // クライアント座標 X
    int y;      // クライアント座標 Y
    int clientW; // クライアント領域の幅
    int clientH; // クライアント領域の高さ
};

//**************************
//*  IN    :なし
//*  OUT   :なし
//*  ABOUT :マウスホイールイベントを表す構造体。
//**************************
struct MouseWheelEvent {
    int delta; // 回転量（正 = 手前、負 = 奥）
};

//**************************
//*  IN    :なし
//*  OUT   :なし
//*  ABOUT :ファイルドロップイベントを表す構造体。
//**************************
struct DropFileEvent {
    WCHAR destPath[MAX_PATH]; // コピー先のファイルパス
};

//**************************
//*  IN    :なし
//*  OUT   :なし
//*  ABOUT :Windowsメッセージをアプリケーション固有の入力イベントに変換し、
//*          コールバック関数経由で通知するクラス。
//*          WinAPIの詳細を上位レイヤーから隠蔽する。
//**************************
class InputManager {
public:
    // コールバック型の定義
    using OnButtonDownFn = std::function<void(const MouseButtonEvent&)>;
    using OnButtonUpFn   = std::function<void(const MouseButtonEvent&)>;
    using OnMouseMoveFn  = std::function<void(const MouseMoveEvent&)>;
    using OnWheelFn      = std::function<void(const MouseWheelEvent&)>;
    using OnDropFileFn   = std::function<void(const DropFileEvent&)>;

    //**************************
    //*  IN    :なし
    //*  OUT   :なし
    //*  ABOUT :コンストラクタ。コールバックを初期化する。
    //**************************
    InputManager() = default;

    //**************************
    //*  IN    :OnButtonDownFn fn
    //*  OUT   :void
    //*  ABOUT :ボタン押下時のコールバックを設定する。
    //**************************
    void SetOnButtonDown(OnButtonDownFn fn) { onButtonDown = std::move(fn); }

    //**************************
    //*  IN    :OnButtonUpFn fn
    //*  OUT   :void
    //*  ABOUT :ボタン離上時のコールバックを設定する。
    //**************************
    void SetOnButtonUp(OnButtonUpFn fn) { onButtonUp = std::move(fn); }

    //**************************
    //*  IN    :OnMouseMoveFn fn
    //*  OUT   :void
    //*  ABOUT :マウス移動時のコールバックを設定する。
    //**************************
    void SetOnMouseMove(OnMouseMoveFn fn) { onMouseMove = std::move(fn); }

    //**************************
    //*  IN    :OnWheelFn fn
    //*  OUT   :void
    //*  ABOUT :ホイール操作時のコールバックを設定する。
    //**************************
    void SetOnWheel(OnWheelFn fn) { onWheel = std::move(fn); }

    //**************************
    //*  IN    :OnDropFileFn fn
    //*  OUT   :void
    //*  ABOUT :ファイルドロップ時のコールバックを設定する。
    //**************************
    void SetOnDropFile(OnDropFileFn fn) { onDropFile = std::move(fn); }

    //**************************
    //*  IN    :HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam
    //*  OUT   :bool  (true = 処理済み、false = 未処理)
    //*  ABOUT :Windowsメッセージを受け取り、対応するイベントコールバックを呼び出す。
    //*          未処理のメッセージは false を返す。
    //**************************
    bool ProcessMessage(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);

private:
    OnButtonDownFn onButtonDown;
    OnButtonUpFn   onButtonUp;
    OnMouseMoveFn  onMouseMove;
    OnWheelFn      onWheel;
    OnDropFileFn   onDropFile;

    //**************************
    //*  IN    :HWND hWnd
    //*  OUT   :void
    //*  ABOUT :clintW, clientH をクライアント領域から取得するヘルパー。
    //**************************
    static void GetClientSize(HWND hWnd, int& outW, int& outH) {
        RECT rc;
        GetClientRect(hWnd, &rc);
        outW = rc.right;
        outH = rc.bottom;
    }
};

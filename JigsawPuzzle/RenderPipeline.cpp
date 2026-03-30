#include "RenderPipeline.h"

//**************************
//*  IN    :なし
//*  OUT   :なし
//*  ABOUT :コンストラクタ。GDIRenderer のコンストラクタが GDI+ を初期化する。
//**************************
RenderPipeline::RenderPipeline() {}

//**************************
//*  IN    :HWND hWnd, int width, int height, PuzzleManager* pz
//*  OUT   :bool
//*  ABOUT :D3DRenderer を初期化し、PuzzleManager へのポインタを保持する。
//**************************
bool RenderPipeline::Init(HWND hWnd, int width, int height, PuzzleManager* pz) {
    puzzle = pz;
    return d3d.Init(hWnd, width, height);
}

//**************************
//*  IN    :なし
//*  OUT   :void
//*  ABOUT :D3D リソースを解放する。
//**************************
void RenderPipeline::Shutdown() {
    d3d.Cleanup();
}

//**************************
//*  IN    :HWND hWnd
//*  OUT   :void
//*  ABOUT :WM_PAINT を受け取り、GDI が必要な状態なら GDIRenderer::OnPaint を呼ぶ。
//*          D3D 状態では WM_PAINT を空で処理し、D3D レンダリングはメインループ側に任せる。
//**************************
void RenderPipeline::OnPaint(HWND hWnd) {
    if (!NeedsD3D()) {
        gdi.OnPaint(hWnd, puzzle);
    } else {
        // D3D モード中は WM_PAINT を空処理（BeginPaint/EndPaint のみ）
        PAINTSTRUCT ps;
        BeginPaint(hWnd, &ps);
        EndPaint(hWnd, &ps);
    }
}

//**************************
//*  IN    :HWND hWnd
//*  OUT   :void
//*  ABOUT :メインループから毎フレーム呼ばれる。
//*          D3D 状態なら DrawD3D を実行し、GDI 状態ならスリープして CPU を解放する。
//**************************
void RenderPipeline::Tick(HWND hWnd) {
    if (!puzzle) return;

    if (NeedsD3D()) {
        RECT rc;
        GetClientRect(hWnd, &rc);
        int cw = rc.right  - rc.left;
        int ch = rc.bottom - rc.top;
        puzzle->DrawD3D(d3d, cw, ch);
    } else {
        Sleep(1); // ギャラリー画面中は WM_PAINT 駆動に任せる
    }
}

//**************************
//*  IN    :なし
//*  OUT   :bool
//*  ABOUT :PuzzleManager の現在状態が D3D レンダリングを必要とするか判定する。
//**************************
bool RenderPipeline::NeedsD3D() const {
    if (!puzzle) return false;
    auto s = puzzle->GetState();
    return s == PuzzleManager::STATE_PLAYING ||
           s == PuzzleManager::STATE_CLEARED;
}

#pragma once
#include <windows.h>
#include <gdiplus.h>
#include "D3DRenderer.h"

class PuzzleManager;

//**************************
//*  IN    :なし
//*  OUT   :なし
//*  ABOUT :GDI+ レンダリングを担うクラス。
//*          オフスクリーンバッファへの描画と画面への転送（ダブルバッファリング）を管理する。
//*          WM_PAINT ハンドラの描画コードをこのクラスに集約し、main.cpp を整理する。
//**************************
class GDIRenderer {
public:
    //**************************
    //*  IN    :なし
    //*  OUT   :なし
    //*  ABOUT :コンストラクタ。GDI+ トークンを初期化する。
    //**************************
    GDIRenderer();

    //**************************
    //*  IN    :なし
    //*  OUT   :なし
    //*  ABOUT :デストラクタ。GDI+ をシャットダウンする。
    //**************************
    ~GDIRenderer();

    //**************************
    //*  IN    :HWND hWnd, PuzzleManager* puzzle
    //*  OUT   :void
    //*  ABOUT :WM_PAINT を受け取り、オフスクリーンバッファへ描画後に画面へ転送する。
    //*          アンチエイリアス（高品質スムージング）を適用したうえで DrawGDI を呼び出す。
    //**************************
    void OnPaint(HWND hWnd, PuzzleManager* puzzle);

private:
    ULONG_PTR gdiplusToken;
};

#include "GDIRenderer.h"
#include "PuzzleManager.h"

//**************************
//*  IN    :なし
//*  OUT   :なし
//*  ABOUT :コンストラクタ。GDI+ を初期化し、トークンを保持する。
//**************************
GDIRenderer::GDIRenderer() : gdiplusToken(0) {
    Gdiplus::GdiplusStartupInput input;
    Gdiplus::GdiplusStartup(&gdiplusToken, &input, NULL);
}

//**************************
//*  IN    :なし
//*  OUT   :なし
//*  ABOUT :デストラクタ。GDI+ をシャットダウンする。
//**************************
GDIRenderer::~GDIRenderer() {
    Gdiplus::GdiplusShutdown(gdiplusToken);
}

//**************************
//*  IN    :HWND hWnd, PuzzleManager* puzzle
//*  OUT   :void
//*  ABOUT :WM_PAINT を受け取り、オフスクリーン DC に描画後 BitBlt で画面へ転送する。
//*          GDI ダブルバッファリングのセットアップ・ティアダウンをすべて本関数が担う。
//**************************
void GDIRenderer::OnPaint(HWND hWnd, PuzzleManager* puzzle) {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hWnd, &ps);

    RECT clientRect;
    GetClientRect(hWnd, &clientRect);
    int cw = clientRect.right  - clientRect.left;
    int ch = clientRect.bottom - clientRect.top;

    // ── オフスクリーンバッファ作成 ──
    HDC     memDC     = CreateCompatibleDC(hdc);
    HBITMAP memBitmap = CreateCompatibleBitmap(hdc, cw, ch);
    HBITMAP oldBitmap = (HBITMAP)SelectObject(memDC, memBitmap);

    // ── GDI+ で描画 ──
    {
        Gdiplus::Graphics graphics(memDC);
        graphics.SetSmoothingMode(Gdiplus::SmoothingModeHighQuality);
        graphics.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        graphics.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
        if (puzzle) puzzle->DrawGDI(graphics, cw, ch);
    }

    // ── 画面へ転送（BitBlt） ──
    BitBlt(hdc, 0, 0, cw, ch, memDC, 0, 0, SRCCOPY);

    // ── バッファ解放 ──
    SelectObject(memDC, oldBitmap);
    DeleteObject(memBitmap);
    DeleteDC(memDC);

    EndPaint(hWnd, &ps);
}

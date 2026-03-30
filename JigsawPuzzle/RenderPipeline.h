#pragma once
#include <windows.h>
#include "GDIRenderer.h"
#include "D3DRenderer.h"
#include "PuzzleManager.h"

//**************************
//*  IN    :なし
//*  OUT   :なし
//*  ABOUT :アプリケーション全体のレンダリングを管理するパイプラインクラス。
//*          GDI+（ギャラリー・選択画面）と Direct3D（プレイ画面）の切り替えを担い、
//*          main.cpp から描画に関するロジックを一切排除する。
//*
//*  使用するレンダラー：
//*    STATE_WAITING / STATE_DELETING / STATE_SELECTING  => GDIRenderer (WM_PAINT)
//*    STATE_PLAYING / STATE_CLEARED                     => D3DRenderer (メインループ)
//**************************
class RenderPipeline {
public:
    //**************************
    //*  IN    :なし
    //*  OUT   :なし
    //*  ABOUT :コンストラクタ。GDI+ の初期化は GDIRenderer が担う。
    //**************************
    RenderPipeline();

    //**************************
    //*  IN    :HWND hWnd, int width, int height
    //*  OUT   :bool  初期化成功で true
    //*  ABOUT :Direct3D レンダラーを初期化し、PuzzleManager に紐付ける。
    //**************************
    bool Init(HWND hWnd, int width, int height, PuzzleManager* puzzle);

    //**************************
    //*  IN    :なし
    //*  OUT   :void
    //*  ABOUT :Direct3D リソースを解放する。アプリ終了時に呼ぶ。
    //**************************
    void Shutdown();

    //**************************
    //*  IN    :HWND hWnd
    //*  OUT   :void
    //*  ABOUT :WM_PAINT メッセージを受け取り、GDI+ で画面を描画する。
    //*          GDI が必要な状態のときのみ描画し、D3D 状態では何もしない。
    //**************************
    void OnPaint(HWND hWnd);

    //**************************
    //*  IN    :HWND hWnd
    //*  OUT   :void
    //*  ABOUT :メインループから毎フレーム呼ばれる。
    //*          D3D が必要な状態のとき DrawD3D を呼び、GDI 状態では無効化要求を出す。
    //*          適切なレンダラーの選択と InvalidateRect の管理を担う。
    //**************************
    void Tick(HWND hWnd);

    //**************************
    //*  IN    :なし
    //*  OUT   :D3DRenderer&
    //*  ABOUT :D3DRenderer への参照を返す（PuzzleManager 初期化時等に使用）。
    //**************************
    D3DRenderer& GetD3D() { return d3d; }

private:
    GDIRenderer   gdi;
    D3DRenderer   d3d;
    PuzzleManager* puzzle = nullptr;

    //**************************
    //*  IN    :なし
    //*  OUT   :bool  D3D を使う状態なら true
    //*  ABOUT :現在の PuzzleManager の状態が D3D レンダリングを必要とするか判定する。
    //**************************
    bool NeedsD3D() const;
};

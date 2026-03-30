#include "PuzzleStates.h"
#include "PuzzleManager.h"
#include "Constants.h"
#include <random>
#include <algorithm>
#include <cmath>

// --- StateWaiting ---

//**************************
//*  IN    :PuzzleManager* mgr, int mX, int mY, int w, int h
//*  OUT   :void
//*  ABOUT :待機状態（ギャラリー）での左ボタン押下処理。
//**************************
void StateWaiting::OnLButtonDown(PuzzleManager* mgr, int mX, int mY, int w, int h) {
    mgr->UpdateGalleryLayout(w, h);
    if (mgr->btnEnterDeleteMode.HitTest(mX, mY)) {
        mgr->ChangeState(std::make_unique<StateDeleting>());
        for (auto& item : mgr->galleryMgr.GetItems()) item.selected = false;
        mgr->showConfirmDialog = false;
        return;
    }

    for (const auto& item : mgr->galleryMgr.GetItems()) {
        Gdiplus::RectF r = item.rect;
        r.Y += mgr->galleryMgr.GetScrollY();
        if (mX >= r.X && mX <= r.X + r.Width && mY >= r.Y && mY <= r.Y + r.Height) {
            if (item.path == L"RESUME_SAVE") {
                if (!mgr->LoadGame()) {
                    mgr->RefreshGallery();
                } else {
                    mgr->ChangeState(std::make_unique<StatePlaying>());
                }
            } else {
                mgr->LoadPuzzleImage(item.path.c_str());
                mgr->ChangeState(std::make_unique<StateSelecting>());
            }
            return;
        }
    }
}

//**************************
//*  IN    :PuzzleManager* mgr, int delta
//*  OUT   :void
//*  ABOUT :待機状態でのマウスホイール処理（ギャラリースクロール）。
//**************************
void StateWaiting::OnMouseWheel(PuzzleManager* mgr, int delta) {
    mgr->galleryMgr.Scroll((float)delta, mgr->lastWindowH);
}

//**************************
//*  IN    :PuzzleManager* mgr, Gdiplus::Graphics& graphics, int w, int h
//*  OUT   :void
//*  ABOUT :待機状態でのGDI描画。
//**************************
void StateWaiting::DrawGDI(PuzzleManager* mgr, Gdiplus::Graphics& graphics, int w, int h) {
    mgr->DrawGDI_Internal(graphics, w, h);
}

// --- StateDeleting ---

//**************************
//*  IN    :PuzzleManager* mgr, int mX, int mY, int w, int h
//*  OUT   :void
//*  ABOUT :削除モードでの左ボタン押下処理（項目選択やダイアログ操作）。
//**************************
void StateDeleting::OnLButtonDown(PuzzleManager* mgr, int mX, int mY, int w, int h) {
    if (mgr->showConfirmDialog) {
        if (mgr->btnYes.HitTest(mX, mY)) {
            for (const auto& item : mgr->galleryMgr.GetItems()) {
                if (item.selected) {
                    if (item.path == L"RESUME_SAVE") mgr->DeleteSaveData();
                    else DeleteFileW(item.path.c_str());
                }
            }
            mgr->showConfirmDialog = false;
            mgr->ChangeState(std::make_unique<StateWaiting>());
            mgr->RefreshGallery();
            return;
        }
        if (mgr->btnNo.HitTest(mX, mY)) {
            mgr->showConfirmDialog = false;
            return;
        }
        return;
    }
    if (mgr->btnConfirmDelete.HitTest(mX, mY)) {
        bool any = false; for (const auto& item : mgr->galleryMgr.GetItems()) if (item.selected) any = true;
        if (any) mgr->showConfirmDialog = true;
        return;
    }
    if (mgr->btnCancelDelete.HitTest(mX, mY)) {
        mgr->ChangeState(std::make_unique<StateWaiting>());
        return;
    }
    for (auto& item : mgr->galleryMgr.GetItems()) {
        Gdiplus::RectF r = item.rect; r.Y += mgr->galleryMgr.GetScrollY();
        if (mX >= r.X && mX <= r.X + r.Width && mY >= r.Y && mY <= r.Y + r.Height) {
            item.selected = !item.selected; return;
        }
    }
}

//**************************
//*  IN    :PuzzleManager* mgr, int delta
//*  OUT   :void
//*  ABOUT :削除モードでのマウスホイール処理（ギャラリースクロール）。
//**************************
void StateDeleting::OnMouseWheel(PuzzleManager* mgr, int delta) {
    StateWaiting().OnMouseWheel(mgr, delta);
}

//**************************
//*  IN    :PuzzleManager* mgr, Gdiplus::Graphics& graphics, int w, int h
//*  OUT   :void
//*  ABOUT :削除モードでのGDI描画。
//**************************
void StateDeleting::DrawGDI(PuzzleManager* mgr, Gdiplus::Graphics& graphics, int w, int h) {
    mgr->DrawGDI_Internal(graphics, w, h);
}

// --- StateSelecting ---

//**************************
//*  IN    :PuzzleManager* mgr, int mX, int mY, int w, int h
//*  OUT   :void
//*  ABOUT :ピース数選択画面での左ボタン押下処理。
//**************************
void StateSelecting::OnLButtonDown(PuzzleManager* mgr, int mX, int mY, int w, int h) {
    for (const auto& b : mgr->buttons) {
        if (mX >= b.rect.X && mX <= b.rect.X + b.rect.Width &&
            mY >= b.rect.Y && mY <= b.rect.Y + b.rect.Height) {
            mgr->StartPuzzle(b.count);
            mgr->ChangeState(std::make_unique<StatePlaying>());
            return;
        }
    }
}

//**************************
//*  IN    :PuzzleManager* mgr, Gdiplus::Graphics& graphics, int w, int h
//*  OUT   :void
//*  ABOUT :ピース数選択画面でのGDI描画。
//**************************
void StateSelecting::DrawGDI(PuzzleManager* mgr, Gdiplus::Graphics& graphics, int w, int h) {
    mgr->DrawGDI_Internal(graphics, w, h);
}

// --- StatePlaying ---

//**************************
//*  IN    :PuzzleManager* mgr
//*  OUT   :void
//*  ABOUT :プレイ開始時の初期化（現在は特になし）。
//**************************
void StatePlaying::OnEnter(PuzzleManager* mgr) {
}

//**************************
//*  IN    :PuzzleManager* mgr, int x, int y, int w, int h
//*  OUT   :void
//*  ABOUT :プレイ中の左ボタン押下処理。
//**************************
void StatePlaying::OnLButtonDown(PuzzleManager* mgr, int x, int y, int w, int h) {
    mgr->OnLButtonDown_Internal(x, y, w, h);
}

//**************************
//*  IN    :PuzzleManager* mgr, int x, int y
//*  OUT   :void
//*  ABOUT :プレイ中の左ボタン離上処理。
//**************************
void StatePlaying::OnLButtonUp(PuzzleManager* mgr, int x, int y) {
    mgr->OnLButtonUp_Internal(x, y);
}

//**************************
//*  IN    :PuzzleManager* mgr, int x, int y, int w, int h
//*  OUT   :void
//*  ABOUT :プレイ中のマウス移動処理。
//**************************
void StatePlaying::OnMouseMove(PuzzleManager* mgr, int x, int y, int w, int h) {
    mgr->OnMouseMove_Internal(x, y, w, h);
}

//**************************
//*  IN    :PuzzleManager* mgr, int x, int y
//*  OUT   :void
//*  ABOUT :プレイ中の右ボタン押下処理。
//**************************
void StatePlaying::OnRButtonDown(PuzzleManager* mgr, int x, int y) {
    mgr->OnRButtonDown_Internal(x, y);
}

//**************************
//*  IN    :PuzzleManager* mgr, int delta
//*  OUT   :void
//*  ABOUT :プレイ中のマウスホイール処理（ズーム）。
//**************************
void StatePlaying::OnMouseWheel(PuzzleManager* mgr, int delta) {
    mgr->OnMouseWheel_Internal(delta);
}

//**************************
//*  IN    :PuzzleManager* mgr, int x, int y
//*  OUT   :void
//*  ABOUT :プレイ中の中ボタン押下処理（パン開始）。
//**************************
void StatePlaying::OnMButtonDown(PuzzleManager* mgr, int x, int y) {
    mgr->OnMButtonDown_Internal(x, y);
}

//**************************
//*  IN    :PuzzleManager* mgr, int x, int y
//*  OUT   :void
//*  ABOUT :プレイ中の中ボタン離上処理（パン終了）。
//**************************
void StatePlaying::OnMButtonUp(PuzzleManager* mgr, int x, int y) {
    mgr->OnMButtonUp_Internal(x, y);
}

//**************************
//*  IN    :PuzzleManager* mgr, D3DRenderer& d3d, int w, int h
//*  OUT   :void
//*  ABOUT :プレイ中のD3D描画。
//**************************
void StatePlaying::DrawD3D(PuzzleManager* mgr, D3DRenderer& d3d, int w, int h) {
    mgr->DrawD3D_Internal(d3d, w, h);
}

// --- StateCleared ---

//**************************
//*  IN    :PuzzleManager* mgr, int mX, int mY, int w, int h
//*  OUT   :void
//*  ABOUT :クリア画面での左ボタン押下処理（ボタン判定）。
//**************************
void StateCleared::OnLButtonDown(PuzzleManager* mgr, int mX, int mY, int w, int h) {
    if (mgr->btnReturn.HitTest(mX, mY)) {
        mgr->ChangeState(std::make_unique<StateWaiting>());
        mgr->pieces.clear();
        if (mgr->pD3D) mgr->pD3D->ClearOverlay();
        mgr->RefreshGallery();
        return;
    }
    if (mgr->btnExit.HitTest(mX, mY)) {
        PostQuitMessage(0);
        return;
    }
}

//**************************
//*  IN    :PuzzleManager* mgr, D3DRenderer& d3d, int w, int h
//*  OUT   :void
//*  ABOUT :クリア画面でのD3D描画（ピースとクリアUI）。
//**************************
void StateCleared::DrawD3D(PuzzleManager* mgr, D3DRenderer& d3d, int w, int h) {
    mgr->DrawD3D_Internal(d3d, w, h);
}

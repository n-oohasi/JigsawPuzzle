#include "PuzzleManager.h"
#include "Constants.h"
#include "D3DRenderer.h"
#include <map>
#include <random>
#include <cmath>
#include <algorithm>
#include <cwchar>
#include <set>
#include "PuzzleStates.h"
#include "LayoutEngine.h"

#undef min
#undef max

//**************************
//*  IN    :int delta (マウスホイールの回転量)
//*  OUT   :void
//*  ABOUT :マウスホイールの操作を処理する（スクロールやズーム）。
//**************************
void PuzzleManager::OnMouseWheel_Internal(int delta) {
    if (GetState() == STATE_WAITING || GetState() == STATE_DELETING) {
        galleryMgr.Scroll((float)delta, lastWindowH);
    } else if (GetState() == STATE_PLAYING) {
        float step = (delta > 0) ? 0.1f : -0.1f;
        zoom += step;
        zoom = std::round(zoom * 10.0f) / 10.0f;
        if (zoom < 0.5f) zoom = 0.5f;
        if (zoom > 2.0f) zoom = 2.0f;
    }
}

//**************************
//*  IN    :int mX, int mY (マウス座標)、int w, int h (ウィンドウサイズ)
//*  OUT   :void
//*  ABOUT :マウスの左ボタンが押された時の処理を行う（ピースの掴み、ボタンクリック等）。
//**************************
void PuzzleManager::OnLButtonDown_Internal(int mX, int mY, int w, int h) {
    UpdateGalleryLayout(w, h); // ボタンをウィンドウサイズに同期させる

    if (GetState() == STATE_WAITING) {
        if (btnEnterDeleteMode.HitTest(mX, mY)) {
            ChangeState(std::make_unique<StateDeleting>());
            for (auto& item : galleryMgr.GetItems()) item.selected = false;
            showConfirmDialog = false;
            return;
        }

        for (const auto& item : galleryMgr.GetItems()) {
            Gdiplus::RectF r = item.rect;
            r.Y += galleryMgr.GetScrollY();
            if (mX >= r.X && mX <= r.X + r.Width &&
                mY >= r.Y && mY <= r.Y + r.Height) {
                if (item.path == L"RESUME_SAVE") {
                    if (!LoadGame()) {
                        RefreshGallery();
                    }
                } else {
                    LoadPuzzleImage(item.path.c_str());
                }
                return;
            }
        }
        return;
    }

    if (GetState() == STATE_DELETING) {
        if (showConfirmDialog) {
            if (btnYes.HitTest(mX, mY)) {
                for (const auto& item : galleryMgr.GetItems()) {
                    if (item.selected) {
                        if (item.path == L"RESUME_SAVE") {
                            DeleteSaveData();
                        } else {
                            DeleteFileW(item.path.c_str());
                        }
                    }
                }
                showConfirmDialog = false;
                ChangeState(std::make_unique<StateWaiting>());
                RefreshGallery();
                return;
            }
            if (btnNo.HitTest(mX, mY)) {
                showConfirmDialog = false;
                return;
            }
            return;
        }

        if (btnConfirmDelete.HitTest(mX, mY)) {
            bool any = false;
            for (const auto& item : galleryMgr.GetItems()) if (item.selected) any = true;
            if (any) showConfirmDialog = true;
            return;
        }
        if (btnCancelDelete.HitTest(mX, mY)) {
            ChangeState(std::make_unique<StateWaiting>());
            return;
        }

        for (auto& item : galleryMgr.GetItems()) {
            Gdiplus::RectF r = item.rect;
            r.Y += galleryMgr.GetScrollY();
            if (mX >= r.X && mX <= r.X + r.Width &&
                mY >= r.Y && mY <= r.Y + r.Height) {
                item.selected = !item.selected;
                return;
            }
        }
        return;
    }

    if (GetState() == STATE_SELECTING) {
        for (const auto& b : buttons) {
            if (mX >= b.rect.X && mX <= b.rect.X + b.rect.Width &&
                mY >= b.rect.Y && mY <= b.rect.Y + b.rect.Height) {
                StartPuzzle(b.count);
                return;
            }
        }
        return;
    }

    if (GetState() == STATE_CLEARED) {
        if (btnReturn.HitTest(mX, mY)) {
            ChangeState(std::make_unique<StateWaiting>());
            pieces.clear();
            if (pD3D) pD3D->ClearOverlay();
            RefreshGallery();
            return;
        }
        if (btnExit.HitTest(mX, mY)) {
            PostQuitMessage(0);
            return;
        }
        return;
    }

    if (GetState() == STATE_PLAYING) {
        if (showRightClickMenu) {
            float mx = (float)mX, my = (float)mY;
            
            if (btnMenuReturn.HitTest(mx, my)) {
                showRightClickMenu = false;
                SaveGame();
                pieces.clear();
                if (pD3D) pD3D->ClearOverlay();
                ChangeState(std::make_unique<StateWaiting>());
                RefreshGallery();
                return;
            }
            
            if (btnSortEdges.HitTest(mx, my)) {
                float cx = (float)w / 2.0f; float cy = (float)h / 2.0f;
                float worldX = cx + (menuMouseX - cx) / zoom - panX;
                float worldY = cy + (menuMouseY - cy) / zoom - panY;

                LayoutEngine::SortEdges(pieces, selectedGroups, worldX, worldY);
                showRightClickMenu = false; if (pD3D) pD3D->ClearOverlay(); return;
            }
            if (btnSortArea.HitTest(mx, my)) {
                float cx = (float)w / 2.0f; float cy = (float)h / 2.0f;
                float worldX = cx + (menuMouseX - cx) / zoom - panX;
                float worldY = cy + (menuMouseY - cy) / zoom - panY;

                LayoutEngine::SortByArea(pieces, selectedGroups, cols, rows, worldX, worldY);
                showRightClickMenu = false; if (pD3D) pD3D->ClearOverlay(); return;
            }
            showRightClickMenu = false; if (pD3D) pD3D->ClearOverlay(); return;
        }
    }

    if (GetState() != STATE_PLAYING || pieces.empty()) return;

    float cx = (float)w / 2.0f;
    float cy = (float)h / 2.0f;
    float gameX = cx + (mX - cx) / zoom - panX;
    float gameY = cy + (mY - cy) / zoom - panY;

    if (!grabbedPiece) {
        bool hit = false;
        for (auto it = pieces.rbegin(); it != pieces.rend(); ++it) {
            if (it->HitTest(static_cast<int>(gameX), static_cast<int>(gameY))) {
                grabbedPiece = &(*it);
                hit = true;
                
                if (selectedGroups.find(grabbedPiece->groupId) == selectedGroups.end()) {
                    selectedGroups.clear();
                    selectedGroups.insert(grabbedPiece->groupId);
                }
                
                grabOffsetX = static_cast<int>(gameX - grabbedPiece->currentX);
                grabOffsetY = static_cast<int>(gameY - grabbedPiece->currentY);
                int gId = grabbedPiece->groupId;
                
                int grabbedIdX = grabbedPiece->idX;
                int grabbedIdY = grabbedPiece->idY;

                std::stable_partition(pieces.begin(), pieces.end(), [gId](const Piece& p) {
                    return p.groupId != gId;
                });
                
                for(auto& p : pieces) {
                    if (p.idX == grabbedIdX && p.idY == grabbedIdY) {
                        grabbedPiece = &p;
                        break;
                    }
                }
                break;
            }
        }
        
        if (!hit) {
            selectedGroups.clear();
            isSelectingArea = true;
            selectionStartX = gameX;
            selectionStartY = gameY;
            selectionCurrentX = gameX;
            selectionCurrentY = gameY;
        }
    }
}

//**************************
//*  IN    :int mX, int mY (マウス座標)、int w, int h (ウィンドウサイズ)
//*  OUT   :void
//*  ABOUT :マウスが動いた時の処理を行う（ピースの移動、ドラッグ選択等）。
//**************************
void PuzzleManager::OnMouseMove_Internal(int mX, int mY, int w, int h) {
    lastWindowW = w; lastWindowH = h;
    if (GetState() == STATE_PLAYING && isPanning) {
        float dx = static_cast<float>(mX - lastMouseX);
        float dy = static_cast<float>(mY - lastMouseY);
        panX += dx / zoom;
        panY += dy / zoom;
        lastMouseX = mX;
        lastMouseY = mY;
        return;
    }

    if (GetState() != STATE_PLAYING) return;

    float cx = (float)w / 2.0f;
    float cy = (float)h / 2.0f;
    float gameX = cx + (mX - cx) / zoom - panX;
    float gameY = cy + (mY - cy) / zoom - panY;

    if (isSelectingArea) {
        selectionCurrentX = gameX;
        selectionCurrentY = gameY;
        
        selectedGroups.clear();
        float minX = (std::min)(selectionStartX, selectionCurrentX);
        float maxX = (std::max)(selectionStartX, selectionCurrentX);
        float minY = (std::min)(selectionStartY, selectionCurrentY);
        float maxY = (std::max)(selectionStartY, selectionCurrentY);
        
        for (const auto& p : pieces) {
            float pieceCenterX = p.currentX + p.w / 2.0f;
            float pieceCenterY = p.currentY + p.h / 2.0f;
            if (pieceCenterX >= minX && pieceCenterX <= maxX &&
                pieceCenterY >= minY && pieceCenterY <= maxY) {
                selectedGroups.insert(p.groupId);
            }
        }
        return;
    }

    if (!grabbedPiece) return;

    float oldX = grabbedPiece->currentX;
    float oldY = grabbedPiece->currentY;
    
    float newX = static_cast<float>(gameX - grabOffsetX);
    float newY = static_cast<float>(gameY - grabOffsetY);
    
    float deltaX = newX - oldX;
    float deltaY = newY - oldY;
    
    for (auto& p : pieces) {
        if (selectedGroups.count(p.groupId)) {
            p.currentX += deltaX;
            p.currentY += deltaY;
        }
    }
}

//**************************
//*  IN    :int mX, int mY (マウス座標)
//*  OUT   :void
//*  ABOUT :マウスの左ボタンが離された時の処理を行う（ピースの配置、接続判定等）。
//**************************
void PuzzleManager::OnLButtonUp_Internal(int mX, int mY) {
    if (isSelectingArea) {
        isSelectingArea = false;
        return;
    }

    if (GetState() != STATE_PLAYING || !grabbedPiece) return;

    int gId = grabbedPiece->groupId;
    bool snapped = false;
    
    float dynamicSnapDist = (std::min)(pieces[0].w, pieces[0].h) * 0.5f;
    float bestDistSq = dynamicSnapDist * dynamicSnapDist;
    int targetGroupId = -1;
    float alignOffsetX = 0;
    float alignOffsetY = 0;

    for (auto& p1 : pieces) {
        if (p1.groupId != gId) continue;
        
        for (auto& p2 : pieces) {
            if (p2.groupId == gId) continue;
            
            bool adj = (abs(p1.idX - p2.idX) == 1 && p1.idY == p2.idY) ||
                       (abs(p1.idY - p2.idY) == 1 && p1.idX == p2.idX);
            if (adj) {
                float offset1X = p1.currentX - p1.baseX;
                float offset1Y = p1.currentY - p1.baseY;
                float offset2X = p2.currentX - p2.baseX;
                float offset2Y = p2.currentY - p2.baseY;
                
                float dx = offset1X - offset2X;
                float dy = offset1Y - offset2Y;
                float distSq = dx * dx + dy * dy;
                
                if (distSq < bestDistSq) {
                    bestDistSq = distSq;
                    targetGroupId = p2.groupId;
                    alignOffsetX = offset2X - offset1X;
                    alignOffsetY = offset2Y - offset1Y;
                    snapped = true;
                }
            }
        }
    }
    
    if (snapped) {
        for (auto& p : pieces) {
            if (p.groupId == gId) {
                p.currentX += alignOffsetX;
                p.currentY += alignOffsetY;
                p.groupId = targetGroupId;
            }
        }
    }
    
    grabbedPiece = nullptr;
    
    int firstGroup = pieces[0].groupId;
    bool allSame = true;
    for (const auto& p : pieces) {
        if (p.groupId != firstGroup) {
            allSame = false;
            break;
        }
    }
    if (allSame && !pieces.empty()) {
        ChangeState(std::make_unique<StateCleared>());
        DeleteSaveData();
        zoom = 1.0f;
        panX = 0.0f;
        panY = 0.0f;
        
        float currentOffsetX = pieces[0].currentX - pieces[0].baseX;
        float currentOffsetY = pieces[0].currentY - pieces[0].baseY;
        float targetOffsetX = static_cast<float>(WINDOW_WIDTH - originalWidth) / 2.0f;
        float targetOffsetY = static_cast<float>(WINDOW_HEIGHT - originalHeight) / 2.0f;
        
        float diffX = targetOffsetX - currentOffsetX;
        float diffY = targetOffsetY - currentOffsetY;
        
        for (auto& p : pieces) {
            p.currentX += diffX;
            p.currentY += diffY;
        }

        // クリア画面のUIはRender.cppのDrawD3D_Internalで処理されるようになった
    }
}

//**************************
//*  IN    :int x, int y (マウス座標)
//*  OUT   :void
//*  ABOUT :マウスの中ボタンが押された時の処理を行う（パンニング開始）。
//**************************
void PuzzleManager::OnMButtonDown_Internal(int x, int y) {
    if (GetState() == STATE_PLAYING) {
        isPanning = true;
        lastMouseX = x;
        lastMouseY = y;
    }
}

//**************************
//*  IN    :int x, int y (マウス座標)
//*  OUT   :void
//*  ABOUT :マウスの中ボタンが離された時の処理を行う（パンニング終了）。
//**************************
void PuzzleManager::OnMButtonUp_Internal(int x, int y) {
    isPanning = false;
}

//**************************
//*  IN    :int x, int y (マウス座標)
//*  OUT   :void
//*  ABOUT :マウスの右ボタンが押された時の処理を行う（右クリックメニューの表示等）。
//**************************
void PuzzleManager::OnRButtonDown_Internal(int x, int y) {
    if (GetState() == STATE_PLAYING) {
        showRightClickMenu = !showRightClickMenu;
        if (showRightClickMenu) {
            menuMouseX = (float)x;
            menuMouseY = (float)y;

            // D3D用のオーバーレイを生成
            if (pD3D) {
                // メニューボタンの初期化（既に.rectと.labelを設定済み）
                btnSortEdges.rect  = Gdiplus::RectF(menuMouseX, menuMouseY, 180, 45);
                btnSortEdges.label = L"エッジを分ける";
                btnSortArea.rect   = Gdiplus::RectF(menuMouseX, menuMouseY + 50, 180, 45);
                btnSortArea.label  = L"エリアで分ける";
                btnMenuReturn.rect = Gdiplus::RectF(menuMouseX, menuMouseY + 100, 180, 45);
                btnMenuReturn.label = L"選択画面へ戻る";

                Gdiplus::Bitmap bmp(lastWindowW, lastWindowH, PixelFormat32bppARGB);
                Gdiplus::Graphics g(&bmp);
                g.SetSmoothingMode(Gdiplus::SmoothingModeHighQuality);

                // コンテキストメニューの背景を描画
                UIPanel menuPanel(Gdiplus::RectF(menuMouseX - 5.0f, menuMouseY - 5.0f, 190.0f, 155.0f), UITheme::BG_PANEL(), UITheme::BORDER_LIGHT(), 1.0f);
                menuPanel.Draw(g);

                // コンポーネントを使用してボタンを描画
                btnSortEdges.Draw(g);
                btnSortArea.Draw(g);
                btnMenuReturn.Draw(g);
                
                pD3D->LoadOverlayFromGdiBitmap(&bmp);
            }
        } else {
            if (pD3D) pD3D->ClearOverlay();
        }
    }
}

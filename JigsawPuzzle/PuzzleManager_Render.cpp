#include "PuzzleManager.h"
#include "Constants.h"
#include "D3DRenderer.h"
#include "UIComponents.h"
#include <algorithm>
#include <cmath>
#include <set>

#undef min
#undef max

// ─────────────────────────────────────────────
// 内部ヘルパー：GDI+ の水平線を 1 行で引く
// ─────────────────────────────────────────────
static void DrawHLine(Gdiplus::Graphics& g, Gdiplus::Color c, float y, float w) {
    Gdiplus::Pen p(c, 1.0f);
    g.DrawLine(&p, 0.0f, y, w, y);
}

//**************************
//*  IN    :Gdiplus::Graphics& graphics, int clientWidth, int clientHeight
//*  OUT   :void
//*  ABOUT :GDI+ を使用して、ギャラリー画面・ピース数選択画面・UI を描画する。
//*          UIButton / UILabel / UIPanel / UIDialog を経由して描画する。
//**************************
void PuzzleManager::DrawGDI_Internal(Gdiplus::Graphics& graphics, int clientWidth, int clientHeight) {
    UpdateGalleryLayout(clientWidth, clientHeight);
    graphics.Clear(UITheme::BG_DARK());

    // ====================================================
    // ギャラリー画面 / 削除モード画面
    // ====================================================
    if (GetState() == STATE_WAITING || GetState() == STATE_DELETING) {
        const float HEADER_H = 100.0f;
        const float FOOTER_H = (GetState() == STATE_DELETING) ? 80.0f : 0.0f;

        // ── 1. サムネイル一覧（ヘッダー/フッターの下に描画） ──
        if (galleryMgr.GetItems().empty()) {
            UILabel empty(
                Gdiplus::RectF(0, HEADER_H, (float)clientWidth, (float)(clientHeight - HEADER_H)),
                L"PazzuleImage フォルダに画像がありません。", 18.0f);
            empty.color = UITheme::TEXT_GRAY();
            empty.Draw(graphics);
        } else {
            Gdiplus::RectF clipRect(0, HEADER_H, (float)clientWidth,
                                    (float)clientHeight - HEADER_H - FOOTER_H);
            graphics.SetClip(clipRect);
            graphics.TranslateTransform(0.0f, galleryMgr.GetScrollY());

            Gdiplus::Pen   borderPen(UITheme::BORDER_LIGHT(), 2.0f);
            Gdiplus::SolidBrush whiteFill(UITheme::TEXT_WHITE());
            Gdiplus::SolidBrush redFill(UITheme::BTN_RED());

            for (const auto& item : galleryMgr.GetItems()) {
                graphics.DrawImage(item.thumbnail, item.rect);
                graphics.DrawRectangle(&borderPen, item.rect.X, item.rect.Y,
                                       item.rect.Width, item.rect.Height);
                if (GetState() == STATE_DELETING) {
                    float cbSize = 25.0f;
                    Gdiplus::RectF cb(item.rect.X + item.rect.Width - cbSize - 5,
                                      item.rect.Y + 5, cbSize, cbSize);
                    graphics.FillRectangle(&whiteFill, cb);
                    graphics.DrawRectangle(&borderPen, cb.X, cb.Y, cb.Width, cb.Height);
                    if (item.selected) {
                        graphics.FillRectangle(&redFill, cb.X + 5, cb.Y + 5,
                                               cbSize - 10, cbSize - 10);
                    }
                }
            }
            graphics.ResetTransform();
            graphics.ResetClip();
        }

        // ── 2. ヘッダーパネル ──
        {
            UIPanel header(Gdiplus::RectF(0, 0, (float)clientWidth, HEADER_H), UITheme::BG_PANEL());
            header.Draw(graphics);
            DrawHLine(graphics, UITheme::BORDER_SUBTLE(), HEADER_H, (float)clientWidth);

            UILabel title(Gdiplus::RectF(0, 0, (float)clientWidth, HEADER_H),
                          L"Select a Puzzle or Drag & Drop an Image", 32.0f, /*bold=*/true);
            title.Draw(graphics);
        }

        // ── 3. 待機モード：削除モード移行ボタン ──
        if (GetState() == STATE_WAITING) {
            btnEnterDeleteMode.Draw(graphics);
        } else {
            // 削除モードラベル
            UILabel modeLabel(
                Gdiplus::RectF((float)clientWidth - 200, 30, 150, 40),
                L"削除モード", 18.0f);
            modeLabel.color = UITheme::TEXT_RED();
            modeLabel.hAlign = Gdiplus::StringAlignmentFar;
            modeLabel.Draw(graphics);

            // フッターパネル
            UIPanel footer(
                Gdiplus::RectF(0, (float)clientHeight - FOOTER_H, (float)clientWidth, FOOTER_H),
                UITheme::BG_PANEL());
            footer.Draw(graphics);
            DrawHLine(graphics, UITheme::BORDER_SUBTLE(),
                      (float)clientHeight - FOOTER_H, (float)clientWidth);

            btnConfirmDelete.Draw(graphics);
            btnCancelDelete.Draw(graphics);
        }

        // ── 4. 削除確認ダイアログ ──
        if (showConfirmDialog) {
            float dlgW = 400.0f, dlgH = 200.0f;
            float dlgX = (clientWidth - dlgW) / 2.0f;
            float dlgY = (clientHeight - dlgH) / 2.0f;

            // ダイアログ矩形を最新位置で再計算
            btnYes.rect = Gdiplus::RectF(dlgX + 50.0f,  dlgY + 120.0f, 120.0f, 40.0f);
            btnNo.rect  = Gdiplus::RectF(dlgX + 230.0f, dlgY + 120.0f, 120.0f, 40.0f);

            UIDialog dlg;
            dlg.visible    = true;
            dlg.background = UIPanel(
                Gdiplus::RectF(dlgX, dlgY, dlgW, dlgH),
                UITheme::BG_PANEL(), UITheme::BORDER_GOLD(), 2.0f);
            dlg.message    = UILabel(
                Gdiplus::RectF(dlgX, dlgY + 40, dlgW, 40),
                L"選択しているパズルを削除しますか？", 18.0f);
            dlg.buttons    = { btnYes, btnNo };
            dlg.Draw(graphics);
        }
    }

    // ====================================================
    // ピース数選択画面
    // ====================================================
    if (GetState() == STATE_SELECTING) {
        // 薄暗い背景画像
        if (image) {
            Gdiplus::ColorMatrix mx = {
                0.4f,0,0,0,0,  0,0.4f,0,0,0,  0,0,0.4f,0,0,  0,0,0,1,0,  0,0,0,0,1
            };
            Gdiplus::ImageAttributes attr;
            attr.SetColorMatrix(&mx);
            int drawX = (clientWidth  - originalWidth)  / 2;
            int drawY = (clientHeight - originalHeight) / 2;
            Gdiplus::Rect dest(drawX, drawY, originalWidth, originalHeight);
            graphics.DrawImage(image, dest, 0, 0, originalWidth, originalHeight,
                               Gdiplus::UnitPixel, &attr);
        }

        // タイトル
        UILabel title(
            Gdiplus::RectF(0, (float)(WINDOW_HEIGHT / 2 - 100), (float)clientWidth, 50.0f),
            L"Select Piece Count", 36.0f, /*bold=*/true);
        title.Draw(graphics);

        // ピース数ボタン群
        for (const auto& b : buttons) {
            WCHAR text[32];
            swprintf_s(text, L"%d Pieces", b.count);
            UIButton btn(b.rect, std::wstring(text), UITheme::BTN_BLUE());
            btn.fontSize = 20.0f;
            btn.borderWidth = 2.0f;
            btn.Draw(graphics);
        }
    }
}

//**************************
//*  IN    :D3DRenderer& d3d, int clientWidth, int clientHeight
//*  OUT   :void
//*  ABOUT :Direct3D を使用して、パズルピースや選択範囲の描画を行う。
//**************************
void PuzzleManager::DrawD3D_Internal(D3DRenderer& d3d, int clientWidth, int clientHeight) {
    if (GetState() != STATE_PLAYING && GetState() != STATE_CLEARED) return;

    instances.clear();
    int  grabbedGroupId = grabbedPiece ? grabbedPiece->groupId : -1;
    bool cleared        = (GetState() == STATE_CLEARED);

    std::vector<int> gridGroups(cols * rows, -1);
    for (const auto& p : pieces)
        gridGroups[p.idY * cols + p.idX] = p.groupId;

    float cx = clientWidth  / 2.0f;
    float cy = clientHeight / 2.0f;

    for (const auto& p : pieces) {
        InstanceData d;
        d.w    = (float)p.w * zoom;
        d.h    = (float)p.h * zoom;
        d.x    = cx + (p.currentX + panX - cx) * zoom;
        d.y    = cy + (p.currentY + panY - cy) * zoom;
        d.srcX = p.baseX;
        d.srcY = p.baseY;
        d.pad  = 0.0f;

        d.edgeTop[0]    = p.edgeTop.pos;    d.edgeTop[1]    = p.edgeTop.w;
        d.edgeTop[2]    = p.edgeTop.h    * (float)p.edgeTop.dir;
        d.edgeTop[3]    = p.edgeTop.skewX;
        d.edgeRight[0]  = p.edgeRight.pos;  d.edgeRight[1]  = p.edgeRight.w;
        d.edgeRight[2]  = p.edgeRight.h  * (float)p.edgeRight.dir;
        d.edgeRight[3]  = p.edgeRight.skewY;
        d.edgeBottom[0] = p.edgeBottom.pos; d.edgeBottom[1] = p.edgeBottom.w;
        d.edgeBottom[2] = p.edgeBottom.h * (float)p.edgeBottom.dir;
        d.edgeBottom[3] = p.edgeBottom.skewX;
        d.edgeLeft[0]   = p.edgeLeft.pos;   d.edgeLeft[1]   = p.edgeLeft.w;
        d.edgeLeft[2]   = p.edgeLeft.h   * (float)p.edgeLeft.dir;
        d.edgeLeft[3]   = p.edgeLeft.skewY;

        d.connected[0] = (p.idY > 0        && gridGroups[(p.idY-1)*cols+p.idX]   == p.groupId) ? 1.f : 0.f;
        d.connected[1] = (p.idX < cols - 1 && gridGroups[p.idY*cols + p.idX + 1] == p.groupId) ? 1.f : 0.f;
        d.connected[2] = (p.idY < rows - 1 && gridGroups[(p.idY+1)*cols+p.idX]   == p.groupId) ? 1.f : 0.f;
        d.connected[3] = (p.idX > 0        && gridGroups[p.idY*cols + p.idX - 1] == p.groupId) ? 1.f : 0.f;

        if (isSelectingArea) {
            d.state = (selectedGroups.count(p.groupId)) ? 1.f : 0.f;
        } else {
            d.state = (!cleared && grabbedGroupId != -1 && p.groupId == grabbedGroupId) ? 1.f : 0.f;
            if (!cleared && !selectedGroups.empty() && selectedGroups.count(p.groupId))
                d.state = 1.f;
        }
        instances.push_back(d);
    }

    // 範囲選択矩形の描画データ
    if (isSelectingArea) {
        InstanceData sd = {0};
        float minX = (std::min)(selectionStartX, selectionCurrentX);
        float maxX = (std::max)(selectionStartX, selectionCurrentX);
        float minY = (std::min)(selectionStartY, selectionCurrentY);
        float maxY = (std::max)(selectionStartY, selectionCurrentY);
        sd.w   = (maxX - minX) * zoom;
        sd.h   = (maxY - minY) * zoom;
        sd.x   = cx + (minX + panX - cx) * zoom;
        sd.y   = cy + (minY + panY - cy) * zoom;
        sd.pad = 1.0f;
        instances.push_back(sd);
    }

    d3d.DrawPieces(instances, (float)clientWidth, (float)clientHeight,
                   (float)originalWidth, (float)originalHeight, cleared, zoom);

    // ── 5. クリア画面オーバーレイ (GDI+ Overlay) ──
    if (cleared && pD3D) {
        Gdiplus::Bitmap overlayBmp(clientWidth, clientHeight, PixelFormat32bppARGB);
        Gdiplus::Graphics g(&overlayBmp);
        g.SetSmoothingMode(Gdiplus::SmoothingModeHighQuality);

        // 背景を少し暗く
        Gdiplus::SolidBrush dimBrush(Gdiplus::Color(150, 0, 0, 0));
        g.FillRectangle(&dimBrush, 0, 0, clientWidth, clientHeight);

        // "CLEAR!!" ロゴ
        UILabel logo(Gdiplus::RectF(0, cy - 150, (float)clientWidth, 100), L"CLEAR!!", 72.0f, true);
        logo.color = UITheme::TEXT_GOLD();
        logo.Draw(g);

        // ボタンのレイアウトと描画
        float btnW = 300.0f;
        float btnH = 50.0f;
        btnReturn.rect  = Gdiplus::RectF(cx - btnW / 2, cy + 30, btnW, btnH);
        btnReturn.label = L"ギャラリーに戻る";
        btnReturn.bgColor = UITheme::BTN_BLUE();
        btnReturn.Draw(g);

        btnExit.rect  = Gdiplus::RectF(cx - btnW / 2, cy + 100, btnW, btnH);
        btnExit.label = L"終了する";
        btnExit.bgColor = UITheme::BTN_RED();
        btnExit.Draw(g);

        pD3D->LoadOverlayFromGdiBitmap(&overlayBmp);
    }
}

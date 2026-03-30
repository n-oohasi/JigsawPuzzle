#include "PuzzleManager.h"
#include "Constants.h"
#include "D3DRenderer.h"
#include <random>
#include <cmath>
#include <algorithm>
#include <cwchar>
#include <set>
#include "PuzzleStates.h"

#undef min
#undef max

//**************************
//*  IN    :D3DRenderer* renderer
//*  OUT   :void
//*  ABOUT :初期化処理。レンダラーの設定とギャラリーの更新を行う。
//**************************
void PuzzleManager::Init(D3DRenderer* renderer) {
    pD3D = renderer;
    ChangeState(std::make_unique<StateWaiting>());
    RefreshGallery();
}

//**************************
//*  IN    :なし
//*  OUT   :void
//*  ABOUT :ギャラリー項目を再読み込みし、サムネイルを作成する。
//**************************
void PuzzleManager::RefreshGallery() {
    galleryMgr.Refresh(HasSaveData());
    UpdateGalleryLayout(lastWindowW, lastWindowH);
}

//**************************
//*  IN    :int w, int h (ウィンドウの幅と高さ)
//*  OUT   :void
//*  ABOUT :ギャラリーのサムネイルやボタンのレイアウトを更新する。
//**************************
void PuzzleManager::UpdateGalleryLayout(int w, int h) {
    lastWindowW = w;
    lastWindowH = h;
    
    galleryMgr.UpdateLayout(w, h);

    float btnW = 120.0f;
    float btnH = 40.0f;
    btnEnterDeleteMode.rect = Gdiplus::RectF(w - btnW - 30.0f, 30.0f, btnW, btnH);
    btnEnterDeleteMode.label = L"削除";
    
    btnConfirmDelete.rect = Gdiplus::RectF(w - (btnW * 2 + 50.0f), h - btnH - 30.0f, btnW, btnH);
    btnConfirmDelete.label = L"削除";

    btnCancelDelete.rect = Gdiplus::RectF(w - (btnW + 30.0f), h - btnH - 30.0f, btnW, btnH);
    btnCancelDelete.label = L"キャンセル";

    float dlgW = 400.0f;
    float dlgH = 200.0f;
    float dlgX = (w - dlgW) / 2.0f;
    float dlgY = (h - dlgH) / 2.0f;
    btnYes.rect = Gdiplus::RectF(dlgX + 50.0f, dlgY + 120.0f, 120.0f, 40.0f);
    btnYes.label = L"はい";

    btnNo.rect = Gdiplus::RectF(dlgX + 230.0f, dlgY + 120.0f, 120.0f, 40.0f);
    btnNo.label = L"いいえ";
}

//**************************
//*  IN    :const WCHAR* filePath (画像ファイルのパス)
//*  OUT   :void
//*  ABOUT :指定されたパズル画像を読み込み、パズル開始準備をする。
//**************************
void PuzzleManager::LoadPuzzleImage(const WCHAR* filePath) {
    if (image) {
        delete image;
        image = nullptr;
    }
    pieces.clear();
    grabbedPiece = nullptr;
    currentLoadedImagePath = filePath;
    
    Gdiplus::Image tempImage(filePath);
    if (tempImage.GetLastStatus() != Gdiplus::Ok) return;

    UINT w = tempImage.GetWidth();
    UINT h = tempImage.GetHeight();
    if (w == 0 || h == 0) return;

    int maxW = 900;
    int maxH = 600;
    
    float scale = (std::min)(static_cast<float>(maxW) / w, static_cast<float>(maxH) / h);
    if (scale > 1.0f) scale = 1.0f; 
    
    int scaledW = static_cast<int>(w * scale);
    int scaledH = static_cast<int>(h * scale);
    
    Gdiplus::Bitmap* scaledBitmap = new Gdiplus::Bitmap(scaledW, scaledH, PixelFormat32bppARGB);
    Gdiplus::Graphics g(scaledBitmap);
    g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
    g.DrawImage(&tempImage, Gdiplus::Rect(0, 0, scaledW, scaledH), 0, 0, w, h, Gdiplus::UnitPixel);

    image = scaledBitmap;
    originalWidth = scaledW;
    originalHeight = scaledH;

    // Load to D3D
    if (pD3D) pD3D->LoadImageFromGdiBitmap(scaledBitmap);

    ChangeState(std::make_unique<StateSelecting>());
}

//**************************
//*  IN    :int targetPieceCount (目標のピース数)
//*  OUT   :void
//*  ABOUT :パズルを開始する。ピースを生成し、ランダムに配置する。
//**************************
void PuzzleManager::StartPuzzle(int targetPieceCount) {
    pieces.clear();
    vEdges.clear();
    hEdges.clear();
    grabbedPiece = nullptr;
    zoom = 1.0f;
    panX = 0.0f;
    panY = 0.0f;
    isPanning = false;

    float imgAspect = static_cast<float>(originalWidth) / static_cast<float>(originalHeight);
    
    int bestCols = 1, bestRows = targetPieceCount;
    float bestDiff = 1e10f;
    for (int r = 1; r <= targetPieceCount; ++r) {
        if (targetPieceCount % r == 0) {
            int c = targetPieceCount / r;
            float currentAspect = static_cast<float>(c) / static_cast<float>(r);
            float diff = std::abs(currentAspect - imgAspect);
            if (diff < bestDiff) {
                bestDiff = diff;
                bestCols = c;
                bestRows = r;
            }
        }
    }
    cols = bestCols;
    rows = bestRows;

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<int> dirDist(0, 1);
    std::uniform_real_distribution<float> posDist(0.35f, 0.65f);
    std::uniform_real_distribution<float> widthDist(0.15f, 0.25f); 
    std::uniform_real_distribution<float> heightDist(0.08f, 0.14f); 
    std::uniform_real_distribution<float> skewDist(-0.08f, 0.08f);

    auto makeEdge = [&]() -> EdgeDef {
        EdgeDef e;
        e.dir = (dirDist(gen) == 0 ? -1 : 1);
        e.pos = posDist(gen);
        e.w = widthDist(gen);
        e.h = heightDist(gen);
        e.skewX = skewDist(gen);
        e.skewY = skewDist(gen);
        return e;
    };

    vEdges.clear();
    hEdges.clear();
    for (int i = 0; i < (cols - 1) * rows; ++i) vEdges.push_back(makeEdge());
    for (int i = 0; i < cols * (rows - 1); ++i) hEdges.push_back(makeEdge());

    std::uniform_real_distribution<float> distX(0, (float)WINDOW_WIDTH - 100);
    std::uniform_real_distribution<float> distY(0, (float)WINDOW_HEIGHT - 100);

    int nextGroupId = 0;
    for (int y = 0; y < rows; ++y) {
        for (int x = 0; x < cols; ++x) {
            Piece p;
            p.idX = x; p.idY = y;
            
            int startX = (x * originalWidth) / cols;
            int startY = (y * originalHeight) / rows;
            int endX = ((x + 1) * originalWidth) / cols;
            int endY = ((y + 1) * originalHeight) / rows;

            p.baseX = static_cast<float>(startX);
            p.baseY = static_cast<float>(startY);
            p.w = endX - startX;
            p.h = endY - startY;
            
            p.currentX = distX(gen);
            p.currentY = distY(gen);
            p.groupId = nextGroupId++;
            
            if (y == 0) p.edgeTop.dir = 0;
            else {
                p.edgeTop = hEdges[(y - 1) * cols + x];
                p.edgeTop.dir = -p.edgeTop.dir;
            }
            if (y == rows - 1) p.edgeBottom.dir = 0;
            else p.edgeBottom = hEdges[y * cols + x];

            if (x == 0) p.edgeLeft.dir = 0;
            else {
                p.edgeLeft = vEdges[y * (cols - 1) + (x - 1)];
                p.edgeLeft.dir = -p.edgeLeft.dir;
            }
            if (x == cols - 1) p.edgeRight.dir = 0;
            else p.edgeRight = vEdges[y * (cols - 1) + x];
            
            pieces.push_back(p);
        }
    }
    
    ChangeState(std::make_unique<StatePlaying>());
}

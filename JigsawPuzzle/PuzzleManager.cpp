#include "PuzzleManager.h"
#include "Constants.h"
#include "D3DRenderer.h"
#include <set>
#include "PuzzleStates.h"
#include "PuzzleSerializer.h"

#undef min
#undef max

//**************************
//*  IN    :std::unique_ptr<IPuzzleState> newState
//*  OUT   :void
//*  ABOUT :状態を変更する。
//**************************
void PuzzleManager::ChangeState(std::unique_ptr<IPuzzleState> newState) {
    if (pState) pState->OnExit(this);
    pState = std::move(newState);
    if (pState) pState->OnEnter(this);
}

//**************************
//*  IN    :なし
//*  OUT   :State  現在のゲーム状態
//*  ABOUT :pState の型を dynamic_cast で判定して State 列挙値を返す。
//*          currentState メンバーを廃止し、唯一の状態情報源をここに一元化した。
//**************************
PuzzleManager::State PuzzleManager::GetState() const {
    if (!pState)                                   return STATE_WAITING;
    if (dynamic_cast<StatePlaying*>(pState.get())) return STATE_PLAYING;
    if (dynamic_cast<StateCleared*>(pState.get())) return STATE_CLEARED;
    if (dynamic_cast<StateDeleting*>(pState.get())) return STATE_DELETING;
    if (dynamic_cast<StateSelecting*>(pState.get())) return STATE_SELECTING;
    return STATE_WAITING;
}

//**************************
//*  IN    :なし
//*  OUT   :なし
//*  ABOUT :コンストラクタ。パズル設定の初期化を行う。
//**************************
PuzzleManager::PuzzleManager() : pState(nullptr), image(nullptr), grabbedPiece(nullptr), pD3D(nullptr), zoom(1.0f), panX(0.0f), panY(0.0f), isPanning(false), showConfirmDialog(false), lastWindowW(1280), lastWindowH(720), showRightClickMenu(false), isSelectingArea(false), selectionStartX(0), selectionStartY(0), selectionCurrentX(0), selectionCurrentY(0) {
    int options[] = {24, 96, 144, 576, 988};
    float btnWidth = 150.0f;
    float btnHeight = 60.0f;
    float startX = (WINDOW_WIDTH - (5 * btnWidth + 4 * 20.0f)) / 2.0f;
    float y = WINDOW_HEIGHT / 2.0f + 50.0f;
    
    for (int i = 0; i < 5; ++i) {
        Button b;
        b.rect = Gdiplus::RectF(startX + i * (btnWidth + 20.0f), y, btnWidth, btnHeight);
        b.count = options[i];
        buttons.push_back(b);
    }
}

//**************************
//*  IN    :なし
//*  OUT   :なし
//*  ABOUT :デストラクタ。リソースの解放を行い、プレイ中ならセーブを行う。
//**************************
PuzzleManager::~PuzzleManager() {
    if (GetState() == STATE_PLAYING && !pieces.empty()) {
        SaveGame();
    }
    if (image) {
        delete image;
    }
}

struct SaveHeader {}; // 旧構造体は PuzzleSerializer.h の Header に移行

//**************************
//*  IN    :なし
//*  OUT   :void
//*  ABOUT :現在のプレイ状況を PuzzleSerializer を介してファイルに保存する。
//**************************
void PuzzleManager::SaveGame() {
    PuzzleSaveData data;
    data.cols           = cols;
    data.rows           = rows;
    data.originalWidth  = originalWidth;
    data.originalHeight = originalHeight;
    data.zoom           = zoom;
    data.panX           = panX;
    data.panY           = panY;
    data.imagePath      = currentLoadedImagePath;
    data.pieces         = pieces;
    PuzzleSerializer::Save(data);
}

//**************************
//*  IN    :なし
//*  OUT   :bool  成功したかどうか
//*  ABOUT :PuzzleSerializer を介してファイルからプレイ状況を読み込む。
//*          画像の再読み込みと Direct3D テクスチャの更新も行う。
//**************************
bool PuzzleManager::LoadGame() {
    PuzzleSaveData data;
    if (!PuzzleSerializer::Load(data)) return false;

    cols            = data.cols;
    rows            = data.rows;
    originalWidth   = data.originalWidth;
    originalHeight  = data.originalHeight;
    zoom            = data.zoom;
    panX            = data.panX;
    panY            = data.panY;
    pieces          = std::move(data.pieces);

    if (image) { delete image; image = nullptr; }
    grabbedPiece = nullptr;
    isPanning    = false;

    Gdiplus::Image tempImage(data.imagePath.c_str());
    if (tempImage.GetLastStatus() == Gdiplus::Ok) {
        Gdiplus::Bitmap* scaledBitmap = new Gdiplus::Bitmap(originalWidth, originalHeight, PixelFormat32bppARGB);
        Gdiplus::Graphics g(scaledBitmap);
        g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        g.DrawImage(&tempImage, Gdiplus::Rect(0, 0, originalWidth, originalHeight),
                    0, 0, (INT)tempImage.GetWidth(), (INT)tempImage.GetHeight(), Gdiplus::UnitPixel);
        image = scaledBitmap;
        if (pD3D) pD3D->LoadImageFromGdiBitmap(scaledBitmap);
    } else {
        DeleteSaveData();
        return false;
    }
    currentLoadedImagePath = data.imagePath;
    ChangeState(std::make_unique<StatePlaying>());
    return true;
}

//**************************
//*  IN    :なし
//*  OUT   :void
//*  ABOUT :PuzzleSerializer を介してセーブデータファイルを削除する。
//**************************
void PuzzleManager::DeleteSaveData() {
    PuzzleSerializer::Delete();
}

//**************************
//*  IN    :なし
//*  OUT   :bool  存在するかどうか
//*  ABOUT :PuzzleSerializer を介してセーブデータの存在を確認する。
//**************************
bool PuzzleManager::HasSaveData() {
    return PuzzleSerializer::Exists();
}

//**************************
//*  IN    :int delta
//*  OUT   :void
//*  ABOUT :マウスホイールイベントを現在の状態に転送。
//**************************
void PuzzleManager::OnMouseWheel(int delta) { if (pState) pState->OnMouseWheel(this, delta); }

//**************************
//*  IN    :int x, int y, int w, int h
//*  OUT   :void
//*  ABOUT :左ボタン押下イベントを現在の状態に転送。
//**************************
void PuzzleManager::OnLButtonDown(int x, int y, int w, int h) { if (pState) pState->OnLButtonDown(this, x, y, w, h); }

//**************************
//*  IN    :int x, int y
//*  OUT   :void
//*  ABOUT :左ボタン離上イベントを現在の状態に転送。
//**************************
void PuzzleManager::OnLButtonUp(int x, int y) { if (pState) pState->OnLButtonUp(this, x, y); }

//**************************
//*  IN    :int x, int y
//*  OUT   :void
//*  ABOUT :中ボタン押下イベントを現在の状態に転送。
//**************************
void PuzzleManager::OnMButtonDown(int x, int y) { if (pState) pState->OnMButtonDown(this, x, y); }

//**************************
//*  IN    :int x, int y
//*  OUT   :void
//*  ABOUT :中ボタン離上イベントを現在の状態に転送。
//**************************
void PuzzleManager::OnMButtonUp(int x, int y) { if (pState) pState->OnMButtonUp(this, x, y); }

//**************************
//*  IN    :int x, int y, int w, int h
//*  OUT   :void
//*  ABOUT :マウス移動イベントを現在の状態に転送。
//**************************
void PuzzleManager::OnMouseMove(int x, int y, int w, int h) { if (pState) pState->OnMouseMove(this, x, y, w, h); }

//**************************
//*  IN    :int x, int y
//*  OUT   :void
//*  ABOUT :右ボタン押下イベントを現在の状態に転送。
//**************************
void PuzzleManager::OnRButtonDown(int x, int y) { if (pState) pState->OnRButtonDown(this, x, y); }

//**************************
//*  IN    :Gdiplus::Graphics& graphics, int clientWidth, int clientHeight
//*  OUT   :void
//*  ABOUT :GDI描画イベントを現在の状態に転送。
//**************************
void PuzzleManager::DrawGDI(Gdiplus::Graphics& graphics, int clientWidth, int clientHeight) { if (pState) pState->DrawGDI(this, graphics, clientWidth, clientHeight); }

//**************************
//*  IN    :D3DRenderer& d3d, int clientWidth, int clientHeight
//*  OUT   :void
//*  ABOUT :D3D描画イベントを現在の状態に転送。
//**************************
void PuzzleManager::DrawD3D(D3DRenderer& d3d, int clientWidth, int clientHeight) { if (pState) pState->DrawD3D(this, d3d, clientWidth, clientHeight); }




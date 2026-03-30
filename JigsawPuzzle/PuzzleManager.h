#pragma once
#include <vector>
#include <windows.h>
#include <gdiplus.h>
#include <string>
#include <set>
#include <memory>
#include "Piece.h"
#include "D3DRenderer.h"
// PuzzleStates.h はステートクラス定義の際に .cpp でインクルードします。
#include "PuzzleSerializer.h"
#include "UIComponents.h"
#include "GalleryManager.h"

// GalleryItem 構造体は GalleryManager.h に移動しました。
class IPuzzleState;
class StateWaiting;
class StateDeleting;
class StateSelecting;
class StatePlaying;
class StateCleared;

class PuzzleManager {
public:
    enum State {
        STATE_WAITING,
        STATE_DELETING,
        STATE_SELECTING,
        STATE_PLAYING,
        STATE_CLEARED
    };

    struct Button {
        Gdiplus::RectF rect;
        int count;
    };

private:
    std::unique_ptr<IPuzzleState> pState;
    void ChangeState(std::unique_ptr<IPuzzleState> newState);

public:
    // ステートクラスに公開するか、アクセサを提供する必要があります
    // よりクリーンなリファクタリングのため、PuzzleStateクラスをPuzzleManagerのfriendにします
    friend class StateWaiting;
    friend class StateDeleting;
    friend class StateSelecting;
    friend class StatePlaying;
    friend class StateCleared;
    
private:
    // currentState メンバーは廃止。状態は pState の型から GetState() で取得する。

    std::vector<Piece> pieces;
    Gdiplus::Image* image;
    int originalWidth;
    int originalHeight;
    int cols;
    int rows;
    
    std::vector<EdgeDef> vEdges;
    std::vector<EdgeDef> hEdges;

    Piece* grabbedPiece;
    int grabOffsetX;
    int grabOffsetY;

    std::vector<Button> buttons;
    std::vector<InstanceData> instances;
    GalleryManager galleryMgr;
    float zoom;
    float panX, panY;
    int lastMouseX, lastMouseY;
    bool isPanning;
    int lastWindowW, lastWindowH;
    D3DRenderer* pD3D;

    UIButton btnReturn;
    UIButton btnExit;

    UIButton btnEnterDeleteMode;
    UIButton btnConfirmDelete;
    UIButton btnCancelDelete;
    UIButton btnYes;
    UIButton btnNo;
    bool showConfirmDialog;

    bool showRightClickMenu;
    UIButton btnSortEdges;
    UIButton btnSortArea;
    UIButton btnMenuReturn;
    float menuMouseX, menuMouseY; // スクリーン空間でのクリック位置

    bool isSelectingArea;
    float selectionStartX, selectionStartY;
    float selectionCurrentX, selectionCurrentY;
    std::set<int> selectedGroups;

public:
    PuzzleManager();
    ~PuzzleManager();

    void Init(D3DRenderer* renderer);
    void RefreshGallery();
    void UpdateGalleryLayout(int w, int h);
    
    void LoadPuzzleImage(const WCHAR* filePath);
    void StartPuzzle(int targetPieceCount);

    std::wstring currentLoadedImagePath;
    void SaveGame();
    bool LoadGame();
    void DeleteSaveData();
    bool HasSaveData();
    
    void OnMouseWheel(int delta);

    void OnLButtonDown(int x, int y, int w, int h);
    void OnLButtonUp(int x, int y);
    void OnMButtonDown(int x, int y);
    void OnMButtonUp(int x, int y);
    void OnMouseMove(int x, int y, int w, int h);
    void OnRButtonDown(int x, int y);
    
    void DrawGDI(Gdiplus::Graphics& graphics, int clientWidth, int clientHeight);
    void DrawGDI_Internal(Gdiplus::Graphics& graphics, int clientWidth, int clientHeight);
    void DrawD3D(D3DRenderer& d3d, int clientWidth, int clientHeight);
    void DrawD3D_Internal(D3DRenderer& d3d, int clientWidth, int clientHeight);
    
    // 各ステート公認の内部イベントハンドラ
    void OnLButtonDown_Internal(int x, int y, int w, int h);
    void OnLButtonUp_Internal(int x, int y);
    void OnMouseMove_Internal(int x, int y, int w, int h);
    void OnRButtonDown_Internal(int x, int y);
    void OnMouseWheel_Internal(int delta);
    void OnMButtonDown_Internal(int x, int y);
    void OnMButtonUp_Internal(int x, int y);
    
    //**************************
    //*  IN    :なし
    //*  OUT   :State  現在の状態
    //*  ABOUT :pState の型を判定して現在のゲーム状態を返す。
    //*          currentState メンバーを廃止し、ここに情報を一元化した。
    //**************************
    State GetState() const;
    bool HasImage() const { return image != nullptr; }
};

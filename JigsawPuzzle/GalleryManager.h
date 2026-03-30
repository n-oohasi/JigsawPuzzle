#pragma once
#include <vector>
#include <string>
#include <windows.h>
#include <gdiplus.h>
#include <algorithm>

//**************************
//*  ABOUT :ギャラリーの各パズル項目を表す構造体。
//**************************
struct GalleryItem {
    std::wstring path;
    Gdiplus::Bitmap* thumbnail = nullptr;
    Gdiplus::RectF rect;
    bool selected = false;

    void Cleanup() {
        if (thumbnail) {
            delete thumbnail;
            thumbnail = nullptr;
        }
    }
};

//**************************
//*  ABOUT :ギャラリー表示のデータとロジックを管理するクラス。
//**************************
class GalleryManager {
public:
    GalleryManager();
    ~GalleryManager();

    // ギャラリーの更新（フォルダ走査・サムネイル作成）
    void Refresh(bool hasSaveData);

    // レイアウト計算
    void UpdateLayout(int windowW, int windowH);

    // スクロール制御
    void Scroll(float delta, int windowH);
    float GetScrollY() const { return scrollY; }
    void SetScrollY(float y) { scrollY = y; }

    // データアクセス
    std::vector<GalleryItem>& GetItems() { return items; }
    const std::vector<GalleryItem>& GetItems() const { return items; }

private:
    std::vector<GalleryItem> items;
    float scrollY;
};

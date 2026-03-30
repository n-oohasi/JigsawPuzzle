#include "GalleryManager.h"
#include <cmath>
#include <cwchar>

GalleryManager::GalleryManager() : scrollY(0.0f) {}

GalleryManager::~GalleryManager() {
    for (auto& item : items) item.Cleanup();
}

//**************************
//*  ABOUT :ギャラリーの更新。フォルダを走査して項目を構築。
//**************************
void GalleryManager::Refresh(bool hasSaveData) {
    for (auto& item : items) item.Cleanup();
    items.clear();
    scrollY = 0.0f;

    if (hasSaveData) {
        GalleryItem resumeItem;
        resumeItem.path = L"RESUME_SAVE";
        
        Gdiplus::Bitmap* thumb = new Gdiplus::Bitmap(240, 180, PixelFormat32bppARGB);
        Gdiplus::Graphics g(thumb);
        g.Clear(Gdiplus::Color(255, 40, 70, 120));
        Gdiplus::FontFamily ff(L"Arial");
        Gdiplus::Font f(&ff, 24, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::SolidBrush textBrush(Gdiplus::Color(255, 255, 255, 255));
        Gdiplus::StringFormat format;
        format.SetAlignment(Gdiplus::StringAlignmentCenter);
        format.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        g.DrawString(L"前回の続きから", -1, &f, Gdiplus::RectF(0, 0, 240, 180), &format, &textBrush);
        
        resumeItem.thumbnail = thumb;
        resumeItem.selected = false;
        items.push_back(resumeItem);
    }

    WIN32_FIND_DATAW fd;
    HANDLE hFind = FindFirstFileW(L"PazzuleImage\\*", &fd);
    if (hFind != INVALID_HANDLE_VALUE) {
        do {
            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
                std::wstring path = L"PazzuleImage\\";
                path += fd.cFileName;

                Gdiplus::Image img(path.c_str());
                if (img.GetLastStatus() == Gdiplus::Ok) {
                    UINT w = img.GetWidth();
                    UINT h = img.GetHeight();
                    float scale = (std::min)(240.0f / w, 180.0f / h);
                    int tw = static_cast<int>(w * scale);
                    int th = static_cast<int>(h * scale);
                    
                    Gdiplus::Bitmap* thumb = new Gdiplus::Bitmap(240, 180, PixelFormat32bppARGB);
                    Gdiplus::Graphics g(thumb);
                    g.Clear(Gdiplus::Color(255, 40, 40, 40));
                    g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
                    g.DrawImage(&img, Gdiplus::Rect((240 - tw) / 2, (180 - th) / 2, tw, th), 0, 0, w, h, Gdiplus::UnitPixel);
                    
                    GalleryItem item;
                    item.path = path;
                    item.thumbnail = thumb;
                    item.selected = false;
                    items.push_back(item);
                }
            }
        } while (FindNextFileW(hFind, &fd));
        FindClose(hFind);
    }
}

//**************************
//*  ABOUT :各ギャラリー項目の配置（矩形）を計算。
//**************************
void GalleryManager::UpdateLayout(int w, int h) {
    int cols = 4;
    float padding = 30.0f;
    float thumbW = 240.0f;
    float thumbH = 180.0f;
    float startX = (w - (cols * thumbW + (cols - 1) * padding)) / 2.0f;
    float startY = 120.0f;

    for (size_t i = 0; i < items.size(); ++i) {
        int x = i % cols;
        int y = static_cast<int>(i / cols);
        items[i].rect = Gdiplus::RectF(startX + x * (thumbW + padding), startY + y * (thumbH + padding), thumbW, thumbH);
    }
}

//**************************
//*  ABOUT :ギャラリーのスクロール処理。上下の端で制限。
//**************************
void GalleryManager::Scroll(float delta, int windowH) {
    scrollY += delta * 0.5f;
    if (scrollY > 0) scrollY = 0;
    
    int rowCount = static_cast<int>((items.size() + 3) / 4);
    float totalH = 120.0f + rowCount * (180.0f + 30.0f) + 50.0f;
    float minScroll = windowH - totalH;
    if (minScroll > 0) minScroll = 0;
    if (scrollY < minScroll) scrollY = minScroll;
}

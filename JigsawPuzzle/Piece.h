#pragma once
#include <windows.h>
#include <gdiplus.h>

struct EdgeDef {
    int dir;
    float pos;
    float w;
    float h;
    float skewX;
    float skewY;
};

struct Piece {
    int idX;
    int idY;
    float baseX;
    float baseY;
    float currentX;
    float currentY;
    int w;
    int h;
    int groupId;
    
    EdgeDef edgeTop;
    EdgeDef edgeRight;
    EdgeDef edgeBottom;
    EdgeDef edgeLeft;

    Piece() : idX(0), idY(0), baseX(0), baseY(0), currentX(0), currentY(0), w(0), h(0), groupId(0) {}

    //**************************
    //*  IN    :Gdiplus::GraphicsPath& path, Gdiplus::PointF p1, Gdiplus::PointF p2, const EdgeDef& def, bool reverse
    //*  OUT   :void
    //*  ABOUT :ピースの端（エッジ）の形状をパスに追加する。
    //**************************
    void AddEdgeToPath(Gdiplus::GraphicsPath& path, Gdiplus::PointF p1, Gdiplus::PointF p2, const EdgeDef& def, bool reverse) const {
        if (def.dir == 0) {
            path.AddLine(p1, p2);
            return;
        }

        float C = def.pos;
        float W = def.w;
        float H = def.h * def.dir;

        float neckW = W * 0.2f;
        float n1 = C - W * 0.5f;
        float n2 = C + W * 0.5f;

        Gdiplus::PointF normPts[13];
        normPts[0] = Gdiplus::PointF(0.0f, 0.0f);
        normPts[1] = Gdiplus::PointF(n1 - W * 0.1f, 0.0f);
        normPts[2] = Gdiplus::PointF(n1, 0.0f);
        normPts[3] = Gdiplus::PointF(C - neckW + def.skewX*0.5f, H * 0.2f); 

        normPts[4] = Gdiplus::PointF(C - W * 0.6f + def.skewX, H * 0.8f + def.skewY);
        normPts[5] = Gdiplus::PointF(C - W * 0.2f + def.skewX, H + def.skewY); 
        normPts[6] = Gdiplus::PointF(C + def.skewX*0.2f, H + def.skewY); 

        normPts[7] = Gdiplus::PointF(C + W * 0.2f + def.skewX, H + def.skewY); 
        normPts[8] = Gdiplus::PointF(C + W * 0.6f + def.skewX, H * 0.8f + def.skewY);
        normPts[9] = Gdiplus::PointF(C + neckW + def.skewX*0.5f, H * 0.2f); 

        normPts[10] = Gdiplus::PointF(n2, 0.0f);
        normPts[11] = Gdiplus::PointF(n2 + W * 0.1f, 0.0f);
        normPts[12] = Gdiplus::PointF(1.0f, 0.0f);

        float dx = p2.X - p1.X;
        float dy = p2.Y - p1.Y;
        float nx = dy;
        float ny = -dx;

        Gdiplus::PointF finalPts[13];
        for (int i = 0; i < 13; ++i) {
            int srcIdx = reverse ? (12 - i) : i;

            float u = normPts[srcIdx].X;
            float v = normPts[srcIdx].Y;
            
            if (reverse) {
                u = 1.0f - u;
                v = -v; 
            }

            finalPts[i].X = p1.X + dx * u + nx * v;
            finalPts[i].Y = p1.Y + dy * u + ny * v;
        }
        
        path.AddBeziers(finalPts, 13);
    }

    //**************************
    //*  IN    :Gdiplus::Graphics& graphics, Gdiplus::Image* image, bool isGrabbedGroup, bool isCleared
    //*  OUT   :void
    //*  ABOUT :GDI+を使用してピースを描画する（主にデバッグや初期化用）。
    //**************************
    void Draw(Gdiplus::Graphics& graphics, Gdiplus::Image* image, bool isGrabbedGroup, bool isCleared) const {
        if (!image) return;

        int drawX = static_cast<int>(currentX);
        int drawY = static_cast<int>(currentY);

        Gdiplus::PointF p_TL(static_cast<Gdiplus::REAL>(drawX), static_cast<Gdiplus::REAL>(drawY));
        Gdiplus::PointF p_TR(static_cast<Gdiplus::REAL>(drawX + w), static_cast<Gdiplus::REAL>(drawY));
        Gdiplus::PointF p_BR(static_cast<Gdiplus::REAL>(drawX + w), static_cast<Gdiplus::REAL>(drawY + h));
        Gdiplus::PointF p_BL(static_cast<Gdiplus::REAL>(drawX), static_cast<Gdiplus::REAL>(drawY + h));

        Gdiplus::GraphicsPath path;
        
        AddEdgeToPath(path, p_TL, p_TR, edgeTop, false);
        AddEdgeToPath(path, p_TR, p_BR, edgeRight, false);
        AddEdgeToPath(path, p_BR, p_BL, edgeBottom, true);
        AddEdgeToPath(path, p_BL, p_TL, edgeLeft, true);

        Gdiplus::TextureBrush brush(image, Gdiplus::WrapModeClamp);
        brush.TranslateTransform(currentX - baseX, currentY - baseY);
        
        graphics.FillPath(&brush, &path);

        if (!isCleared) {
            Gdiplus::Pen blackPen(Gdiplus::Color(255, 0, 0, 0), 1.0f);
            graphics.DrawPath(&blackPen, &path);
        }

        if (isGrabbedGroup) {
            Gdiplus::Pen yellowPen(Gdiplus::Color(255, 255, 255, 0), 3.0f);
            graphics.DrawPath(&yellowPen, &path);
        }
    }

    //**************************
    //*  IN    :int mouseX, int mouseY
    //*  OUT   :bool、ヒットしたかどうか
    //*  ABOUT :マウス座標がピース内にあるか判定する。
    //**************************
    bool HitTest(int mouseX, int mouseY) const {
        int drawX = static_cast<int>(currentX);
        int drawY = static_cast<int>(currentY);

        Gdiplus::PointF p_TL(static_cast<Gdiplus::REAL>(drawX), static_cast<Gdiplus::REAL>(drawY));
        Gdiplus::PointF p_TR(static_cast<Gdiplus::REAL>(drawX + w), static_cast<Gdiplus::REAL>(drawY));
        Gdiplus::PointF p_BR(static_cast<Gdiplus::REAL>(drawX + w), static_cast<Gdiplus::REAL>(drawY + h));
        Gdiplus::PointF p_BL(static_cast<Gdiplus::REAL>(drawX), static_cast<Gdiplus::REAL>(drawY + h));

        Gdiplus::GraphicsPath path;
        AddEdgeToPath(path, p_TL, p_TR, edgeTop, false);
        AddEdgeToPath(path, p_TR, p_BR, edgeRight, false);
        AddEdgeToPath(path, p_BR, p_BL, edgeBottom, true);
        AddEdgeToPath(path, p_BL, p_TL, edgeLeft, true);

        Gdiplus::Region region(&path);
        return region.IsVisible(mouseX, mouseY) != 0;
    }
};

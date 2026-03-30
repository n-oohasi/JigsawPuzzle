#pragma once
#include <vector>
#include <set>
#include "Piece.h"

//**************************
//*  ABOUT :ピースの配置・整列ロジックを専門に扱うエンジンクラス。
//*          PuzzleManager から数学的・幾何学的な計算を分離するために使用する。
//**************************
class LayoutEngine {
public:
    //**************************
    //*  IN    :std::vector<Piece>& pieces, const std::set<int>& selectedGroups, float centerX, float centerY
    //*  OUT   :void
    //*  ABOUT :エッジ（端）のピースを抽出し、指定座標を中心にグリッド状に整列させる。
    //**************************
    static void SortEdges(std::vector<Piece>& pieces, const std::set<int>& selectedGroups, float centerX, float centerY);

    //**************************
    //*  IN    :std::vector<Piece>& pieces, const std::set<int>& selectedGroups, int cols, int rows, float centerX, float centerY
    //*  OUT   :void
    //*  ABOUT :ピースを本来の位置に基づいて9つのエリアに分け、それぞれをグリッド状に整列させる。
    //**************************
    static void SortByArea(std::vector<Piece>& pieces, const std::set<int>& selectedGroups, int cols, int rows, float centerX, float centerY);
};

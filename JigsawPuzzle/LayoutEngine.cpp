#include "LayoutEngine.h"
#include <random>
#include <algorithm>
#include <cmath>
#include <map>

//**************************
//*  ABOUT :エッジピースを一箇所に集め、グリッド状に並べる。
//**************************
void LayoutEngine::SortEdges(std::vector<Piece>& pieces, const std::set<int>& selectedGroups, float centerX, float centerY) {
    std::vector<int> targetGroups;
    std::set<int> visitedGroups;
    for (auto& p : pieces) {
        if (visitedGroups.count(p.groupId)) continue;
        bool isEdge = (p.edgeTop.dir == 0 || p.edgeBottom.dir == 0 || p.edgeLeft.dir == 0 || p.edgeRight.dir == 0);
        if (isEdge && (selectedGroups.empty() || selectedGroups.find(p.groupId) != selectedGroups.end())) {
            targetGroups.push_back(p.groupId);
        }
        visitedGroups.insert(p.groupId);
    }

    if (!targetGroups.empty()) {
        std::random_device rd; std::mt19937 gen(rd());
        std::shuffle(targetGroups.begin(), targetGroups.end(), gen);

        int count = (int)targetGroups.size();
        int gridCols = (int)ceil(sqrt(count));
        float pieceSize = (std::max)((float)pieces[0].w, (float)pieces[0].h);
        float spacing = pieceSize * 1.5f;
        std::uniform_real_distribution<float> jitter(-pieceSize * 0.15f, pieceSize * 0.15f);

        for (int i = 0; i < count; ++i) {
            int gId = targetGroups[i];
            int ix = i % gridCols;
            int iy = i / gridCols;
            float targetX = centerX + (ix - gridCols / 2.0f) * spacing + jitter(gen);
            float targetY = centerY + (iy - gridCols / 2.0f) * spacing + jitter(gen);

            float dx = 0, dy = 0;
            for (auto& p : pieces) {
                if (p.groupId == gId) {
                    dx = targetX - p.currentX;
                    dy = targetY - p.currentY;
                    break;
                }
            }
            for (auto& p : pieces) if (p.groupId == gId) { p.currentX += dx; p.currentY += dy; }
        }
    }
}

//**************************
//*  ABOUT :ピースを画像上の本来の位置によって9つのエリアに分別し、並べる。
//**************************
void LayoutEngine::SortByArea(std::vector<Piece>& pieces, const std::set<int>& selectedGroups, int cols, int rows, float centerX, float centerY) {
    if (pieces.empty()) return;

    float pieceSize = (std::max)((float)pieces[0].w, (float)pieces[0].h);
    float areaUnitSize = pieceSize * (sqrt((float)pieces.size() / 9.0f) * 1.5f + 2.0f);

    std::map<int, std::vector<int>> areaToGroups;
    std::set<int> processedGroups;
    for (auto& p : pieces) {
        if (processedGroups.count(p.groupId)) continue;
        if (!selectedGroups.empty() && selectedGroups.find(p.groupId) == selectedGroups.end()) continue;
        
        int gridX = (p.idX * 3) / (cols > 0 ? cols : 1);
        int gridY = (p.idY * 3) / (rows > 0 ? rows : 1);
        int areaIdx = (std::min)(2, gridY) * 3 + (std::min)(2, gridX);
        areaToGroups[areaIdx].push_back(p.groupId);
        processedGroups.insert(p.groupId);
    }

    std::random_device rd; std::mt19937 gen(rd());
    for (auto& entry : areaToGroups) {
        int areaIdx = entry.first;
        float areaCenterX = centerX + (areaIdx % 3 - 1.0f) * areaUnitSize;
        float areaCenterY = centerY + (areaIdx / 3 - 1.0f) * areaUnitSize;

        auto& groupIds = entry.second;
        std::shuffle(groupIds.begin(), groupIds.end(), gen);

        int subCols = (int)ceil(sqrt(groupIds.size()));
        float subSpacing = pieceSize * 1.3f;
        std::uniform_real_distribution<float> jitter(-pieceSize * 0.15f, pieceSize * 0.15f);

        for (int i = 0; i < (int)groupIds.size(); ++i) {
            int gId = groupIds[i];
            float targetX = areaCenterX + (i % subCols - subCols / 2.0f) * subSpacing + jitter(gen);
            float targetY = areaCenterY + (i / subCols - subCols / 2.0f) * subSpacing + jitter(gen);

            float dx = 0, dy = 0;
            for (auto& p : pieces) {
                if (p.groupId == gId) {
                    dx = targetX - p.currentX;
                    dy = targetY - p.currentY;
                    break;
                }
            }
            for (auto& p : pieces) if (p.groupId == gId) { p.currentX += dx; p.currentY += dy; }
        }
    }
}

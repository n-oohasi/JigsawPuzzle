#pragma once
#include "IPuzzleState.h"

class StateWaiting : public IPuzzleState {
public:
    void OnLButtonDown(PuzzleManager* mgr, int x, int y, int w, int h) override;
    void OnMouseWheel(PuzzleManager* mgr, int delta) override;
    void DrawGDI(PuzzleManager* mgr, Gdiplus::Graphics& graphics, int w, int h) override;
};

class StateDeleting : public IPuzzleState {
public:
    void OnLButtonDown(PuzzleManager* mgr, int x, int y, int w, int h) override;
    void OnMouseWheel(PuzzleManager* mgr, int delta) override;
    void DrawGDI(PuzzleManager* mgr, Gdiplus::Graphics& graphics, int w, int h) override;
};

class StateSelecting : public IPuzzleState {
public:
    void OnLButtonDown(PuzzleManager* mgr, int x, int y, int w, int h) override;
    void DrawGDI(PuzzleManager* mgr, Gdiplus::Graphics& graphics, int w, int h) override;
};

class StatePlaying : public IPuzzleState {
public:
    void OnEnter(PuzzleManager* mgr) override;
    void OnLButtonDown(PuzzleManager* mgr, int x, int y, int w, int h) override;
    void OnLButtonUp(PuzzleManager* mgr, int x, int y) override;
    void OnMouseMove(PuzzleManager* mgr, int x, int y, int w, int h) override;
    void OnRButtonDown(PuzzleManager* mgr, int x, int y) override;
    void OnMouseWheel(PuzzleManager* mgr, int delta) override;
    void OnMButtonDown(PuzzleManager* mgr, int x, int y) override;
    void OnMButtonUp(PuzzleManager* mgr, int x, int y) override;
    void DrawD3D(PuzzleManager* mgr, D3DRenderer& d3d, int w, int h) override;
};

class StateCleared : public IPuzzleState {
public:
    void OnLButtonDown(PuzzleManager* mgr, int x, int y, int w, int h) override;
    void DrawD3D(PuzzleManager* mgr, D3DRenderer& d3d, int w, int h) override;
};

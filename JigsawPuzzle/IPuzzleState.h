#pragma once
#include <windows.h>
#include <gdiplus.h>

class PuzzleManager;
class D3DRenderer;

class IPuzzleState {
public:
    virtual ~IPuzzleState() {}
    virtual void OnEnter(PuzzleManager* mgr) {}
    virtual void OnExit(PuzzleManager* mgr) {}
    
    virtual void OnLButtonDown(PuzzleManager* mgr, int x, int y, int w, int h) {}
    virtual void OnLButtonUp(PuzzleManager* mgr, int x, int y) {}
    virtual void OnMouseMove(PuzzleManager* mgr, int x, int y, int w, int h) {}
    virtual void OnRButtonDown(PuzzleManager* mgr, int x, int y) {}
    virtual void OnMouseWheel(PuzzleManager* mgr, int delta) {}
    virtual void OnMButtonDown(PuzzleManager* mgr, int x, int y) {}
    virtual void OnMButtonUp(PuzzleManager* mgr, int x, int y) {}
    
    virtual void DrawGDI(PuzzleManager* mgr, Gdiplus::Graphics& graphics, int w, int h) {}
    virtual void DrawD3D(PuzzleManager* mgr, D3DRenderer& d3d, int w, int h) {}
};

#pragma once
#include <windows.h>
#include <d3d11.h>
#include <vector>

namespace Gdiplus { class Bitmap; }

struct InstanceData {
    float x, y;
    float w, h;
    float srcX, srcY;
    float state;
    float pad;
    float connected[4];
    float edgeTop[4]; // dir, pos, radius, skew
    float edgeRight[4];
    float edgeBottom[4];
    float edgeLeft[4];
};

struct ConstantBuffer {
    float ScreenW, ScreenH;
    float ImageW, ImageH;
    float isCleared;
    float zoom;
    float pad[2];
};

class D3DRenderer {
public:
    ID3D11Device* device;
    ID3D11DeviceContext* context;
    IDXGISwapChain* swapChain;
    ID3D11RenderTargetView* rtv;
    
    ID3D11VertexShader* quadVS;
    ID3D11PixelShader*  quadPS;
    ID3D11InputLayout*  inputLayout;
    
    ID3D11Buffer* quadVB;
    ID3D11Buffer* instanceBuffer;
    ID3D11Buffer* constantBuffer;
    
    ID3D11SamplerState* samplerState;
    ID3D11ShaderResourceView* imageSRV;
    ID3D11ShaderResourceView* overlaySRV;
    ID3D11BlendState* blendState;

    D3DRenderer() : device(nullptr), context(nullptr), swapChain(nullptr), rtv(nullptr),
        quadVS(nullptr), quadPS(nullptr), inputLayout(nullptr), quadVB(nullptr),
        instanceBuffer(nullptr), constantBuffer(nullptr), samplerState(nullptr),
        imageSRV(nullptr), overlaySRV(nullptr), blendState(nullptr) {}
    
    bool Init(HWND hWnd, int width, int height);
    void Cleanup();
    
    void LoadImageFromGdiBitmap(Gdiplus::Bitmap* bmp);
    void LoadOverlayFromGdiBitmap(Gdiplus::Bitmap* bmp);
    void ClearOverlay();
    
    void DrawPieces(const std::vector<InstanceData>& instances, float screenW, float screenH, float imgW, float imgH, bool isCleared, float zoom);
};

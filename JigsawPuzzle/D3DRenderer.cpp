#include "D3DRenderer.h"
#include <gdiplus.h>
#include <d3dcompiler.h>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "d3dcompiler.lib")

const char* ShaderSource = R"(
cbuffer cb0 : register(b0) {
    float2 ScreenDimensions;
    float2 ImageDimensions;
    float isCleared;
    float zoom;
    float2 pad;
};

struct VS_IN {
    float2 Pos : POSITION;
    float2 instPos : INST_POS;
    float2 instSize : INST_SIZE;
    float2 instSrc : INST_SRC;
    float state : INST_STATE;
    float pad : INST_PAD;
    float4 connected : INST_CONN;
    float4 eTop : INST_ETOP;
    float4 eRight : INST_ERIGHT;
    float4 eBottom : INST_EBOTTOM;
    float4 eLeft : INST_ELEFT;
};

struct PS_IN {
    float4 Pos : SV_POSITION;
    float2 LocalUV : TEXCOORD0; 
    float2 ImageUV : TEXCOORD1; 
    float state : BLENDINDICES;
    float pad : BLENDWEIGHT;
    float4 connected : COLOR0;
    float4 eTop : COLOR1;
    float4 eRight : COLOR2;
    float4 eBottom : COLOR3;
    float4 eLeft : COLOR4;
};

PS_IN VS(VS_IN input) {
    PS_IN output;
    output.LocalUV = input.Pos;
    
    float pw = input.instSize.x;
    float ph = input.instSize.y;
    float px = input.instPos.x + input.Pos.x * pw;
    float py = input.instPos.y + input.Pos.y * ph;
    
    output.Pos = float4( (px / ScreenDimensions.x) * 2.0 - 1.0, 
                        1.0 - (py / ScreenDimensions.y) * 2.0, 0.5, 1.0);
                        
    float srcPx = input.instSrc.x + input.Pos.x * (pw / zoom);
    float srcPy = input.instSrc.y + input.Pos.y * (ph / zoom);
    output.ImageUV = float2(srcPx / ImageDimensions.x, srcPy / ImageDimensions.y);
    
    output.state = input.state;
    output.pad = input.pad;
    output.connected = input.connected;
    output.eTop = input.eTop;
    output.eRight = input.eRight;
    output.eBottom = input.eBottom;
    output.eLeft = input.eLeft;
    return output;
}

float GetAlpha(float2 p, float4 eT, float4 eR, float4 eB, float4 eL) {
    bool insideSquare = (p.x >= 0.0 && p.x <= 1.0 && p.y >= 0.0 && p.y <= 1.0);

    float dirT = sign(eT.z); float hT = abs(eT.z);
    if (dirT != 0.0) {
        float rnd = frac(eT.x * 123.456) * 0.5 + 0.35;
        float ry = hT / (1.0 + rnd); float cy = hT - ry; float rx = eT.y / 2.0;
        float sy = abs(p.y); float sx = p.x - (eT.x + eT.w * (sy / max(hT, 0.001)));
        float v = (sx*sx)/(rx*rx) + ((sy - cy)*(sy - cy))/(ry*ry);
        if (dirT > 0.0 && p.y < 0.0 && v <= 1.0) return 1.0;
        if (dirT < 0.0 && p.y >= 0.0 && p.y <= hT && v <= 1.0) return -1.0;
    }

    float dirR = sign(eR.z); float hR = abs(eR.z);
    if (dirR != 0.0) {
        float rnd = frac(eR.x * 123.456) * 0.5 + 0.35;
        float ry = hR / (1.0 + rnd); float cy = hR - ry; float rx = eR.y / 2.0;
        float sy = abs(p.x - 1.0); float sx = p.y - (eR.x + eR.w * (sy / max(hR, 0.001)));
        float v = (sx*sx)/(rx*rx) + ((sy - cy)*(sy - cy))/(ry*ry);
        if (dirR > 0.0 && p.x > 1.0 && v <= 1.0) return 1.0;
        if (dirR < 0.0 && p.x <= 1.0 && p.x >= 1.0 - hR && v <= 1.0) return -1.0;
    }

    float dirB = sign(eB.z); float hB = abs(eB.z);
    if (dirB != 0.0) {
        float rnd = frac(eB.x * 123.456) * 0.5 + 0.35;
        float ry = hB / (1.0 + rnd); float cy = hB - ry; float rx = eB.y / 2.0;
        float sy = abs(p.y - 1.0); float sx = p.x - (eB.x + eB.w * (sy / max(hB, 0.001)));
        float v = (sx*sx)/(rx*rx) + ((sy - cy)*(sy - cy))/(ry*ry);
        if (dirB > 0.0 && p.y > 1.0 && v <= 1.0) return 1.0;
        if (dirB < 0.0 && p.y <= 1.0 && p.y >= 1.0 - hB && v <= 1.0) return -1.0;
    }

    float dirL = sign(eL.z); float hL = abs(eL.z);
    if (dirL != 0.0) {
        float rnd = frac(eL.x * 123.456) * 0.5 + 0.35;
        float ry = hL / (1.0 + rnd); float cy = hL - ry; float rx = eL.y / 2.0;
        float sy = abs(p.x); float sx = p.y - (eL.x + eL.w * (sy / max(hL, 0.001)));
        float v = (sx*sx)/(rx*rx) + ((sy - cy)*(sy - cy))/(ry*ry);
        if (dirL > 0.0 && p.x < 0.0 && v <= 1.0) return 1.0;
        if (dirL < 0.0 && p.x >= 0.0 && p.x <= hL && v <= 1.0) return -1.0;
    }

    if (insideSquare) return 1.0;
    return -1.0;
}

Texture2D tex : register(t0);
SamplerState sam : register(s0);

float4 PS(PS_IN input) : SV_Target {
    if (input.pad > 0.5) {
        if (input.LocalUV.x < 0.0 || input.LocalUV.x > 1.0 || input.LocalUV.y < 0.0 || input.LocalUV.y > 1.0) discard;
        return float4(0.2, 0.6, 1.0, 0.3); // 選択範囲の色
    }

    float a = GetAlpha(input.LocalUV, input.eTop, input.eRight, input.eBottom, input.eLeft);
    if (a < 0.0) discard;

    float dx = ddx(input.LocalUV.x) * 1.3;
    float dy = ddy(input.LocalUV.y) * 1.3;
    float aL = GetAlpha(input.LocalUV - float2(dx, 0), input.eTop, input.eRight, input.eBottom, input.eLeft);
    float aR = GetAlpha(input.LocalUV + float2(dx, 0), input.eTop, input.eRight, input.eBottom, input.eLeft);
    float aU = GetAlpha(input.LocalUV - float2(0, dy), input.eTop, input.eRight, input.eBottom, input.eLeft);
    float aD = GetAlpha(input.LocalUV + float2(0, dy), input.eTop, input.eRight, input.eBottom, input.eLeft);

    
    int closestEdge = -1;
    if (input.LocalUV.y <= 0.0) closestEdge = 0;
    else if (input.LocalUV.x >= 1.0) closestEdge = 1;
    else if (input.LocalUV.y >= 1.0) closestEdge = 2;
    else if (input.LocalUV.x <= 0.0) closestEdge = 3;
    else {
        float dT = input.LocalUV.y;
        float dR = 1.0 - input.LocalUV.x;
        float dB = 1.0 - input.LocalUV.y;
        float dL = input.LocalUV.x;
        float md = min(min(dT, dR), min(dB, dL));
        if (md == dT) closestEdge = 0;
        else if (md == dR) closestEdge = 1;
        else if (md == dB) closestEdge = 2;
        else closestEdge = 3;
    }
    
    bool isConnected = false;
    if (closestEdge == 0 && input.connected.x > 0.5) isConnected = true;
    if (closestEdge == 1 && input.connected.y > 0.5) isConnected = true;
    if (closestEdge == 2 && input.connected.z > 0.5) isConnected = true;
    if (closestEdge == 3 && input.connected.w > 0.5) isConnected = true;

    bool isEdge = (!isConnected) && (aL < 0.0 || aR < 0.0 || aU < 0.0 || aD < 0.0);

    float4 c = tex.Sample(sam, input.ImageUV);

    if (input.state > 0.5 && isEdge) return float4(1.0, 1.0, 0.0, 1.0);
    if (isCleared < 0.5 && isEdge) return float4(0.0, 0.0, 0.0, 1.0);
    return c;
}
)";

//**************************
//*  IN    :HWND hWnd, int width, int height
//*  OUT   :bool、成功したかどうか
//*  ABOUT :Direct3D11の初期化を行う。
//**************************
bool D3DRenderer::Init(HWND hWnd, int width, int height) {
    DXGI_SWAP_CHAIN_DESC scd = {};
    scd.BufferCount = 1;
    scd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    scd.BufferDesc.Width = width;
    scd.BufferDesc.Height = height;
    scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    scd.OutputWindow = hWnd;
    scd.SampleDesc.Count = 1;
    scd.Windowed = TRUE;

    if (FAILED(D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, nullptr, 0,
        D3D11_SDK_VERSION, &scd, &swapChain, &device, nullptr, &context))) return false;

    ID3D11Texture2D* pBackBuffer = nullptr;
    swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (LPVOID*)&pBackBuffer);
    device->CreateRenderTargetView(pBackBuffer, nullptr, &rtv);
    pBackBuffer->Release();

    ID3DBlob* vsBlob = nullptr;
    D3DCompile(ShaderSource, lstrlenA(ShaderSource), nullptr, nullptr, nullptr, "VS", "vs_4_0", 0, 0, &vsBlob, nullptr);
    device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, &quadVS);

    ID3DBlob* psBlob = nullptr;
    D3DCompile(ShaderSource, lstrlenA(ShaderSource), nullptr, nullptr, nullptr, "PS", "ps_4_0", 0, 0, &psBlob, nullptr);
    device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, &quadPS);
    psBlob->Release();

    D3D11_INPUT_ELEMENT_DESC layout[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "INST_POS", 0, DXGI_FORMAT_R32G32_FLOAT, 1, 0, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "INST_SIZE", 0, DXGI_FORMAT_R32G32_FLOAT, 1, 8, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "INST_SRC", 0, DXGI_FORMAT_R32G32_FLOAT, 1, 16, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "INST_STATE", 0, DXGI_FORMAT_R32_FLOAT, 1, 24, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "INST_PAD", 0, DXGI_FORMAT_R32_FLOAT, 1, 28, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "INST_CONN", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 32, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "INST_ETOP", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 48, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "INST_ERIGHT", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 64, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "INST_EBOTTOM", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 80, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
        { "INST_ELEFT", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 96, D3D11_INPUT_PER_INSTANCE_DATA, 1 }
    };
    device->CreateInputLayout(layout, 11, vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), &inputLayout);
    vsBlob->Release();

    struct Vertex { float x, y; };
    Vertex vertices[] = {
        { -0.2f, -0.2f }, {  1.2f, -0.2f },
        { -0.2f,  1.2f }, {  1.2f,  1.2f }
    };
    D3D11_BUFFER_DESC bd = {};
    bd.Usage = D3D11_USAGE_DEFAULT;
    bd.ByteWidth = sizeof(vertices);
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA initData = {};
    initData.pSysMem = vertices;
    device->CreateBuffer(&bd, &initData, &quadVB);

    ZeroMemory(&bd, sizeof(bd));
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.ByteWidth = sizeof(InstanceData) * 3000;
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    device->CreateBuffer(&bd, nullptr, &instanceBuffer);

    ZeroMemory(&bd, sizeof(bd));
    bd.Usage = D3D11_USAGE_DEFAULT;
    bd.ByteWidth = sizeof(ConstantBuffer);
    bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    device->CreateBuffer(&bd, nullptr, &constantBuffer);

    D3D11_SAMPLER_DESC sampDesc = {};
    sampDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sampDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    device->CreateSamplerState(&sampDesc, &samplerState);

    D3D11_BLEND_DESC blendDesc = {};
    blendDesc.RenderTarget[0].BlendEnable = TRUE;
    blendDesc.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
    blendDesc.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    blendDesc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    blendDesc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    blendDesc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
    blendDesc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    blendDesc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    device->CreateBlendState(&blendDesc, &blendState);

    return true;
}

//**************************
//*  IN    :Gdiplus::Bitmap* bmp
//*  OUT   :void
//*  ABOUT :GDI+のBitmapからDirect3Dのテクスチャを作成する。
//**************************
void D3DRenderer::LoadImageFromGdiBitmap(Gdiplus::Bitmap* bmp) {
    if (imageSRV) { imageSRV->Release(); imageSRV = nullptr; }
    if (!bmp) return;
    
    UINT w = bmp->GetWidth();
    UINT h = bmp->GetHeight();
    Gdiplus::Rect rect(0, 0, w, h);
    Gdiplus::BitmapData bmpData;
    bmp->LockBits(&rect, Gdiplus::ImageLockModeRead, PixelFormat32bppARGB, &bmpData);

    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = w;
    desc.Height = h;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    
    D3D11_SUBRESOURCE_DATA subData = {};
    subData.pSysMem = bmpData.Scan0;
    subData.SysMemPitch = bmpData.Stride;
    
    ID3D11Texture2D* tex = nullptr;
    device->CreateTexture2D(&desc, &subData, &tex);
    device->CreateShaderResourceView(tex, nullptr, &imageSRV);
    tex->Release();
    
    bmp->UnlockBits(&bmpData);
}

//**************************
//*  IN    :Gdiplus::Bitmap* bmp
//*  OUT   :void
//*  ABOUT :オーバーレイ表示用のテクスチャを作成する。
//**************************
void D3DRenderer::LoadOverlayFromGdiBitmap(Gdiplus::Bitmap* bmp) {
    ClearOverlay();
    if (!bmp) return;
    
    UINT w = bmp->GetWidth();
    UINT h = bmp->GetHeight();
    Gdiplus::Rect rect(0, 0, w, h);
    Gdiplus::BitmapData bmpData;
    bmp->LockBits(&rect, Gdiplus::ImageLockModeRead, PixelFormat32bppARGB, &bmpData);

    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = w;
    desc.Height = h;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    
    D3D11_SUBRESOURCE_DATA subData = {};
    subData.pSysMem = bmpData.Scan0;
    subData.SysMemPitch = bmpData.Stride;
    
    ID3D11Texture2D* tex = nullptr;
    if (SUCCEEDED(device->CreateTexture2D(&desc, &subData, &tex))) {
        device->CreateShaderResourceView(tex, nullptr, &overlaySRV);
        tex->Release();
    }
    
    bmp->UnlockBits(&bmpData);
}

//**************************
//*  IN    :なし
//*  OUT   :void
//*  ABOUT :オーバーレイ表示用のテクスチャを解放する。
//**************************
void D3DRenderer::ClearOverlay() {
    if (overlaySRV) { overlaySRV->Release(); overlaySRV = nullptr; }
}

//**************************
//*  IN    :const std::vector<InstanceData>& instances, float screenW, float screenH, float imgW, float imgH, bool isCleared, float zoom
//*  OUT   :void
//*  ABOUT :パズルピースやオーバーレイを描画する。
//**************************
void D3DRenderer::DrawPieces(const std::vector<InstanceData>& instances, float screenW, float screenH, float imgW, float imgH, bool isCleared, float zoom) {
    if (!context || instances.empty() || !imageSRV) return;

    float clearColor[4] = { 0.13f, 0.13f, 0.13f, 1.0f }; // ダークグレー
    context->ClearRenderTargetView(rtv, clearColor);
    context->OMSetRenderTargets(1, &rtv, nullptr);
    context->OMSetBlendState(blendState, nullptr, 0xffffffff);

    D3D11_VIEWPORT vp = { 0.0f, 0.0f, screenW, screenH, 0.0f, 1.0f };
    context->RSSetViewports(1, &vp);

    ConstantBuffer cb;
    cb.ScreenW = screenW;
    cb.ScreenH = screenH;
    cb.ImageW = imgW;
    cb.ImageH = imgH;
    cb.isCleared = isCleared ? 1.0f : 0.0f;
    cb.zoom = zoom;
    cb.pad[0] = 0; cb.pad[1] = 0;
    context->UpdateSubresource(constantBuffer, 0, nullptr, &cb, 0, 0);

    D3D11_MAPPED_SUBRESOURCE mapped;
    if (SUCCEEDED(context->Map(instanceBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
        memcpy(mapped.pData, instances.data(), instances.size() * sizeof(InstanceData));
        context->Unmap(instanceBuffer, 0);
    }

    context->IASetInputLayout(inputLayout);
    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

    UINT strides[2] = { sizeof(float)*2, sizeof(InstanceData) };
    UINT offsets[2] = { 0, 0 };
    ID3D11Buffer* buffers[2] = { quadVB, instanceBuffer };
    context->IASetVertexBuffers(0, 2, buffers, strides, offsets);

    context->VSSetShader(quadVS, nullptr, 0);
    context->VSSetConstantBuffers(0, 1, &constantBuffer);
    
    context->PSSetShader(quadPS, nullptr, 0);
    context->PSSetConstantBuffers(0, 1, &constantBuffer);
    context->PSSetShaderResources(0, 1, &imageSRV);
    context->PSSetSamplers(0, 1, &samplerState);

    context->DrawInstanced(4, static_cast<UINT>(instances.size()), 0, 0);

    if (overlaySRV) {
        context->PSSetShaderResources(0, 1, &overlaySRV);
        
        InstanceData overlayInst = {};
        overlayInst.x = 0.0f; overlayInst.y = 0.0f;
        overlayInst.w = screenW; overlayInst.h = screenH;
        overlayInst.srcX = 0; overlayInst.srcY = 0;
        
        D3D11_MAPPED_SUBRESOURCE mapped2;
        if (SUCCEEDED(context->Map(instanceBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped2))) {
            memcpy(mapped2.pData, &overlayInst, sizeof(InstanceData));
            context->Unmap(instanceBuffer, 0);
        }
        
        ConstantBuffer cb2;
        cb2.ScreenW = screenW;
        cb2.ScreenH = screenH;
        cb2.ImageW = screenW;
        cb2.ImageH = screenH;
        cb2.isCleared = isCleared ? 1.0f : 0.0f;
        cb2.zoom = 1.0f;
        cb2.pad[0] = 0; cb2.pad[1] = 0;
        context->UpdateSubresource(constantBuffer, 0, nullptr, &cb2, 0, 0);
        
        context->DrawInstanced(4, 1, 0, 0);
    }

    swapChain->Present(1, 0);
}

//**************************
//*  IN    :なし
//*  OUT   :void
//*  ABOUT :Direct3Dのリソースを解放する。
//**************************
void D3DRenderer::Cleanup() {
    ClearOverlay();
    if (blendState) blendState->Release();
    if (samplerState) samplerState->Release();
    if (imageSRV) imageSRV->Release();
    if (constantBuffer) constantBuffer->Release();
    if (instanceBuffer) instanceBuffer->Release();
    if (quadVB) quadVB->Release();
    if (inputLayout) inputLayout->Release();
    if (quadPS) quadPS->Release();
    if (quadVS) quadVS->Release();
    if (rtv) rtv->Release();
    if (swapChain) swapChain->Release();
    if (context) context->Release();
    if (device) device->Release();
}

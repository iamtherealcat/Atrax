#pragma once
#include <d3d11.h>
#include <dcomp.h>
#include <dxgi1_3.h>
#include <wrl/client.h>
#include <filesystem>
#include <vector>

namespace studio::dx11 {
struct Render {
    Microsoft::WRL::ComPtr<ID3D11Device> device;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> context;
    Microsoft::WRL::ComPtr<IDXGISwapChain> swap;
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> target;
    Microsoft::WRL::ComPtr<ID3D11Texture2D> staging;
    std::vector<BYTE> pixels;
    Microsoft::WRL::ComPtr<IDCompositionDevice> compositor;
    Microsoft::WRL::ComPtr<IDCompositionTarget> surface;
    Microsoft::WRL::ComPtr<IDCompositionVisual> visual;
    HANDLE ready=nullptr;
    ~Render(){if(ready)CloseHandle(ready);}
    bool Init(HWND window,bool interactive);
    bool Compose(HWND window);
    bool Wait()const;
    bool Present();
    bool Resize(UINT width=0,UINT height=0);
    void Draw();
    bool Read(UINT x,UINT y,UINT width,UINT height);
    bool Capture(UINT x,UINT y,UINT width,UINT height,const std::filesystem::path& png={});
};
}

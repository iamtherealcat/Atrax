#include "render.hpp"
#include <wincodec.h>
#include <cstring>
#include "imgui.h"
#include "imgui_impl_dx11.h"

namespace studio::dx11 {
using Microsoft::WRL::ComPtr;
// Keep the interactive path on the GPU. Only the offline capture path maps pixels.
bool Render::Compose(HWND window){
    ComPtr<IDXGIDevice> graphics;
    ComPtr<IDXGIAdapter> adapter;
    ComPtr<IDXGIFactory2> factory;
    ComPtr<IDXGISwapChain1> chain;
    ComPtr<IDXGISwapChain2> pacing;
    RECT rect{};
    if(!GetClientRect(window,&rect))return false;
    DXGI_SWAP_CHAIN_DESC1 desc{};
    desc.Width=rect.right;desc.Height=rect.bottom;
    desc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.SampleDesc.Count=1;
    desc.BufferCount=2;
    desc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.SwapEffect=DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
    desc.AlphaMode=DXGI_ALPHA_MODE_PREMULTIPLIED;
    desc.Flags=DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT;
    if(FAILED(device.As(&graphics))||FAILED(graphics->GetAdapter(&adapter))||
       FAILED(adapter->GetParent(IID_PPV_ARGS(&factory)))||
       FAILED(factory->CreateSwapChainForComposition(device.Get(),&desc,nullptr,&chain))||
       FAILED(chain.As(&pacing))||FAILED(pacing->SetMaximumFrameLatency(1))||
       FAILED(DCompositionCreateDevice(graphics.Get(),IID_PPV_ARGS(&compositor)))||
       FAILED(compositor->CreateTargetForHwnd(window,TRUE,&surface))||
       FAILED(compositor->CreateVisual(&visual))||
       FAILED(visual->SetContent(chain.Get()))||FAILED(surface->SetRoot(visual.Get()))||
       FAILED(compositor->Commit())||FAILED(chain.As(&swap)))return false;
    ready=pacing->GetFrameLatencyWaitableObject();
    return ready!=nullptr;
}
bool Render::Wait()const{
    return !ready || WaitForSingleObject(ready,1000)!=WAIT_FAILED;
}
bool Render::Present(){
    return SUCCEEDED(swap->Present(1,0));
}
bool Render::Init(HWND window,bool interactive) {
    auto makeDevice=[&](D3D_DRIVER_TYPE type){
        return D3D11CreateDevice(nullptr,type,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,nullptr,0,
            D3D11_SDK_VERSION,device.ReleaseAndGetAddressOf(),nullptr,context.ReleaseAndGetAddressOf());
    };
    if(FAILED(makeDevice(D3D_DRIVER_TYPE_HARDWARE))&&FAILED(makeDevice(D3D_DRIVER_TYPE_WARP)))return false;
    if(interactive){
        if(Compose(window))return Resize();
        visual.Reset();surface.Reset();compositor.Reset();swap.Reset();
        SetWindowLongPtrW(window,GWL_EXSTYLE,GetWindowLongPtrW(window,GWL_EXSTYLE)&~WS_EX_NOREDIRECTIONBITMAP);
        RECT r{};GetClientRect(window,&r);
        HRGN clip=CreateRoundRectRgn(0,0,r.right+1,r.bottom+1,40,40);
        if(clip&&!SetWindowRgn(window,clip,FALSE))DeleteObject(clip);
    }
    DXGI_SWAP_CHAIN_DESC desc{};
    desc.BufferCount=2;
    desc.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.OutputWindow=window;
    desc.SampleDesc.Count=1;
    desc.Windowed=TRUE;
    desc.SwapEffect=DXGI_SWAP_EFFECT_DISCARD;
    ComPtr<IDXGIDevice> graphics;
    ComPtr<IDXGIAdapter> adapter;
    ComPtr<IDXGIFactory> factory;
    if(FAILED(device.As(&graphics))||FAILED(graphics->GetAdapter(&adapter))||
       FAILED(adapter->GetParent(IID_PPV_ARGS(&factory)))||
       FAILED(factory->CreateSwapChain(device.Get(),&desc,&swap)))return false;
    ComPtr<IDXGIDevice1> pacing;
    if(SUCCEEDED(graphics.As(&pacing)))pacing->SetMaximumFrameLatency(1);
    return Resize();
}
bool Render::Resize(UINT width,UINT height) {
    target.Reset();
    staging.Reset();
    context->OMSetRenderTargets(0,nullptr,nullptr);
    if(width && height && FAILED(swap->ResizeBuffers(0,width,height,DXGI_FORMAT_UNKNOWN,ready?DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT:0))) return false;
    ComPtr<ID3D11Texture2D> buffer;
    return SUCCEEDED(swap->GetBuffer(0,IID_PPV_ARGS(&buffer))) &&
           SUCCEEDED(device->CreateRenderTargetView(buffer.Get(),nullptr,&target));
}
void Render::Draw() {
    constexpr float clear[]={0,0,0,0};
    context->OMSetRenderTargets(1,target.GetAddressOf(),nullptr);
    context->ClearRenderTargetView(target.Get(),clear);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
}
bool Render::Read(UINT x,UINT y,UINT width,UINT height) {
    ComPtr<ID3D11Texture2D> buffer;
    if(FAILED(swap->GetBuffer(0,IID_PPV_ARGS(&buffer)))) return false;
    D3D11_TEXTURE2D_DESC desc{};
    buffer->GetDesc(&desc);
    if(x+width>desc.Width || y+height>desc.Height) return false;
    if(!staging) {
        desc.Usage=D3D11_USAGE_STAGING;
        desc.BindFlags=0;
        desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        desc.MiscFlags=0;
        if(FAILED(device->CreateTexture2D(&desc,nullptr,&staging))) return false;
    }
    context->CopyResource(staging.Get(),buffer.Get());
    D3D11_MAPPED_SUBRESOURCE mapped{};
    if(FAILED(context->Map(staging.Get(),0,D3D11_MAP_READ,0,&mapped))) return false;
    const UINT stride=width*4;
    pixels.resize(stride*height);
    for(UINT j=0;j<height;++j) {
        const auto* src=static_cast<BYTE*>(mapped.pData)+(y+j)*mapped.RowPitch+4*x;
        std::memcpy(pixels.data()+j*stride,src,stride);
    }
    context->Unmap(staging.Get(),0);
    return true;
}
bool Render::Capture(UINT x,UINT y,UINT width,UINT height,const std::filesystem::path& png) {
    if(!Read(x,y,width,height))return false;
    const UINT stride=width*4;
    if(png.empty()) {
        DWORD written=0;
        const HANDLE pipe=GetStdHandle(STD_OUTPUT_HANDLE);
        return GetFileType(pipe)==FILE_TYPE_PIPE &&
            WriteFile(pipe,pixels.data(),static_cast<DWORD>(pixels.size()),&written,nullptr) && written==pixels.size();
    }
    ComPtr<IWICImagingFactory> factory;
    ComPtr<IWICStream> stream;
    ComPtr<IWICBitmapEncoder> encoder;
    ComPtr<IWICBitmapFrameEncode> frame;
    for(size_t i=0;i<pixels.size();i+=4) std::swap(pixels[i],pixels[i+2]);
    WICPixelFormatGUID format=GUID_WICPixelFormat32bppBGRA;
    return SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory))) &&
        SUCCEEDED(factory->CreateStream(&stream)) &&
        SUCCEEDED(stream->InitializeFromFilename(png.c_str(),GENERIC_WRITE)) &&
        SUCCEEDED(factory->CreateEncoder(GUID_ContainerFormatPng,nullptr,&encoder)) &&
        SUCCEEDED(encoder->Initialize(stream.Get(),WICBitmapEncoderNoCache)) &&
        SUCCEEDED(encoder->CreateNewFrame(&frame,nullptr)) && SUCCEEDED(frame->Initialize(nullptr)) &&
        SUCCEEDED(frame->SetSize(width,height)) && SUCCEEDED(frame->SetPixelFormat(&format)) &&
        IsEqualGUID(format,GUID_WICPixelFormat32bppBGRA) &&
        SUCCEEDED(frame->WritePixels(height,stride,static_cast<UINT>(pixels.size()),pixels.data())) &&
        SUCCEEDED(frame->Commit()) && SUCCEEDED(encoder->Commit());
}
}

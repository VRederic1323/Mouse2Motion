#pragma once
#include <d3d11.h>
#include <dxgi1_4.h>
#include <d3d12.h>
#include <wrl/client.h>
#pragma comment(lib,"d3d11.lib")
// Borrow the compositor's immutable view. Never submit the engine's D3D12 render target.
namespace spatial {
class SlateView {
    Microsoft::WRL::ComPtr<ID3D11Device> device;
    bool initialize(const UEVR_RendererData* data){
        if(!data || !data->swapchain)return false;
        auto swap=static_cast<IDXGISwapChain*>(data->swapchain);
        if(data->renderer_type==UEVR_RENDERER_D3D11)
            return SUCCEEDED(swap->GetDevice(IID_PPV_ARGS(device.GetAddressOf())));
        if(data->renderer_type!=UEVR_RENDERER_D3D12)return false;
        Microsoft::WRL::ComPtr<ID3D12Device> engine;
        if(FAILED(swap->GetDevice(IID_PPV_ARGS(engine.GetAddressOf()))))return false;
        Microsoft::WRL::ComPtr<IDXGIFactory4> factory;
        Microsoft::WRL::ComPtr<IDXGIAdapter> adapter;
        if(FAILED(swap->GetParent(IID_PPV_ARGS(factory.GetAddressOf()))) ||
           FAILED(factory->EnumAdapterByLuid(engine->GetAdapterLuid(),IID_PPV_ARGS(adapter.GetAddressOf()))))return false;
        return SUCCEEDED(D3D11CreateDevice(adapter.Get(),D3D_DRIVER_TYPE_UNKNOWN,nullptr,0,nullptr,0,
            D3D11_SDK_VERSION,device.GetAddressOf(),nullptr,nullptr));
    }
public:
    int submit(vr::IVROverlay* api,vr::VROverlayHandle_t src,vr::VROverlayHandle_t dst){
        auto p=uevr::API::get()->param();
        if(!p->openvr->get_vr_overlay_view)return -1;
        auto view=reinterpret_cast<vr::IVROverlayView*>(p->openvr->get_vr_overlay_view());
        if(!view)return -5;
        if(!view->IsViewingPermitted(src))return -2;
        if(!device && !initialize(p->renderer))return -3;
        vr::VRNativeDevice_t native{device.Get(),vr::DeviceType_DirectX11};
        vr::VROverlayView_t frame{};
        auto result=view->AcquireOverlayView(src,&native,&frame,sizeof frame);
        int status=int(result);
        if(!status){
            auto& b=frame.textureBounds;
            status=frame.overlayHandle!=src?-6:!frame.texture.handle?-7:frame.texture.eType!=vr::TextureType_DirectX?-8:
                b.uMin==0 && b.vMin==0 && b.uMax==1 && b.vMax==1 ?
                int(api->SetOverlayTexture(dst,&frame.texture)):-4;
        }
        const auto release=view->ReleaseOverlayView(&frame);
        return status?status:int(release);
    }
};
}

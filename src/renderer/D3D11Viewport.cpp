#include "D3D11Viewport.h"

#include <QExposeEvent>
#include <QResizeEvent>
#include <QDebug>
#include <algorithm>

D3D11Viewport::D3D11Viewport(QWindow* parent) : QWindow(parent)
{
    setSurfaceType(QWindow::Direct3DSurface);
    timer_.setInterval(16);
    connect(&timer_, &QTimer::timeout, this, &D3D11Viewport::render);
}

D3D11Viewport::~D3D11Viewport()
{
    if (context_) context_->ClearState();
}

bool D3D11Viewport::initialize()
{
    if (initialized_) return true;

    DXGI_SWAP_CHAIN_DESC desc{};
    desc.BufferCount = 2;
    desc.BufferDesc.Width = std::max(1, int(width() * devicePixelRatio()));
    desc.BufferDesc.Height = std::max(1, int(height() * devicePixelRatio()));
    desc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.OutputWindow = reinterpret_cast<HWND>(winId());
    desc.SampleDesc.Count = 1;
    desc.Windowed = TRUE;
    desc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    UINT flags = 0;
#ifdef _DEBUG
    flags |= D3D11_CREATE_DEVICE_DEBUG;
#endif
    D3D_FEATURE_LEVEL levels[] = {
        D3D_FEATURE_LEVEL_11_1,
        D3D_FEATURE_LEVEL_11_0
    };
    D3D_FEATURE_LEVEL obtained{};

    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags,
        levels, ARRAYSIZE(levels), D3D11_SDK_VERSION,
        &desc, swapChain_.GetAddressOf(), device_.GetAddressOf(),
        &obtained, context_.GetAddressOf());

    if (hr == E_INVALIDARG) {
        hr = D3D11CreateDeviceAndSwapChain(
            nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags,
            levels + 1, 1, D3D11_SDK_VERSION,
            &desc, swapChain_.GetAddressOf(), device_.GetAddressOf(),
            &obtained, context_.GetAddressOf());
    }

    if (FAILED(hr)) {
        qCritical() << "Direct3D 11 initialization failed:" << Qt::hex << hr;
        return false;
    }

    initialized_ = createRenderTarget();
    return initialized_;
}

bool D3D11Viewport::createRenderTarget()
{
    Microsoft::WRL::ComPtr<ID3D11Texture2D> backBuffer;
    HRESULT hr = swapChain_->GetBuffer(0, IID_PPV_ARGS(backBuffer.GetAddressOf()));
    if (FAILED(hr)) return false;

    hr = device_->CreateRenderTargetView(
        backBuffer.Get(), nullptr, renderTarget_.GetAddressOf());
    return SUCCEEDED(hr);
}

void D3D11Viewport::releaseRenderTarget()
{
    renderTarget_.Reset();
}

void D3D11Viewport::resizeSwapChain()
{
    if (!initialized_ || !swapChain_) return;

    context_->OMSetRenderTargets(0, nullptr, nullptr);
    releaseRenderTarget();

    const UINT w = std::max(1, UINT(width() * devicePixelRatio()));
    const UINT h = std::max(1, UINT(height() * devicePixelRatio()));
    HRESULT hr = swapChain_->ResizeBuffers(0, w, h, DXGI_FORMAT_UNKNOWN, 0);
    if (SUCCEEDED(hr)) createRenderTarget();
}

void D3D11Viewport::render()
{
    if (!isExposed()) return;
    if (!initialized_ && !initialize()) return;
    if (!renderTarget_) return;

    const float clearColor[4] = { 0.105f, 0.125f, 0.155f, 1.0f };
    context_->OMSetRenderTargets(1, renderTarget_.GetAddressOf(), nullptr);
    context_->ClearRenderTargetView(renderTarget_.Get(), clearColor);

    swapChain_->Present(1, 0);
}

void D3D11Viewport::exposeEvent(QExposeEvent*)
{
    if (isExposed()) {
        if (!timer_.isActive()) timer_.start();
        render();
    } else {
        timer_.stop();
    }
}

void D3D11Viewport::resizeEvent(QResizeEvent*)
{
    resizeSwapChain();
    render();
}

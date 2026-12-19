#pragma once

#include <QWindow>
#include <QTimer>
#include <d3d11.h>
#include <wrl/client.h>

class D3D11Viewport final : public QWindow
{
    Q_OBJECT
public:
    explicit D3D11Viewport(QWindow* parent = nullptr);
    ~D3D11Viewport() override;

protected:
    void exposeEvent(QExposeEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private slots:
    void render();

private:
    bool initialize();
    bool createRenderTarget();
    void releaseRenderTarget();
    void resizeSwapChain();

    using ComPtr = Microsoft::WRL::ComPtr<IUnknown>;
    Microsoft::WRL::ComPtr<ID3D11Device> device_;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> context_;
    Microsoft::WRL::ComPtr<IDXGISwapChain> swapChain_;
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> renderTarget_;
    QTimer timer_;
    bool initialized_ = false;
};

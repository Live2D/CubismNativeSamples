/**
 * Copyright(c) Live2D Inc. All rights reserved.
 *
 * Use of this source code is governed by the Live2D Open Software license
 * that can be found at https://www.live2d.com/eula/live2d-open-software-license-agreement_en.html.
 */

#include "LAppPal.hpp"

#include "CubismDirectXRenderer.hpp"
#include "CubismDirectXView.hpp"
#include "CubismTextureManager.hpp"
#include "Rendering/D3D9/CubismRenderer_D3D9.hpp"
#include "Rendering/D3D9/CubismDeviceInfo_D3D9.hpp"

namespace {
    CubismDirectXRenderer* _instance = nullptr;
}

CubismDirectXRenderer* CubismDirectXRenderer::GetInstance()
{
    if (!_instance)
    {
        _instance = new CubismDirectXRenderer();
    }

    return  _instance;
}

CubismDirectXRenderer::CubismDirectXRenderer()
    : _isEnd(false)
    , _textureManager(nullptr)
    , _windowHandle(nullptr)
    , _direct3D(nullptr)
    , _device(nullptr)
    , _deviceLostStep(LostStep::LostStep_None)
    , _lostCounter(0)
    , _isFullScreen(false)
    , _model(nullptr)
{
    _textureManager = new CubismTextureManager();
}

CubismDirectXRenderer::~CubismDirectXRenderer()
{
    Release();
}

void CubismDirectXRenderer::Release()
{
    delete _textureManager;
    _textureManager = nullptr;

    if (_device)
    {
        Csm::Rendering::CubismDeviceInfo_D3D9::ReleaseDeviceInfo(_device);
        _device->Release();
        _device = nullptr;
    }

    //ウィンドウの削除
    UnregisterClass(ClassName, _windowClass.hInstance);
}

void CubismDirectXRenderer::RestoreDeviceLost(LPDIRECT3DDEVICE9 device, csmUint32 width, csmUint32 height)
{
    _model->ReloadRenderer(width, height);
}

void CubismDirectXRenderer::OnDeviceLost(LPDIRECT3DDEVICE9 device)
{
    _model->OnDeviceLost();
    Rendering::CubismDeviceInfo_D3D9::OnDeviceLost(device);
}

void CubismDirectXRenderer::ReleaseInstance()
{
    if (_instance)
    {
        delete _instance;
    }

    _instance = nullptr;
}

void CubismDirectXRenderer::GetWindowRect(RECT& rect)
{
    GetClientRect(_instance->_windowHandle, &rect);
}

void CubismDirectXRenderer::GetClientSize(int& rWidth, int& rHeight)
{
    RECT clientRect;
    GetClientRect(_instance->_windowHandle, &clientRect);

    rWidth = (clientRect.right - clientRect.left);
    rHeight = (clientRect.bottom - clientRect.top);
}

void CubismDirectXRenderer::RecreateDevice()
{
    // Viewロスト処理
    CubismDirectXView::GetInstance()->OnDeviceLost();
    // デバイスロスト処理(各モデルレンダラーの破棄)
    OnDeviceLost(_device);
    // テクスチャ全開放
    _textureManager->ReleaseTextures();

    // ロスト時の処理に加えてさらにデバイスも再作成のため破棄
    if (_device)
    {
        Csm::Rendering::CubismDeviceInfo_D3D9::ReleaseDeviceInfo(_device);
        _device->Release();
        _device = NULL;
    }

    // デバイス再作成の方へ行く
    // LostStep_Lostだったとしても上書き
    _deviceLostStep = LostStep::LostStep_ReCreate;
    _lostCounter = 0;
}

void CubismDirectXRenderer::ResizeDevice(CubismUserModel* userModel)
{
    // ロスト中や再作成中で Device がない場合は何もしない
    if (_device == NULL)
    {
        _deviceLostStep = LostStep::LostStep_None;
        return;
    }

    int nowWidth, nowHeight;
    GetClientSize(nowWidth, nowHeight);

    // 最小化中などサイズ 0 は次フレームに持ち越す
    if (nowWidth == 0 || nowHeight == 0)
    {
        return;
    }

    CubismUserModelExtend* modelExtend = static_cast<CubismUserModelExtend*>(userModel);

    // Reset 前に D3DPOOL_DEFAULT のリソースを解放する（Cubism シェーダーと Renderer 本体は温存する）
    // Viewのスプライト・D3DX Effect・オフスクリーンRT解放
    CubismDirectXView::GetInstance()->OnDeviceLost();
    // モデルのRenderer内部RT解放
    if (modelExtend)
    {
        Rendering::CubismRenderer_D3D9* renderer = modelExtend->GetRenderer<Rendering::CubismRenderer_D3D9>();
        if (renderer)
        {
            renderer->OnBeforeDeviceReset();
        }
        modelExtend->GetRenderBuffer().DestroyRenderTarget();
    }
    // テクスチャ全開放
    _textureManager->ReleaseTextures();
    // Frameworkが管理するオフスクリーンRTの解放とEffectのロスト処理
    Csm::Rendering::CubismDeviceInfo_D3D9::OnBeforeDeviceReset(_device);

    // 新しいクライアントサイズでResetする
    _presentParameters.BackBufferWidth = static_cast<UINT>(nowWidth);
    _presentParameters.BackBufferHeight = static_cast<UINT>(nowHeight);
    HRESULT hr = _device->Reset(&_presentParameters);
    if (FAILED(hr))
    {
        LAppPal::PrintLogLn("Fail Direct3D Reset on resize 0x%x - falling back to RecreateDevice", hr);
        // Resetに失敗した場合はデバイスを再生成する
        RecreateDevice();
        return;
    }

    // Effectの内部リソースを再取得する
    Csm::Rendering::CubismDeviceInfo_D3D9::OnAfterDeviceReset(_device);

    // Viewのサイズ反映（Initializeは内部でInitializeSpriteを呼び、渡したサイズでスプライトを再生成する）
    CubismDirectXView::GetInstance()->Initialize(nowWidth, nowHeight);

    // モデルへ新サイズを反映し、テクスチャを再ロードして再Bindする
    if (modelExtend)
    {
        modelExtend->SetRenderTargetSize(
            static_cast<csmUint32>(nowWidth),
            static_cast<csmUint32>(nowHeight));

        if (modelExtend->GetModel() != NULL)
        {
            modelExtend->SetupTextures();
        }
    }

    _deviceLostStep = LostStep::LostStep_None;
}

void CubismDirectXRenderer::StartFrame() const
{
    /*
    アプリのフレーム先頭処理 他の描画物がある体での各種設定、
    レンダーターゲットクリアなど
    */

    // デバイス未設定
    if (!_device)
    {
        return;
    }

    //バックバッファのクリア
    _device->Clear(0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, D3DCOLOR_XRGB(0, 0, 0), 1.0f, 0);

    //シーンの開始
    if (SUCCEEDED(_device->BeginScene()))
    {
        // アルファ・ブレンディングを行う
        _device->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
        // α、1-α
        _device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        _device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
        // 消す面を指定
        _device->SetRenderState(D3DRS_CULLMODE, D3DCULL_CW);
    }
}

void CubismDirectXRenderer::EndFrame()
{
    if (_device)
    {
        //シーンの終了
        _device->EndScene();
        //バックバッファを表画面に反映させる
        HRESULT result = _device->Present(NULL, NULL, NULL, NULL);

        if (result == D3DERR_DEVICELOST)
        {// ロスト中
            // LostStep_Resize で Reset 前のクリーンアップを行う前に
            // Present がデバイスロストを返した場合も D3DPOOL_DEFAULT を解放する必要があるため
            // LostStep_Resize 状態もクリーンアップ対象に含める
            if (_deviceLostStep == LostStep::LostStep_None
                || _deviceLostStep == LostStep::LostStep_Resize)
            {
                // Viewロスト処理
                CubismDirectXView::GetInstance()->OnDeviceLost();
                // デバイスロスト処理(各モデルレンダラーの破棄)
                OnDeviceLost(_device);
                // テクスチャ全開放
                _textureManager->ReleaseTextures();

                _lostCounter = 0;
            }
            _deviceLostStep = LostStep::LostStep_Lost;
        }

        if (_deviceLostStep == LostStep::LostStep_Lost)
        {
            result = _device->TestCooperativeLevel();
            if (result == D3DERR_DEVICENOTRESET)
            {
                D3DPRESENT_PARAMETERS* presentParam = NULL;
                if (_instance->_isFullScreen && _lostCounter == 0)
                {
                    presentParam = &_presentParametersFull;
                }
                else
                {
                    // 今の大きさに合わせます
                    int nowWidth, nowHeight;
                    GetClientSize(nowWidth, nowHeight);
                    _presentParameters.BackBufferWidth = nowWidth;
                    _presentParameters.BackBufferHeight = nowHeight;
                    if (nowWidth == 0 || nowHeight == 0)
                    {// サイズゼロは無理なので、初期値で
                        _presentParameters.BackBufferWidth = LAppDefine::RenderTargetWidth;
                        _presentParameters.BackBufferHeight = LAppDefine::RenderTargetHeight;
                    }

                    presentParam = &_presentParameters;
                }
                result = _device->Reset(presentParam);
                _lostCounter++;

                if (SUCCEEDED(result))
                {
                    // View とスプライトとレンダラーを Reset に使った実サイズで再初期化する
                    CubismDirectXView::GetInstance()->Initialize(presentParam->BackBufferWidth, presentParam->BackBufferHeight);
                    // レンダラー再生
                    RestoreDeviceLost(_device, presentParam->BackBufferWidth, presentParam->BackBufferHeight);

                    _deviceLostStep = LostStep::LostStep_None;
                }
            }
        }
    }
    else
    {
        if (_deviceLostStep == LostStep::LostStep_ReCreate)
        {
            D3DPRESENT_PARAMETERS *presentParam = NULL;

            int nowWidth, nowHeight;
            if (_instance->_isFullScreen && _lostCounter == 0)
            {
                nowWidth = _presentParametersFull.BackBufferWidth;
                nowHeight = _presentParametersFull.BackBufferHeight;

                presentParam = &_presentParametersFull;
            }
            else
            {
                // 今の大きさに合わせます
                GetClientSize(nowWidth, nowHeight);
                _presentParameters.BackBufferWidth = nowWidth;
                _presentParameters.BackBufferHeight = nowHeight;
                if (nowWidth == 0 || nowHeight == 0)
                {// サイズゼロは無理なので、初期値で
                    _presentParameters.BackBufferWidth = LAppDefine::RenderTargetWidth;
                    _presentParameters.BackBufferHeight = LAppDefine::RenderTargetHeight;
                }

                presentParam = &_presentParameters;
            }
            _lostCounter++;

            // デバイス設定
            if (nowWidth == 0 || nowHeight == 0)// サイズが0の際は最小化されていると思われる CreateDeviceは成功しない
            {
                // NOP サイズが戻ったら再チャレンジ
            }
            else if (FAILED(_direct3D->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, _windowHandle,
                D3DCREATE_HARDWARE_VERTEXPROCESSING, presentParam,
                &_device)))
            {
                LAppPal::PrintLogLn("Fail Direct3D Create Device");
                _device = NULL;
            }
            else
            {
                // デバイスが変わったことを通知
                Live2D::Cubism::Framework::Rendering::CubismRenderer_D3D9::SetConstantSettings(1, _device);

                // 描画のパラメータをウィンドウサイズに合わせて新設定
                CubismDirectXView::GetInstance()->Initialize(nowWidth, nowHeight);

                // レンダラー再生
                RestoreDeviceLost(_device, nowWidth, nowHeight);

                _deviceLostStep = LostStep::LostStep_None;
            }
        }
    }
}

bool CubismDirectXRenderer::CheckFullScreen(D3DFORMAT format, UINT width, UINT height)
{
    UINT nearest = UINT_MAX;
    UINT minWidh = 0, minHeight = 0;

    // ディスプレイモード数
    D3DDISPLAYMODE d3dspMode;
    int modeNum = _direct3D->GetAdapterModeCount(D3DADAPTER_DEFAULT, format);
    for (int i = 0; i < modeNum; i++)
    {
        if (FAILED(_direct3D->EnumAdapterModes(D3DADAPTER_DEFAULT, format, i, &d3dspMode)))
        {
            continue;
        }

        // 指定サイズに一番近いもの
        INT nearW = d3dspMode.Width - width;
        INT nearH = d3dspMode.Height - height;
        UINT sum = abs(nearW) + abs(nearH);
        if (nearest > sum) // 差分が小さい
        {
            nearest = sum;
            minWidh = d3dspMode.Width;
            minHeight = d3dspMode.Height;
        }
    }

    if (nearest != UINT_MAX)
    {// 調査成功
        _presentParametersFull.BackBufferWidth = minWidh;
        _presentParametersFull.BackBufferHeight = minHeight;
    }

    // 見つかっていたらtrueを返す
    return nearest != UINT_MAX;
}

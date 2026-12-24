/**
 * Copyright(c) Live2D Inc. All rights reserved.
 *
 * Use of this source code is governed by the Live2D Open Software license
 * that can be found at https://www.live2d.com/eula/live2d-open-software-license-agreement_en.html.
 */

#pragma once

#include <wrl/client.h>
#include <tchar.h>

#include "CubismTextureManager.hpp"
#include "CubismUserModelExtend.hpp"
#include "Model/CubismUserModel.hpp"

using namespace Csm;

class CubismDirectXView;

    /**
    * @brief   DirectXやWINAPIのレンダリング関連をまとめている
    */
class CubismDirectXRenderer
{
public:
    /**
    * @brief   クラスのインスタンス（シングルトン）を返す。<br>
    *           インスタンスが生成されていない場合は内部でインスタンを生成する。
    *
    * @return  クラスのインスタンス
    */
    static CubismDirectXRenderer* GetInstance();

    /**
    * @brief   ウィンドウクライアント領域取得
    */
    void GetWindowRect(RECT& rect);

    /**
    * @brief   ウィンドウクライアント領域の幅、高さ取得
    */
    void GetClientSize(int& rWidth, int& rHeight);

    /**
    * @brief   コンストラクタ
    */
    CubismDirectXRenderer();

    /**
    * @brief   クラスのインスタンス（シングルトン）を解放する
    *
    */
    void ReleaseInstance();

    /**
    * @brief   デバイス再作成 フルスクリーン切替や Reset 失敗のフォールバック用
    *           ロスト対応の+α処理を行う
    */
    void RecreateDevice();

    /**
    * @brief   ウィンドウサイズ変更時に Device を維持したまま BackBuffer サイズを更新する。
    *
    * Reset() ベースで処理するため Cubism シェーダーは再生成されない。
    * Reset に失敗した場合は RecreateDevice() にフォールバックする。
    *
    * @param[in]   userModel   モデルのインスタンス（テクスチャ再 Bind に使用）
    */
    void ResizeDevice(Csm::CubismUserModel* userModel);

    /**
    * @brief   フレーム最初の行動
    */
    void StartFrame() const;

    /**
    * @brief   フレーム最後の行動
    */
    void EndFrame();

    /**
    * @brief   デバイスロスト対処中かどうか
    *
    * LostStep_Resize は Device が有効なまま Reset() を待っている状態のため
    * 描画スキップ対象には含めない。
    */
    bool IsLostStep() const { return _deviceLostStep != LostStep_None && _deviceLostStep != LostStep_Resize; }

    /**
    * @brief   フルスクリーン解像度調査
    */
    bool CheckFullScreen(D3DFORMAT format, UINT width, UINT height);

    const LPCTSTR ClassName = _T("Cubism DirectX9 Sample");
    const csmInt32 BackBufferNum = 1; // バックバッファ枚数

    enum LostStep
    {
        LostStep_None,      ///< 平常
        LostStep_Lost,      ///< ロスト中
        LostStep_ReCreate,  ///< Deviceごと再作成
        LostStep_Resize,    ///< ウィンドウサイズ変更（Reset で対応しシェーダーを維持する）
    };

    bool _isEnd;                                 ///< APP終了を通達する

    WNDCLASSEX _windowClass; ///< ウィンドウクラス

    HWND                    _windowHandle;  ///< ウィンドウハンドル
    LPDIRECT3D9             _direct3D;      ///< D3D
    LPDIRECT3DDEVICE9           _device;        ///< D3Dデバイス
    LostStep                _deviceLostStep;///< デバイス解放中
    int                     _lostCounter;   ///< デバイスロスト処理で再試行した回数
    bool                    _isFullScreen;  ///< フルスクリーン中か
    D3DPRESENT_PARAMETERS    _presentParameters; ///< プレゼントパラメータ
    D3DPRESENT_PARAMETERS   _presentParametersFull;     ///< プレゼントパラメータ フルスクリーン

    CubismTextureManager* _textureManager;         ///< テクスチャマネージャー

    CubismUserModelExtend* _model; ///< モデルデータ

private:
    /**
    * @brief   デストラクタ
    */
    ~CubismDirectXRenderer();

    /**
     * @brief   解放処理
     */
    void Release();

    /**
    * @brief   デバイスロスト復帰時の対応
    *
    * @param[in]   width       ウインドウの幅
    * @param[in]   height      ウインドウの高さ
    */
    void RestoreDeviceLost(LPDIRECT3DDEVICE9 device, Csm::csmUint32 width, Csm::csmUint32 height);

    /**
    * @brief   デバイスロスト時の対応
    *
    * @param[in]   device      使用デバイス
    */
    void OnDeviceLost(LPDIRECT3DDEVICE9 device);
};

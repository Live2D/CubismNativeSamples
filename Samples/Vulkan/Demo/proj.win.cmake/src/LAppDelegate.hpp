/**
 * Copyright(c) Live2D Inc. All rights reserved.
 *
 * Use of this source code is governed by the Live2D Open Software license
 * that can be found at https://www.live2d.com/eula/live2d-open-software-license-agreement_en.html.
 */

#pragma once

#include "LAppAllocator_Common.hpp"
#include "VulkanManager.hpp"

class LAppView;
class LAppTextureManager;

/**
* @brief   アプリケーションクラス。
*   Cubism SDK の管理を行う。
*/
class LAppDelegate
{
public:
    /**
    * @brief   クラスのインスタンス（シングルトン）を返す。<br>
    *           インスタンスが生成されていない場合は内部でインスタンを生成する。
    *
    * @return  クラスのインスタンス
    */
    static LAppDelegate* GetInstance();

    /**
    * @brief   クラスのインスタンス（シングルトン）を解放する。
    *
    */
    static void ReleaseInstance();

    /**
    * @brief   APPに必要なものを初期化する。
    */
    bool Initialize();

    /**
    * @brief   解放する。
    */
    void Release();


    bool RecreateSwapchain();

    /**
    * @brief   実行処理。
    */
    void Run();

    /**
    * @brief   Vulkan用 glfwSetMouseButtonCallback用関数。
    * @param[in]       window            コールバックを呼んだWindow情報
    * @param[in]       button            ボタン種類
    * @param[in]       action            実行結果
    * @param[in]       modify
    */
    void OnMouseCallBack(GLFWwindow* window, int button, int action, int modify);

    /**
    * @brief   OpenGL用 glfwSetCursorPosCallback用関数。
    *
    * @param[in]       window            コールバックを呼んだWindow情報
    * @param[in]       x                 x座標
    * @param[in]       y                 x座標
    */
    void OnMouseCallBack(GLFWwindow* window, double x, double y);

    /**
    * @brief シェーダーを登録する。
    */
    //uint32_t CreateShader();

    /**
    * @brief   Window情報を取得する。
    */
    GLFWwindow* GetWindow();

    /**
    * @brief   View情報を取得する。
    */
    LAppView* GetView() { return _view; }

    /**
    * @brief   アプリケーションを終了するかどうか。
    */
    bool GetIsEnd() { return _isEnd; }

    /**
    * @brief   アプリケーションを終了する。
    */
    void AppEnd() { _isEnd = true; }

    LAppTextureManager* GetTextureManager() { return _textureManager; }
    VulkanManager* GetVulkanManager();

    /**
     * @brief ウィンドウの幅を取得する
     */
    int GetWindowWidth() { return _windowWidth; }

    /**
     * @brief ウィンドウの高さを取得する
     */
    int GetWindowHeight() { return _windowHeight; }

    /**
     * @brief フレームバッファの幅を取得する
     */
    int GetFramebufferWidth() { return _framebufferWidth; }

    /**
     * @brief フレームバッファの高さを取得する
     */
    int GetFramebufferHeight() { return _framebufferHeight; }

private:
    /**
    * @brief   コンストラクタ
    */
    LAppDelegate();

    /**
    * @brief   デストラクタ
    */
    ~LAppDelegate();

    /**
    * @brief   Cubism SDK の初期化
    */
    void InitializeCubism();

    GLFWwindow* window;
    LAppAllocator_Common _cubismAllocator; ///< Cubism SDK Allocator
    Csm::CubismFramework::Option _cubismOption; ///< Cubism SDK Option
    LAppView* _view; ///< View情報
    bool _captured; ///< クリックしているか
    float _mouseX; ///< マウスX座標
    float _mouseY; ///< マウスY座標
    bool _isEnd; ///< APP終了しているか
    LAppTextureManager* _textureManager; ///< テクスチャマネージャー

    int _windowWidth; ///< Initialize関数で設定したウィンドウ幅
    int _windowHeight; ///< Initialize関数で設定したウィンドウ高さ

    int _framebufferWidth;  ///< Initialize関数で設定したフレームバッファ幅
    int _framebufferHeight; ///< Initialize関数で設定したフレームバッファ高さ
};

class EventHandler
{
public:
    /**
    * @brief   glfwSetMouseButtonCallback用コールバック関数。
    */
    static void OnMouseCallBack(GLFWwindow* window, int button, int action, int modify)
    {
        LAppDelegate::GetInstance()->OnMouseCallBack(window, button, action, modify);
    }

    /**
    * @brief   glfwSetCursorPosCallback用コールバック関数。
    */
    static void OnMouseCallBack(GLFWwindow* window, double x, double y)
    {
        LAppDelegate::GetInstance()->OnMouseCallBack(window, x, y);
    }

    /**
    * @brief   glfwSetFramebufferSizeCallback用コールバック関数。
    */
    static void OnFramebufferResizedCallback(GLFWwindow* window, int width, int height)
    {
        auto app = reinterpret_cast<VulkanManager*>(glfwGetWindowUserPointer(window));
        app->SetFrameBufferResized(true);
    }
};

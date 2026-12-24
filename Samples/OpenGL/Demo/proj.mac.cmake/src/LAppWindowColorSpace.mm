/**
 * Copyright(c) Live2D Inc. All rights reserved.
 *
 * Use of this source code is governed by the Live2D Open Software license
 * that can be found at https://www.live2d.com/eula/live2d-open-software-license-agreement_en.html.
 */

#import "LAppWindowColorSpace.hpp"
#import <Cocoa/Cocoa.h>
#define GLFW_INCLUDE_NONE
#define GLFW_EXPOSE_NATIVE_COCOA
#import <GLFW/glfw3.h>
#import <GLFW/glfw3native.h>

void SetWindowColorSpaceSrgb(GLFWwindow* window)
{
    NSWindow* nsWindow = (NSWindow*)glfwGetCocoaWindow(window);
    if (nsWindow == nil)
    {
        return;
    }

    [nsWindow setColorSpace:[NSColorSpace sRGBColorSpace]];
}

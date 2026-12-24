#import <Cocoa/Cocoa.h>
#include <QuartzCore/CAMetalLayer.h>
#define GLFW_EXPOSE_NATIVE_COCOA
#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>
#include "nitro-studio/native-surface.h"

static CAMetalLayer * createMetalLayer(GLFWwindow *window) {
    NSWindow* nsWindow = glfwGetCocoaWindow(window);
    NSView* view = nsWindow.contentView;
    
    

    CAMetalLayer* layer = [CAMetalLayer layer];
   
    CGFloat scale = nsWindow.backingScaleFactor;

layer.contentsScale = scale;

    view.layer = layer;
    view.wantsLayer = YES;

    return layer;
}

namespace nitro::studio {
    rhi::NativeSurfaceDesc makeSurfaceDesc(GLFWwindow *window) {
        rhi::NativeSurfaceDesc desc;
        desc.handle =  (__bridge void *)createMetalLayer(window);
        desc.kind =  rhi::NativeSurfaceDesc::Kind::CAMetalLayer;
        int w, h;

        glfwGetFramebufferSize(window, &w, &h);
        desc.size = {uint32_t(w), uint32_t(h)};
        return desc;
        
    }

    void updateSurfaceScale(GLFWwindow *window) {
        NSWindow *nsWindow = glfwGetCocoaWindow(window);
        nsWindow.contentView.layer.contentsScale =nsWindow.backingScaleFactor;
    }
}
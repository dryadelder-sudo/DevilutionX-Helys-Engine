// A shared swapchain owns its Vulkan surface and presentation synchronization.
 // Android also retains a native-window reference; Win32 borrows a child HWND
 // whose lifetime is managed by the platform presentation adapter.
struct NativeSwapchain {
#ifdef __ANDROID__
    using Window = ANativeWindow *;
#else
    using Window = HWND;
#endif
    Window window=nullptr;
    static bool Size(Window w,int &width,int &height)
    {
#ifdef __ANDROID__
        if (!w) return false;
        width=ANativeWindow_getWidth(w);height=ANativeWindow_getHeight(w);
#else
        RECT rect{};
        if (!w || !IsWindow(w) || !GetClientRect(w,&rect)) return false;
        width=rect.right-rect.left;height=rect.bottom-rect.top;
#endif
        return width>0 && height>0;
    }
    VkSurfaceKHR surface=VK_NULL_HANDLE;
    VkSwapchainKHR swap=VK_NULL_HANDLE;
    VkExtent2D extent{};
    int nativeW=0,nativeH=0;
    bool vsync=true;
    std::vector<VkImage> images;
    std::vector<VkSemaphore> finished;
    VkSemaphore acquired=VK_NULL_HANDLE;
#ifdef __ANDROID__
    PFN_vkCreateAndroidSurfaceKHR createSurface=nullptr;
#else
    PFN_vkCreateWin32SurfaceKHR createSurface=nullptr;
#endif
    PFN_vkDestroySurfaceKHR destroySurface=nullptr;
    PFN_vkGetPhysicalDeviceSurfaceSupportKHR support=nullptr;
    PFN_vkGetPhysicalDeviceSurfaceCapabilitiesKHR caps=nullptr;
    PFN_vkGetPhysicalDeviceSurfaceFormatsKHR formats=nullptr;
    PFN_vkGetPhysicalDeviceSurfacePresentModesKHR modes=nullptr;
    PFN_vkCreateSwapchainKHR createSwap=nullptr;
    PFN_vkDestroySwapchainKHR destroySwap=nullptr;
    PFN_vkGetSwapchainImagesKHR getImages=nullptr;
    PFN_vkAcquireNextImageKHR acquire=nullptr;
    PFN_vkQueuePresentKHR present=nullptr;
    PFN_vkCreateSemaphore createSemaphore=nullptr;
    PFN_vkDestroySemaphore destroySemaphore=nullptr;
    PFN_vkCmdBlitImage blit=nullptr;
    PFN_vkCmdClearColorImage clear=nullptr;

    void Open(VkInstance instance,PFN_vkGetInstanceProcAddr get,void *native)
    {
        if(!native)throw std::runtime_error("No direct native window");
        window=static_cast<Window>(native);
#ifdef __ANDROID__
        ANativeWindow_acquire(window);
#endif
        if(!Size(window,nativeW,nativeH))throw std::runtime_error("Empty direct native window");
#define LOAD(name,fn) name=reinterpret_cast<PFN_##fn>(get(instance,#fn));Require(name,#fn)
#ifdef __ANDROID__
        LOAD(createSurface,vkCreateAndroidSurfaceKHR);
#else
        LOAD(createSurface,vkCreateWin32SurfaceKHR);
#endif
        LOAD(destroySurface,vkDestroySurfaceKHR);
        LOAD(support,vkGetPhysicalDeviceSurfaceSupportKHR);
        LOAD(caps,vkGetPhysicalDeviceSurfaceCapabilitiesKHR);
        LOAD(formats,vkGetPhysicalDeviceSurfaceFormatsKHR);
        LOAD(modes,vkGetPhysicalDeviceSurfacePresentModesKHR);
#undef LOAD
#ifdef __ANDROID__
        VkAndroidSurfaceCreateInfoKHR ci{};
        ci.sType=VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR;ci.window=window;
#else
        VkWin32SurfaceCreateInfoKHR ci{};
        ci.sType=VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR;
        ci.hinstance=GetModuleHandleW(nullptr);ci.hwnd=window;
#endif
        Check(createSurface(instance,&ci,nullptr,&surface),"Native Vulkan surface");
    }
    bool Supports(VkPhysicalDevice physical,uint32_t family) const
    {
        VkBool32 yes=VK_FALSE;
        return support(physical,family,surface,&yes)==VK_SUCCESS&&yes;
    }
    bool Fits(void *native,bool sync) const
    {
        int width=0,height=0;
        return swap&&native==window&&Size(window,width,height)
            &&nativeW==width&&nativeH==height&&vsync==sync;
    }
    void Create(VkDevice device,VkPhysicalDevice physical,PFN_vkGetDeviceProcAddr get,
        PFN_vkGetPhysicalDeviceFormatProperties getFormat,bool sync)
    {
        vsync=sync;
#define LOAD(name,fn) name=reinterpret_cast<PFN_##fn>(get(device,#fn));Require(name,#fn)
        LOAD(createSwap,vkCreateSwapchainKHR);LOAD(destroySwap,vkDestroySwapchainKHR);
        LOAD(getImages,vkGetSwapchainImagesKHR);LOAD(acquire,vkAcquireNextImageKHR);
        LOAD(present,vkQueuePresentKHR);LOAD(createSemaphore,vkCreateSemaphore);
        LOAD(destroySemaphore,vkDestroySemaphore);LOAD(blit,vkCmdBlitImage);
        LOAD(clear,vkCmdClearColorImage);
#undef LOAD
        VkSurfaceCapabilitiesKHR c{};
        Check(caps(physical,surface,&c),"surface capabilities");
        if(!(c.supportedUsageFlags&VK_IMAGE_USAGE_TRANSFER_DST_BIT))
            throw std::runtime_error("Swapchain has no transfer destination usage");
        extent=c.currentExtent;
        if(extent.width==UINT32_MAX)
            extent={std::clamp(uint32_t(nativeW),c.minImageExtent.width,c.maxImageExtent.width),
                std::clamp(uint32_t(nativeH),c.minImageExtent.height,c.maxImageExtent.height)};
        if(!extent.width||!extent.height)throw std::runtime_error("Empty swapchain extent");
        uint32_t n=0;
        Check(formats(physical,surface,&n,nullptr),"surface formats");
        if(!n)throw std::runtime_error("No surface formats");
        std::vector<VkSurfaceFormatKHR> available(n);
        Check(formats(physical,surface,&n,available.data()),"surface formats list");
        VkSurfaceFormatKHR chosen{VK_FORMAT_UNDEFINED,VK_COLOR_SPACE_SRGB_NONLINEAR_KHR};
        VkFormatProperties source{};
        getFormat(physical,VK_FORMAT_R8G8B8A8_UNORM,&source);
        if(!(source.optimalTilingFeatures&VK_FORMAT_FEATURE_BLIT_SRC_BIT))
            throw std::runtime_error("RGBA8 world image cannot blit");
        for(VkFormat f:{VK_FORMAT_R8G8B8A8_UNORM,VK_FORMAT_B8G8R8A8_UNORM}) {
            VkFormatProperties p{};getFormat(physical,f,&p);
            if(!(p.optimalTilingFeatures&VK_FORMAT_FEATURE_BLIT_DST_BIT))continue;
            for(const auto &candidate:available)
                if(candidate.colorSpace==VK_COLOR_SPACE_SRGB_NONLINEAR_KHR&&
                    (candidate.format==f||candidate.format==VK_FORMAT_UNDEFINED)) {
                    chosen={f,candidate.colorSpace};break;
                }
            if(chosen.format!=VK_FORMAT_UNDEFINED)break;
        }
        if(chosen.format==VK_FORMAT_UNDEFINED)
            throw std::runtime_error("No compatible UNORM swapchain blit format");
        VkPresentModeKHR mode=VK_PRESENT_MODE_FIFO_KHR;
        if(!sync) {
            n=0;Check(modes(physical,surface,&n,nullptr),"present modes");
            std::vector<VkPresentModeKHR> availableModes(n);
            if(n)Check(modes(physical,surface,&n,availableModes.data()),"present modes list");
            for(auto candidate:{VK_PRESENT_MODE_MAILBOX_KHR,VK_PRESENT_MODE_IMMEDIATE_KHR})
                if(std::find(availableModes.begin(),availableModes.end(),candidate)!=availableModes.end()){
                    mode=candidate;break;
                }
        }
        VkCompositeAlphaFlagBitsKHR alpha=VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
        bool found=false;
        for(auto candidate:{VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR,
            VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR,VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR})
            if(c.supportedCompositeAlpha&candidate){alpha=candidate;found=true;break;}
        if(!found)throw std::runtime_error("No composite alpha mode");
        n=c.minImageCount+1;if(c.maxImageCount)n=std::min(n,c.maxImageCount);
        VkSwapchainCreateInfoKHR ci{};
        ci.sType=VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
        ci.surface=surface;ci.minImageCount=n;ci.imageFormat=chosen.format;ci.imageColorSpace=chosen.colorSpace;
        ci.imageExtent=extent;ci.imageArrayLayers=1;ci.imageUsage=VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        ci.imageSharingMode=VK_SHARING_MODE_EXCLUSIVE;
        // The source is already in logical display orientation. Let Android
        // apply the surface transform rather than declaring a pre-rotated image.
        if (!(c.supportedTransforms & VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR))
            throw std::runtime_error("Identity surface transform unavailable");
        ci.preTransform=VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR;
        // Presentation rect and blit remain in logical display orientation;
        // no per-frame CPU readback or additional GPU rotation pass.
        ci.compositeAlpha=alpha;ci.presentMode=mode;ci.clipped=VK_TRUE;
        Check(createSwap(device,&ci,nullptr,&swap),"create swapchain");
        n=0;Check(getImages(device,swap,&n,nullptr),"swapchain image count");
        if(!n)throw std::runtime_error("No swapchain images");
        images.resize(n);Check(getImages(device,swap,&n,images.data()),"swapchain images");images.resize(n);
        VkSemaphoreCreateInfo si{};si.sType=VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
        Check(createSemaphore(device,&si,nullptr,&acquired),"acquire semaphore");
        finished.resize(n,VK_NULL_HANDLE);
        for(auto &sem:finished)Check(createSemaphore(device,&si,nullptr,&sem),"present semaphore");
    }
    uint32_t Acquire(VkDevice device)
    {
        uint32_t index=0;
        const auto result=acquire(device,swap,1000000000ULL,acquired,VK_NULL_HANDLE,&index);
        if(result!=VK_SUBOPTIMAL_KHR)Check(result,"acquire swapchain image");
        if(index>=images.size())throw std::runtime_error("Invalid swapchain image index");
        return index;
    }
    void Record(VkCommandBuffer cmd,PFN_vkCmdPipelineBarrier barrierFn,VkImage source,
        uint32_t width,uint32_t height,uint32_t index,unsigned logicalW,unsigned logicalH,bool integerScale)
    {
        VkImageMemoryBarrier barrier{};
        barrier.sType=VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        barrier.oldLayout=VK_IMAGE_LAYOUT_UNDEFINED;barrier.newLayout=VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        barrier.srcQueueFamilyIndex=barrier.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;
        barrier.image=images.at(index);barrier.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};
        barrier.dstAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;
        barrierFn(cmd,VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,0,0,nullptr,0,nullptr,1,&barrier);
        VkClearColorValue black{};black.float32[3]=1;
        clear(cmd,barrier.image,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,&black,1,&barrier.subresourceRange);
        barrier.oldLayout=barrier.newLayout;barrier.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;
        barrierFn(cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,0,0,nullptr,0,nullptr,1,&barrier);
        const auto target=DirectPresentationRect(extent.width,extent.height,logicalW,logicalH,integerScale);
        VkImageBlit region{};
        region.srcSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};
        region.dstSubresource=region.srcSubresource;
        region.srcOffsets[1]={int32_t(width),int32_t(height),1};
        region.dstOffsets[0]={int32_t(target.x),int32_t(target.y),0};
        region.dstOffsets[1]={int32_t(target.x+target.w),int32_t(target.y+target.h),1};
        blit(cmd,source,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,barrier.image,
            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,1,&region,VK_FILTER_NEAREST);
        barrier.oldLayout=VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;barrier.newLayout=VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        barrier.dstAccessMask=0;
        barrierFn(cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,0,0,nullptr,0,nullptr,1,&barrier);
    }
    void Present(VkQueue queue,uint32_t index)
    {
        VkPresentInfoKHR p{};p.sType=VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
        p.waitSemaphoreCount=1;p.pWaitSemaphores=&finished.at(index);
        p.swapchainCount=1;p.pSwapchains=&swap;p.pImageIndices=&index;
        const auto result=present(queue,&p);
        if(result!=VK_SUBOPTIMAL_KHR)Check(result,"queue present");
    }
    void DestroyDevice(VkDevice device)
    {
        if(destroySemaphore) {
            for(auto sem:finished)if(sem)destroySemaphore(device,sem,nullptr);
            if(acquired)destroySemaphore(device,acquired,nullptr);
        }
        if(swap&&destroySwap)destroySwap(device,swap,nullptr);
        finished.clear();images.clear();swap=VK_NULL_HANDLE;acquired=VK_NULL_HANDLE;
    }
    void DestroyInstance(VkInstance instance)
    {
        if(surface&&destroySurface)destroySurface(instance,surface,nullptr);
#ifdef __ANDROID__
        if(window)ANativeWindow_release(window);
#endif
        surface=VK_NULL_HANDLE;window=nullptr;
    }
};

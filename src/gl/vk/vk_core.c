/*
 * Aperture - A simple game engine in C
 * (c) 2024+ Alejandro Ricoveri

 * This software is provided 'as-is', without any express or implied
 * warranty. In no event will the authors be held liable for any damages
 * arising from the use of this software.
 *
 * Permission is granted to anyone to use this software for any purpose,
 * including commercial applications, and to alter it and redistribute it
 * freely, subject to the following restrictions:
 *
 * 1. The origin of this software must not be misrepresented; you must not
 *    claim that you wrote the original software. If you use this software
 *    in a product, an acknowledgment in the product documentation would be
 *    appreciated but is not required.
 * 2. Altered source versions must be plainly marked as such, and must not be
 *    misrepresented as being the original software.
 * 3. This notice may not be removed or altered from any source distribution.
 */

/*
 * vk_core.c
 * ---------------
 * Vulkan: Core functions
 */

#include <vulkan/vk_enum_string_helper.h>
#include <vulkan/vulkan.h>

// clang-format off
#include "aperture/log.h"
#include "aperture/memory/memory.h"
#include "gl/vk/vk_command.h"
#include "gl/vk/vk_core.h"
#include "gl/vk/vk_devices.h"
#include "gl/vk/vk_draw.h"
#include "gl/vk/vk_extensions.h"
#include "gl/vk/vk_layers.h"
#include "gl/vk/vk_pipeline.h"
#include "gl/vk/vk_shader.h"
#include "gl/vk/vk_swapchain.h"
#include "gl/vk/vk_window_surface.h"
// clang-format on

// The instance is the connection between your application and
// the Vulkan library and creating it involves specifying some details about
// the engine to the driver.
static VkInstance g_vk_instance = VK_NULL_HANDLE;

// Debug messenger
static VkDebugUtilsMessengerEXT g_vk_debugMessenger = VK_NULL_HANDLE;

// Memory allocator
static apMemoryAllocator* g_vk_allocator = NULL;

APERTURE_CLANG_SUPPRESS_WARNING_WITH_PUSH("-Wunused-parameter")
// NOLINTBEGIN(misc-unused-parameters, bugprone-easily-swappable-parameters)
//  ---------------------------------------------------------
/**
 * @brief Callback function for Vulkan debug messages.
 *
 * This function is called by the Vulkan validation layers whenever a debug
 * message is generated. It logs messages with severity level of warning or
 * higher.
 *
 * @param messageSeverity The severity of the message. This can be one of the
 *                        VkDebugUtilsMessageSeverityFlagBitsEXT values.
 * @param messageType The type of the message. This can be one of the
 *                    VkDebugUtilsMessageTypeFlagsEXT values.
 * @param pCallbackData A pointer to a VkDebugUtilsMessengerCallbackDataEXT
 * structure containing details about the message.
 * @param pUserData A pointer to user data specified when the callback was
 * registered.
 *
 * @return Always returns VK_FALSE to indicate that the Vulkan call should not
 * be aborted.
 */
static VKAPI_ATTR VkBool32 VKAPI_CALL
ap_vk_debugCallback(VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
                    VkDebugUtilsMessageTypeFlagsEXT messageType,
                    const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
                    void* pUserData) {
    if (messageSeverity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) {
        AP_LOG_DEBUG("validation layer: [%s]: %s",
                     string_VkDebugUtilsMessageTypeFlagBitsEXT(messageType),
                     pCallbackData->pMessage);
    }
    return VK_FALSE;
}
// NOLINTEND(misc-unused-parameters, bugprone-easily-swappable-parameters)
APERTURE_CLANG_SUPPRESS_WARNING_POP

// From the Vulkan tutorial:
// https://vulkan-tutorial.com/Drawing_a_triangle/Setup/Validation_layers
// ---------------------------------------------------------
// This struct should be passed to the vkCreateDebugUtilsMessengerEXT function
// to create the VkDebugUtilsMessengerEXT object. Unfortunately, because this
// function is an extension function, it is not automatically loaded. We have to
// look up its address ourselves using vkGetInstanceProcAddr.
/**
 * @brief Creates a debug utils messenger for the specified Vulkan instance.
 *
 * This function retrieves the address of the `vkCreateDebugUtilsMessengerEXT`
 * function from the Vulkan instance and calls it to create a debug utils
 * messenger.
 *
 * @param instance The Vulkan instance to associate the debug utils messenger
 * with.
 * @param pCreateInfo A pointer to a `VkDebugUtilsMessengerCreateInfoEXT`
 * structure containing the information about how the messenger should be
 * created.
 * @param pAllocator A pointer to a `VkAllocationCallbacks` structure that
 * controls host memory allocation, or `NULL` to use the default allocator.
 * @param pDebugMessenger A pointer to a `VkDebugUtilsMessengerEXT` handle in
 * which the created debug utils messenger will be returned.
 * @return `VK_SUCCESS` on success, or `VK_ERROR_EXTENSION_NOT_PRESENT` if the
 * function `vkCreateDebugUtilsMessengerEXT` is not found.
 */
static VkResult ap_vk_createDebugUtilsMessengerEXT(
    VkInstance instance, const VkDebugUtilsMessengerCreateInfoEXT* pCreateInfo,
    const VkAllocationCallbacks* pAllocator,
    VkDebugUtilsMessengerEXT* pDebugMessenger) {
    // get the function pointer
    PFN_vkCreateDebugUtilsMessengerEXT func =
        (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(
            instance, "vkCreateDebugUtilsMessengerEXT");

    // call the function
    if (func != NULL) {
        return func(instance, pCreateInfo, pAllocator, pDebugMessenger);
    }

    return VK_ERROR_EXTENSION_NOT_PRESENT;
}

// From Vulkan tutorial:
// https://vulkan-tutorial.com/Drawing_a_triangle/Setup/Validation_layers

// Since the debug messenger is specific to our Vulkan instance and its layers,
// it needs to be explicitly specified as first argument. You will also see this
// pattern with other child objects later on. Since the debug messenger is
// specific to our Vulkan instance and its layers, it needs to be explicitly
// specified as first argument. You will also see this pattern with other child
// objects later on.

// The VkDebugUtilsMessengerEXT object also needs to be cleaned up with a call
// to vkDestroyDebugUtilsMessengerEXT. Similarly to
// vkCreateDebugUtilsMessengerEXT the function needs to be explicitly loaded.
/**
 * @brief Destroys a Vulkan Debug Utils Messenger.
 *
 * This function attempts to destroy a Vulkan Debug Utils Messenger by obtaining
 * the function pointer to the `vkDestroyDebugUtilsMessengerEXT` function and
 * calling it. If the function pointer is not found, a warning is logged.
 *
 * @param instance The Vulkan instance associated with the debug messenger.
 * @param debugMessenger The debug messenger to be destroyed.
 * @param pAllocator Optional allocator used for host memory allocation.
 */
static void ap_vk_destroyDebugUtilsMessengerEXT(
    VkInstance instance, VkDebugUtilsMessengerEXT debugMessenger,
    const VkAllocationCallbacks* pAllocator) {
    AP_LOG_DEBUG("vk: destroying debug messenger");
    // get the function pointer to the destroy function
    PFN_vkDestroyDebugUtilsMessengerEXT func =
        (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(
            instance, "vkDestroyDebugUtilsMessengerEXT");

    // if found, call the function
    if (func != NULL) {
        func(instance, debugMessenger, pAllocator);
        AP_LOG_DEBUG("vk: debug messenger destroyed successfully");
    } else {
        AP_LOG_WARN(
            "vk: debug messenger not destroyed, "
            "vkDestroyDebugUtilsMessengerEXT "
            "function not found");
    }
}

/**
 * @brief Populates a VkDebugUtilsMessengerCreateInfoEXT structure with default
 * values.
 *
 * This function initializes the provided VkDebugUtilsMessengerCreateInfoEXT
 * structure with default values for creating a Vulkan debug messenger. It sets
 * the structure type, message severity, message types, callback function, and
 * user data.
 *
 * @param createInfo A pointer to the VkDebugUtilsMessengerCreateInfoEXT
 * structure to be populated.
 */
static void ap_vk_populateDebugMessengerCreateInfo(
    VkDebugUtilsMessengerCreateInfoEXT* createInfo) {
    // zero out the structure
    AP_MEM_ZERO(createInfo, sizeof(VkDebugUtilsMessengerCreateInfoEXT));

    // set the structure type
    createInfo->sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;

    // set the severity and message types to be handled by the callback
    createInfo->messageSeverity =
        VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT |
        VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
        VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    createInfo->messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                              VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                              VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;

    // set the callback function
    createInfo->pfnUserCallback = ap_vk_debugCallback;

    // set the user data
    createInfo->pUserData = NULL;  // Optional
}

/**
 * @brief Sets up the Vulkan debug messenger.
 *
 * This function initializes and configures the Vulkan debug messenger, which
 * is used to handle debug messages from the Vulkan API. It sets the severity
 * and message types to be handled by the callback function and creates the
 * debug messenger using the specified instance.
 *
 * @param instance Pointer to the Vulkan instance.
 * @param debugMessenger Pointer to the debug messenger handle to be created.
 * @return apError Returns AP_OK on success, or an appropriate error code on
 * failure.
 */
static apError ap_vk_setupDebugMessenger(
    VkInstance* instance, VkDebugUtilsMessengerEXT* debugMessenger) {
    AP_LOG_DEBUG("vk: setting up debug messenger");

    VkDebugUtilsMessengerCreateInfoEXT createInfo = {0};

    // configure the debug messenger
    // --------------------------
    ap_vk_populateDebugMessengerCreateInfo(&createInfo);

    // create the debug messenger via its proxy function
    // --------------------------
    if (ap_vk_createDebugUtilsMessengerEXT(*instance, &createInfo, NULL,
                                           debugMessenger) != VK_SUCCESS) {
        AP_RETURN_ERR(AP_ERR_VK_DEBUG_MESSENGER,
                      "vk: error setting up debug messenger");
    }

    AP_LOG_DEBUG("vk: debug messenger set up successfully");
    return AP_OK;
}

/**
 * @brief Creates a Vulkan instance.
 *
 * This function initializes the Vulkan instance by setting up the necessary
 * application and engine details, enabling required extensions, and creating
 * the Vulkan instance. It logs the process and handles any errors that occur
 * during instance creation.
 *
 * @param instance Pointer to a VkInstance where the created instance will be
 * stored.
 * @return apError Returns AP_OK on success, or an appropriate error code on
 * failure.
 *
 * @details The function performs the following steps:
 * - Initializes the VkApplicationInfo structure with hardcoded application and
 * engine details.
 * - Retrieves the enabled extensions required for the Vulkan instance.
 * - Logs the enabled extensions.
 * - Initializes the VkInstanceCreateInfo structure with the application info
 * and enabled extensions.
 * - Creates the Vulkan instance using vkCreateInstance.
 * - Logs the success or failure of the instance creation.
 *
 * @note The application name, application version, engine name, and engine
 * version are currently hardcoded and need to be retrieved from the engine.
 * These are marked with FIXME comments.
 * @note Validation layers are currently not enabled. Consider enabling
 * layers for debugging purposes.
 *
 * @see VkApplicationInfo
 * @see VkInstanceCreateInfo
 * @see vkCreateInstance
 */
static apError ap_vk_createInstance(VkInstance* instance) {
    apError err = AP_OK;

    AP_LOG_DEBUG("vk: creating Vulkan instance");

    /**
     * @brief Initializes the VkApplicationInfo structure with application and
     * engine details.
     *
     * @details This structure is used to provide information about the
     * application and engine to the Vulkan API. The fields include the
     * application name, application version, engine name, engine version, and
     * the Vulkan API version being used.
     *
     * @note The application name, application version, engine name, and engine
     * version are currently hardcoded and need to be retrieved from the engine.
     * These are marked with FIXME comments.
     *
     * @see VkApplicationInfo
     */

    VkApplicationInfo appInfo;
    AP_MEM_ZERO(&appInfo, sizeof(VkApplicationInfo));

    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;

    appInfo.pApplicationName = "Aperture";  // FIXME: get the name from the app
    appInfo.applicationVersion =
        VK_MAKE_VERSION(1, 0, 0);  // FIXME: get the version from the app

    appInfo.pEngineName = "Aperture";  // FIXME: get the name from the engine
    appInfo.engineVersion =
        VK_MAKE_VERSION(1, 0, 0);  // FIXME: get the version from the engine

    appInfo.apiVersion = VK_API_VERSION_1_3;

    appInfo.pNext = NULL;

    // get enabled layers
    // --------------------------
    // Initialize enabled layers for Vulkan if layers are
    // enabled.
    const char* const* enabledLayers = NULL;  // layer list
    apUInt32 enabledLayerCount = 0;           // number of layers
    if (AP_VK_ENABLE_VALIDATION_LAYERS) {
        err = ap_vk_layer_getEnabledLayers(&enabledLayers, &enabledLayerCount);
        if (err != AP_OK) {
            return err;
        }
    }

    // get enabled extensions
    // --------------------------
    // specify the required global extensions. Vulkan is a platform agnostic
    // API, which means that you need an extension to interface with the window
    // system, which we will get from PAL.
    apUInt32 enabledExtensionCount = 0;
    const char* const* enabledExtensionNames = NULL;
    err = ap_vk_ext_getEnabledExtensions(&enabledExtensionNames,
                                         &enabledExtensionCount);
    if (err != AP_OK) {
        return err;
    }

    /**
     * @brief Structure specifying parameters of a newly created Vulkan
     * instance.
     *
     * This structure is used to create a Vulkan instance with the specified
     * parameters. It includes information about the application, enabled
     * extensions, and enabled layers.
     *
     * @param sType The type of this structure. Must be
     * VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO.
     * @param pNext Pointer to the next structure in a structure chain. Must be
     * NULL.
     * @param flags Reserved for future use. Must be 0.
     * @param pApplicationInfo Pointer to an instance of VkApplicationInfo
     * containing information about the application.
     * @param enabledExtensionCount The number of global extensions to enable.
     * @param ppEnabledExtensionNames Pointer to an array of enabled extension
     * names.
     * @param enabledLayerCount The number of global layers to enable.
     * @param ppEnabledLayerNames Pointer to an array of enabled layer names.
     *
     */

    VkInstanceCreateInfo createInfo;
    AP_MEM_ZERO(&createInfo, sizeof(VkInstanceCreateInfo));

    // set the structure type
    createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;

    // From Vulkan tutorial:
    // https://vulkan-tutorial.com/Drawing_a_triangle/Setup/Validation_layers
    // --------------------------
    // Although we've now added debugging with validation layers to the program
    // we're not covering everything quite yet. The
    // vkCreateDebugUtilsMessengerEXT call requires a valid instance to have
    // been created and vkDestroyDebugUtilsMessengerEXT must be called before
    // the instance is destroyed. This currently leaves us unable to debug any
    // issues in the vkCreateInstance and vkDestroyInstance calls.
    VkDebugUtilsMessengerCreateInfoEXT
        debugCreateInfo;  // purposely outside the
                          // scope of the if block in order to avoid
                          // destruction at the end of the block, where it might
                          // be needed by vkCreateInstance
    if (AP_VK_ENABLE_VALIDATION_LAYERS) {
        ap_vk_populateDebugMessengerCreateInfo(&debugCreateInfo);
        createInfo.pNext =
            (VkDebugUtilsMessengerCreateInfoEXT*)&debugCreateInfo;
    } else {
        createInfo.pNext = NULL;
    }

    createInfo.flags = 0;

    // specify the application information from the appInfo structure
    createInfo.pApplicationInfo = &appInfo;

    // global extensions
    // --------------------------
    createInfo.enabledExtensionCount = enabledExtensionCount;
    createInfo.ppEnabledExtensionNames = enabledExtensionNames;

    // layers
    // --------------------------
    createInfo.enabledLayerCount = enabledLayerCount;
    createInfo.ppEnabledLayerNames = enabledLayers;

    // Create the Vulkan instance
    VkResult res = vkCreateInstance(&createInfo, NULL, instance);
    if (res != VK_SUCCESS) {
        AP_RETURN_ERR(AP_ERR_VK_INSTANCE_CREATE,
                      "vk: error creating Vulkan instance: %s",
                      string_VkResult(res));
    }

    AP_LOG_DEBUG("vk: Vulkan instance created successfully");
    return err;
}

/**
 * @brief Destroys a Vulkan instance.
 *
 * This function logs a debug message indicating that a Vulkan instance is being
 * destroyed, and then calls `vkDestroyInstance` to destroy the specified Vulkan
 * instance.
 *
 * @param instance The Vulkan instance to be destroyed.
 */
static void ap_vk_destroyInstance(VkInstance instance) {
    AP_LOG_DEBUG("vk: destroying Vulkan instance");
    vkDestroyInstance(instance, NULL);
}

// ---------------------------------------------------------
apError ap_vk_init(apVkInitParams* params) {
    AP_ASSERT(params->core_allocator);
    AP_ASSERT(params->gfx_ctx);
    AP_ASSERT(params->ext_allocator);
    AP_ASSERT(params->layer_allocator);
    AP_ASSERT(params->wsurf_allocator);
    AP_ASSERT(params->swap_allocator);
    AP_ASSERT(params->dev_allocator);
    AP_ASSERT(params->pipeline_allocator);
    AP_ASSERT(params->shader_allocator);
    AP_ASSERT(params->command_allocator);

    apError err = AP_OK;

    // Initialize Vulkan
    AP_LOG_INFO("vk: initializing Vulkan");

    // Set up the memory allocator
    g_vk_allocator = params->core_allocator;

    // --------------------------
    // set up submodules
    // Vulkan submodules need to be set up with what they need to work
    // This is done in order to avoid having to either pass a lot of
    // parameters to each function or having to share global variables
    // --------------------------
    // between submodules.
    // Initialize Vulkan window surface submodule
    ap_vk_wsurf_init(g_vk_allocator);  // Initialize window surface submodule

    err = ap_vk_layer_init(
        params->layer_allocator);  // Initialize Vulkan layer submodule
    if (err != AP_OK) {
        return err;
    }

    err = ap_vk_ext_init(
        params->ext_allocator);  // Initialize Vulkan extension submodule
    if (err != AP_OK) {
        return err;
    }

    err =
        ap_vk_swap_init(params->swap_allocator);  // Initialize Vulkan swapchain
    if (err != AP_OK) {
        return err;
    }

    err = ap_vk_dev_init(
        params->dev_allocator);  // Initialize Vulkan device submodule
    if (err != AP_OK) {
        return err;
    }

    err = ap_vk_pipeline_init(
        params->pipeline_allocator);  // Initialize Vulkan pipeline submodule
    if (err != AP_OK) {
        return err;
    }

    err = ap_vk_shader_init(
        params->shader_allocator);  // Initialize Vulkan shader submodule
    if (err != AP_OK) {
        return err;
    }

    err = ap_vk_command_init(
        params->command_allocator);  // Initialize Vulkan command submodule
    if (err != AP_OK) {
        return err;
    }

    err = ap_vk_draw_init();  // Initialize Vulkan draw submodule
    if (err != AP_OK) {
        return err;
    }

    // --------------------------
    // Initialize Vulkan:
    // This is the bulk of the initialization process
    // It involves creating the Vulkan instance, setting up the debug messenger,
    // creating the window surface, picking a suitable physical device, and
    // creating the logical device, among other things ...
    // --------------------------

    // Step #1: Create the Vulkan instance
    // --------------------------
    err = ap_vk_createInstance(&g_vk_instance);
    if (err != AP_OK) {
        return err;
    }

    // Step #2: Set up the debug messenger
    // --------------------------
    if (AP_VK_ENABLE_VALIDATION_LAYERS) {
        err = ap_vk_setupDebugMessenger(&g_vk_instance, &g_vk_debugMessenger);
        if (err != AP_OK) {
            return err;
        }
    }

    // Step #3: Set up the window surface
    // --------------------------
    err = ap_vk_wsurf_createWindowSurface(params->gfx_ctx, g_vk_instance);
    if (err != AP_OK) {
        return err;
    }

    // Step #4: Pick a suitable physical device using the window surface
    // --------------------------
    VkSurfaceKHR surface = ap_vk_wsurf_getSurface();
    err = ap_vk_dev_pickPhysicalDevice(g_vk_instance, surface);
    if (err != AP_OK) {
        return err;
    }

    // Step #5: Create the logical device
    // --------------------------
    err = ap_vk_dev_createLogicalDevice();
    if (err != AP_OK) {
        return err;
    }

    // Get handles to the physical and logical devices
    // as well as the graphics and presentation queue family indices
    // as they will be needed by other submodules along the road
    VkPhysicalDevice physicalDevice =
        ap_vk_dev_getPhysicalDevice();               // physical device
    VkDevice device = ap_vk_dev_getLogicalDevice();  // logical device
    apUInt32 graphicsQueueFamilyIndex =
        ap_vk_dev_getGraphicsQueueFamilyIndex();  // graphics queue family index
    apUInt32 presentationQueueFamilyIndex =
        ap_vk_dev_getPresentationQueueFamilyIndex();  // presentation queue
                                                      // family index

    // Step #6: Create the swapchain
    // --------------------------
    err = ap_vk_swap_createSwapChain(&(apVkCreateSwapChainParams){
        .ctx = params->gfx_ctx,
        .physicalDevice = physicalDevice,
        .logicalDevice = device,
        .surface = surface,
        .graphicsQueueFamilyIndex = graphicsQueueFamilyIndex,
        .presentQueueFamilyIndex = presentationQueueFamilyIndex,
    });
    if (err != AP_OK) {
        return err;
    }

    // Step #7: Create the image views
    // --------------------------
    err = ap_vk_swap_createImageViews(device);
    if (err != AP_OK) {
        return err;
    }

    // Step #8: Create the graphics pipeline
    // --------------------------

    // Get the extent of the swapchain
    VkExtent2D swapChainExtent = ap_vk_swap_getExtent();

    // Get the image format of the swapchain
    VkFormat swapChainImageFormat = ap_vk_swap_getImageFormat();

    // Create the graphics pipeline
    err = ap_vk_pipeline_createGraphicsPipeline(device, swapChainExtent,
                                                swapChainImageFormat);
    if (err != AP_OK) {
        return err;
    }

    // Get the render pass from the pipeline
    VkRenderPass renderPass = ap_vk_pipeline_getRenderPass();

    // Step #9: Create the framebuffers
    // --------------------------
    err =
        ap_vk_swap_createFramebuffers(&(apVkSwapChainCreateFramebuffersParams){
            .device = device,
            .renderPass = renderPass,
        });
    if (err != AP_OK) {
        return err;
    }

    // Step #10: Create a command pool for the graphics queue family
    // --------------------------
    err = ap_vk_command_createCommandPool(device, graphicsQueueFamilyIndex);
    if (err != AP_OK) {
        return err;
    }

    // Step 11: Create the command buffers
    // --------------------------
    err =
        ap_vk_draw_createCommandBuffers(device, ap_vk_command_getCommandPool());
    if (err != AP_OK) {
        return err;
    }

    // Step 12: Create the semaphores and fences for drawing at this point
    // --------------------------
    err = ap_vk_draw_createSyncPrimitives(device);
    if (err != AP_OK) {
        return err;
    }

    AP_LOG_INFO("vk: Vulkan initialized successfully");
    return err;
}

// ---------------------------------------------------------
void ap_vk_shutDown(void) {
    VkDevice device = ap_vk_dev_getLogicalDevice();

    // Shutdown Vulkan
    AP_LOG_INFO("vk: shutting down Vulkan");

    // Wait for the device to finish
    // --------------------------
    // This has to be done before destroying the synchronization primitives
    // because they are used in the drawOneFrame function
    // Also, this is a good practice to ensure that the device is not in use
    // before proceeding with tearing down all Vulkan subsystems
    AP_LOG_DEBUG("vk: waiting for logical device to finish");
    vkDeviceWaitIdle(device);
    AP_LOG_DEBUG("vk: logical device done");

    // Shutdown Vulkan submodules
    // --------------------------
    ap_vk_draw_shutDown(device);          // Shutdown drawing submodule
    ap_vk_command_shutDown(device);       // Shutdown Vulkan command submodule
    ap_vk_shader_shutDown();              // Shutdown Vulkan shader submodule
    ap_vk_pipeline_shutDown(device);      // Shutdown Vulkan pipeline submodule
    ap_vk_swap_shutDown(device);          // Shutdown Vulkan swapchain submodule
    ap_vk_dev_shutDown();                 // Shutdown Vulkan device submodule
    ap_vk_ext_shutDown();                 // Shutdown Vulkan extension submodule
    ap_vk_layer_shutDown();               // Shutdown Vulkan layer submodule
    ap_vk_wsurf_shutDown(g_vk_instance);  // Shutdown window surface submodule

    // Destroy the debug messenger
    // --------------------------
    if (AP_VK_ENABLE_VALIDATION_LAYERS) {
        ap_vk_destroyDebugUtilsMessengerEXT(g_vk_instance, g_vk_debugMessenger,
                                            NULL);
    }

    // Reset global variables
    // --------------------------

    // Reset debug messenger
    g_vk_debugMessenger = VK_NULL_HANDLE;

    // Destroy the Vulkan instance
    ap_vk_destroyInstance(g_vk_instance);
    g_vk_instance = VK_NULL_HANDLE;

    // Reset memory allocator
    g_vk_allocator = NULL;
}

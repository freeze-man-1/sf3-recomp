// sf3 - the native renderer's skeleton (see sf3_native_gpu.h).
//
// Plain Vulkan, loaded at run time from libvulkan.so.1, or vulkan-1.dll on Windows (no link-time
// dependency, so a machine without Vulkan still runs the emulated path). One graphics queue that can present, a FIFO swap
// chain sized to the window, two frames in flight, presented continuously by its own thread at
// the display's pace. Each frame is one render pass: a clear, its colour drifting with the game's
// frames so a frozen game is easy to tell, then ReXGlue's ImGui overlays (the launcher, the menus,
// the FPS counter) through ImGui's own Vulkan backend (third_party/imgui_vulkan).
#include "sf3_native_gpu.h"

#include <SDL3/SDL_video.h>
#ifndef _WIN32
#include <dlfcn.h>
#endif

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <chrono>
#include <condition_variable>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#include <imgui.h>
#include <rex/gpu/graphics_system.h>
#include <rex/setting.h>
#include <rex/logging/log_category.h>
#include <rex/overlay_renderer.h>
#include <rex/platform/file.h>
#include <rex/platform/native_window.h>
#include <rex/ui/ui_system.h>

// Xlib (windows.h on Windows) last: its macros (None, Status, Bool...) clash with names in the
// headers above.
#define VK_NO_PROTOTYPES
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define VK_USE_PLATFORM_WIN32_KHR  // vulkan.h includes windows.h
#else
#define VK_USE_PLATFORM_XLIB_KHR
#define VK_USE_PLATFORM_WAYLAND_KHR
#include <X11/Xlib.h>
#endif
#include <vulkan/vulkan.h>
#include "imgui_impl_vulkan.h"
#include "sf3_native_d3d.h"
#include "sf3_native_draws.h"
#include "sf3_native_textures.h"  // IMGUI_IMPL_VULKAN_NO_PROTOTYPES comes from the build

namespace sf3::native {
namespace {

// The Vulkan functions used, loaded by name.
#define SF3_VK_GLOBAL(X) \
  X(vkCreateInstance)    \
  X(vkEnumerateInstanceExtensionProperties)
#define SF3_VK_INSTANCE(X)                     \
  X(vkDestroyInstance)                         \
  X(vkEnumeratePhysicalDevices)                \
  X(vkGetPhysicalDeviceProperties)             \
  X(vkGetPhysicalDeviceQueueFamilyProperties)  \
  X(vkGetPhysicalDeviceSurfaceSupportKHR)      \
  X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) \
  X(vkGetPhysicalDeviceSurfaceFormatsKHR)      \
  X(vkGetPhysicalDeviceMemoryProperties)       \
  X(vkGetPhysicalDeviceFormatProperties)       \
  X(vkGetPhysicalDeviceFeatures2)              \
  X(vkCreateDevice)                            \
  X(vkGetDeviceProcAddr)                       \
  SF3_VK_PLATFORM_SURFACE(X)                   \
  X(vkDestroySurfaceKHR)                       \
  X(vkGetPhysicalDeviceSurfacePresentModesKHR)
#ifdef _WIN32
#define SF3_VK_PLATFORM_SURFACE(X) X(vkCreateWin32SurfaceKHR)
#else
#define SF3_VK_PLATFORM_SURFACE(X) X(vkCreateXlibSurfaceKHR) X(vkCreateWaylandSurfaceKHR)
#endif
#define SF3_VK_DEVICE(X)      \
  X(vkGetDeviceQueue)         \
  X(vkCreateSwapchainKHR)     \
  X(vkDestroySwapchainKHR)    \
  X(vkGetSwapchainImagesKHR)  \
  X(vkAcquireNextImageKHR)    \
  X(vkQueuePresentKHR)        \
  X(vkQueueSubmit)            \
  X(vkCreateCommandPool)      \
  X(vkAllocateCommandBuffers) \
  X(vkBeginCommandBuffer)     \
  X(vkEndCommandBuffer)       \
  X(vkFreeCommandBuffers)     \
  X(vkQueueWaitIdle)          \
  X(vkCreateBuffer)           \
  X(vkDestroyBuffer)          \
  X(vkGetBufferMemoryRequirements) \
  X(vkCreateImage)            \
  X(vkDestroyImage)           \
  X(vkGetImageMemoryRequirements) \
  X(vkAllocateMemory)         \
  X(vkFreeMemory)             \
  X(vkBindBufferMemory)       \
  X(vkBindImageMemory)        \
  X(vkMapMemory)              \
  X(vkUnmapMemory)            \
  X(vkCmdPipelineBarrier)     \
  X(vkCmdCopyBufferToImage)     \
  X(vkCmdCopyImageToBuffer)     \
  X(vkCmdBlitImage)             \
  X(vkCmdResolveImage)          \
  X(vkCmdCopyImage)             \
  X(vkCmdClearAttachments)      \
  X(vkCmdClearColorImage)       \
  X(vkGetBufferDeviceAddress)   \
  X(vkCreateDescriptorSetLayout) \
  X(vkDestroyDescriptorSetLayout) \
  X(vkCreateDescriptorPool)     \
  X(vkDestroyDescriptorPool)    \
  X(vkAllocateDescriptorSets)   \
  X(vkUpdateDescriptorSets)     \
  X(vkCreatePipelineLayout)     \
  X(vkDestroyPipelineLayout)    \
  X(vkCreateGraphicsPipelines)  \
  X(vkDestroyPipeline)          \
  X(vkCmdBindPipeline)          \
  X(vkCmdBindDescriptorSets)    \
  X(vkCmdPushConstants)         \
  X(vkCmdBindVertexBuffers)     \
  X(vkCmdBindIndexBuffer)       \
  X(vkCmdDraw)                  \
  X(vkCmdDrawIndexed)           \
  X(vkCmdSetViewport)           \
  X(vkCmdSetScissor)   \
  X(vkCreateSampler)          \
  X(vkDestroySampler)         \
  X(vkCreateShaderModule)     \
  X(vkDestroyShaderModule)    \
  X(vkCreateRenderPass)       \
  X(vkDestroyRenderPass)      \
  X(vkCreateImageView)        \
  X(vkDestroyImageView)       \
  X(vkCreateFramebuffer)      \
  X(vkDestroyFramebuffer)     \
  X(vkCmdBeginRenderPass)     \
  X(vkCmdEndRenderPass)       \
  X(vkCreateSemaphore)        \
  X(vkDestroySemaphore)       \
  X(vkCreateFence)            \
  X(vkWaitForFences)          \
  X(vkResetFences)            \
  X(vkDeviceWaitIdle)

#define SF3_VK_DECLARE(name) PFN_##name name = nullptr;
struct Vk {
  PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr = nullptr;
  SF3_VK_GLOBAL(SF3_VK_DECLARE)
  SF3_VK_INSTANCE(SF3_VK_DECLARE)
  SF3_VK_DEVICE(SF3_VK_DECLARE)
};
#undef SF3_VK_DECLARE

constexpr uint32_t kFramesInFlight = 2;

struct Frame {
  VkCommandBuffer cmd = VK_NULL_HANDLE;
  VkSemaphore acquired = VK_NULL_HANDLE;
  VkFence done = VK_NULL_HANDLE;
  // The game frame's vertex and index data (step 5), host-visible and mapped: written once the
  // fence says the GPU is done with this frame's previous contents.
  VkBuffer geometry = VK_NULL_HANDLE;
  VkDeviceMemory geometry_memory = VK_NULL_HANDLE;
  uint8_t* geometry_mapped = nullptr;
  size_t geometry_capacity = 0;
  VkDeviceAddress geometry_address = 0;
};

// Where a captured draw's data sits in its frame's geometry buffer (for drawing in step 6).
struct GeometryDraw {
  std::vector<VkDeviceSize> stream_offsets;
  VkDeviceSize index_offset = 0;
  uint32_t index_count = 0;  // 0: not indexed
  bool index32 = false;
  VkDeviceSize vs_constants = 0, ps_constants = 0, shared = 0;  // offsets in the buffer
  bool uploaded = false;
};

// A vertex shader's inputs, from its SPIR-V: location and whether it reads integers.
struct ShaderInput {
  uint32_t location;
  bool integer;
};

// The pipeline a draw needs, as plain bytes (hashed, compared).
struct PipelineKey {
  VkShaderModule vs, ps;
  VkFormat colour, depth;
  uint32_t topology, blend, depth_control, cull, colour_mask;
  uint32_t binding_count;
  uint32_t strides[8];
  uint32_t attribute_count;
  struct Attribute {
    uint32_t location, binding, format, offset;
  } attributes[16];
  uint32_t samples;  // VkSampleCountFlagBits; 0 is one
};

// Draws ReXGlue's overlay frame (UISystem::DrawOverlays) into the current render pass.
struct Overlay : rex::IOverlayRenderer {
  VkCommandBuffer cmd = VK_NULL_HANDLE;
  void RenderOverlays(ImDrawData& draw_data) override;
};

// A game texture on the GPU (step 5): converted by sf3_native_textures.cpp, uploaded here.
struct GpuTexture {
  textures::HostTexture info;  // levels' data dropped after the upload
  VkImage image = VK_NULL_HANDLE;
  VkDeviceMemory memory = VK_NULL_HANDLE;
  VkImageView view = VK_NULL_HANDLE;
  VkDescriptorSet imgui = VK_NULL_HANDLE;  // for the texture viewer
  int32_t replaces = -1;  // in an upload batch: the texture whose image gets the new contents
  uint32_t heap = 0;      // index in the 2D texture heap (0: none, the dummy)
};

// An EDRAM surface as a host image (step 5: render targets without EDRAM). One per surface
// (EDRAM base, pitch, format), so what a pass leaves in it stays for the next pass that binds the
// same surface, as in EDRAM. Kept in VK_IMAGE_LAYOUT_GENERAL.
struct RenderTarget {
  draws::Surface surface;
  VkFormat format = VK_FORMAT_UNDEFINED;
  uint32_t width = 0, height = 0;
  VkImage image = VK_NULL_HANDLE;
  VkDeviceMemory memory = VK_NULL_HANDLE;
  VkImageView view = VK_NULL_HANDLE;
  VkRenderPass pass = VK_NULL_HANDLE;  // the image alone, loaded and stored: for clears
  VkFramebuffer framebuffer = VK_NULL_HANDLE;
  // With MSAA (sf3.battle_msaa): the image is multisampled, and resolves first average it into
  // this single-sampled copy, made on the first resolve.
  VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT;
  VkImage single = VK_NULL_HANDLE;
  VkDeviceMemory single_memory = VK_NULL_HANDLE;
  VkImageView single_view = VK_NULL_HANDLE;
};

// A resolve's destination texture, written by the GPU instead of read from guest memory. Kept in
// VK_IMAGE_LAYOUT_GENERAL.
struct ResolveTarget {
  uint32_t address = 0, format = 0;  // physical address and TextureFormat
  GpuTexture texture;
  // For showing it in the window: alpha read as one, as the display ignores the front buffer's.
  VkImageView opaque = VK_NULL_HANDLE;
  VkDescriptorSet opaque_imgui = VK_NULL_HANDLE;
  uint64_t resolves = 0;
};

// The texture viewer (SF3_NATIVE_TEXTURES=1): what the UI thread may draw.
struct ViewerEntry {
  ImTextureID id;
  uint32_t width, height;
  std::string description;
};

struct Renderer {
  rex::ui::IUISystem* ui = nullptr;
  rex::gpu::IGraphicsSystem* graphics = nullptr;
  rex::NativeWindow window;
  bool attached = false;
  bool failed = false;  // set once: the renderer gave up, frames only get counted
  bool ready = false;

  Vk vk;
  VkInstance instance = VK_NULL_HANDLE;
  VkSurfaceKHR surface = VK_NULL_HANDLE;
  VkPhysicalDevice physical = VK_NULL_HANDLE;
  VkDevice device = VK_NULL_HANDLE;
  uint32_t queue_family = 0;
  VkQueue queue = VK_NULL_HANDLE;
  VkCommandPool pool = VK_NULL_HANDLE;
  std::array<Frame, kFramesInFlight> frames{};
  uint32_t frame_index = 0;

  VkSwapchainKHR swapchain = VK_NULL_HANDLE;
  VkFormat format = VK_FORMAT_UNDEFINED;
  VkExtent2D extent{};
  std::vector<VkImage> images;
  std::vector<VkImageView> views;
  std::vector<VkFramebuffer> framebuffers;
  std::vector<VkSemaphore> rendered;  // one per swap chain image
  VkRenderPass render_pass = VK_NULL_HANDLE;
  bool resize = false;
  bool imgui_ready = false;
  bool imgui_failed = false;
  bool wireframe_on = false;
  bool can_draw = false;  // the device has what the translated shaders need
  // The video settings, as the emulated renderer reads them (ReadVideoSettings): the scale and
  // MSAA at start, VSync and the frame limit live.
  int32_t scale_x = 1, scale_y = 1;  // gpu.resolution_scale_x / _y: host pixels per guest pixel
  VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT;  // sf3.battle_msaa: 4x
  int32_t anisotropy = 3;       // gpu.anisotropic_override: -1 the game's, 0 off, 1-5 1x-16x
  float max_anisotropy = 0;     // the device's limit, 0 without samplerAnisotropy
  bool vsync = true;            // the swap chain's present mode: FIFO, else immediate or mailbox
  // The game's shaders as SPIR-V (cmake/sf3_shaders.cmake), by file name: <effect file>_<offset in
  // it>_<vs|ps>, as tools/xenos/translate.sh names them. Not drawn with yet (ROADMAP.md, step 6).
  std::map<std::string, VkShaderModule> shaders;
  std::vector<GpuTexture> textures;
  std::deque<RenderTarget> render_targets;  // a deque: pointers stay valid as it grows
  std::vector<ResolveTarget> resolve_targets;
  std::set<std::string> pass_shapes;  // each frame structure logged once
  // The bound surfaces, kept from frame to frame as the device keeps them.
  RenderTarget* bound_colour[4] = {};
  RenderTarget* bound_depth = nullptr;
  uint64_t pass_frames = 0, pass_clears = 0, pass_resolves = 0, pass_skipped = 0;
  VkSampler sampler = VK_NULL_HANDLE;  // linear, clamped: for the texture viewer
  int texture_failures = 0;
  std::mutex viewer_mutex;
  std::vector<ViewerEntry> viewer;
  std::vector<float> wireframe;  // x0 y0 x1 y1 in render-target pixels (SF3_NATIVE_WIREFRAME)
  // The newest game frame's draws and where they were uploaded.
  std::shared_ptr<draws::Frame> game_frame;
  bool game_frame_uploaded = true;
  std::vector<GeometryDraw> geometry_draws;
  // Drawing (step 6).
  std::map<uint64_t, std::string> shader_names;  // container hash -> shaders/ name
  std::map<std::string, std::vector<ShaderInput>> shader_inputs;  // vertex shaders' inputs
  VkDescriptorSetLayout heap_layouts[4] = {};  // 2D, 3D, cube textures; samplers
  VkDescriptorPool heap_pool = VK_NULL_HANDLE;
  VkDescriptorSet heaps[4] = {};
  VkPipelineLayout pipeline_layout = VK_NULL_HANDLE;
  uint32_t next_texture = 1;  // 0: the dummy
  std::unordered_map<uint64_t, uint32_t> texture_by_key;
  std::unordered_map<uint32_t, uint32_t> sampler_by_state;
  std::vector<VkSampler> samplers;
  GpuTexture dummy;  // 1x1 magenta: a texture the renderer does not have
  bool dummy_ready = false;
  VkBuffer zero_buffer = VK_NULL_HANDLE;  // inputs a declaration does not feed
  VkDeviceMemory zero_memory = VK_NULL_HANDLE;
  std::unordered_map<uint64_t, VkPipeline> pipelines;
  std::map<std::tuple<VkFormat, VkFormat, VkSampleCountFlagBits>, VkRenderPass> draw_passes;
  std::map<std::pair<const void*, const void*>, std::pair<VkFramebuffer, VkExtent2D>> draw_framebuffers;
  std::set<uint64_t> unknown_shaders;
  std::set<std::string> draw_problems;  // each kind logged once
  uint64_t drawn = 0, not_drawn = 0;
  uint64_t current_frame = 0;  // the game frame being recorded
  uint32_t front_address = 0;  // the frame's last full-screen resolve: what the window shows
  ImTextureID front_view = 0;
  // The display gamma pass: the front buffer through the game's gamma ramp, into this image,
  // which is what the window shows once the game has written a ramp.
  struct {
    VkImage image = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    VkImageView view = VK_NULL_HANDLE;
    VkFramebuffer framebuffer = VK_NULL_HANDLE;
    VkDescriptorSet imgui = VK_NULL_HANDLE;
    uint32_t width = 0, height = 0;
    VkDeviceSize ramp_offset = 0, shared_offset = 0;  // in the frame's geometry buffer
    bool have_ramp = false;
    bool drawn = false;  // the image holds a frame
    uint32_t heap = 0;   // in the 2D texture heap, for the FXAA pass to read
  } display;
  // The FXAA pass (gpu.xenos.swap_post_effect): the picture after the gamma, smoothed into this
  // image, which the window then shows.
  struct {
    VkImage image = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    VkImageView view = VK_NULL_HANDLE;
    VkFramebuffer framebuffer = VK_NULL_HANDLE;
    VkDescriptorSet imgui = VK_NULL_HANDLE;
    uint32_t width = 0, height = 0;
    VkDeviceSize constants_offset = 0, shared_offset = 0;  // in the frame's geometry buffer
    int mode = 0;        // 0 off, 1 FXAA, 2 FXAA (extreme); read now and then (Present)
    bool drawn = false;  // the image holds the newest frame
  } fxaa;
  uint64_t geometry_frames = 0, geometry_bytes = 0;
  Overlay overlay;

  uint64_t presented = 0;

  std::thread thread;
  std::mutex mutex;
  std::condition_variable wake;
  bool stop = false;
  uint64_t game_frames = 0;  // under mutex
  std::vector<std::string> gpu_names;  // under mutex: Vulkan's GPUs, for the launcher
};

Renderer g;

std::string SettingText(const char* name) {
  auto s = REX_SETTINGS().Find(name);
  return s && *s ? (*s)->GetText() : std::string();
}

bool Fail(const char* what, VkResult result = VK_SUCCESS) {
  REXLOG_ERROR("[sf3 native] {} failed ({}); frames are not drawn", what, static_cast<int>(result));
  g.failed = true;
  return false;
}

bool LoadLoader() {
#ifdef _WIN32
  // vulkan-1.dll: installed with every Vulkan driver, in System32.
  HMODULE lib = LoadLibraryW(L"vulkan-1.dll");
  if (!lib) return Fail("loading vulkan-1.dll");
  auto dlsym = [](HMODULE m, const char* name) { return reinterpret_cast<void*>(GetProcAddress(m, name)); };
#else
  void* lib = dlopen("libvulkan.so.1", RTLD_NOW | RTLD_LOCAL);
  if (!lib) lib = dlopen("libvulkan.so", RTLD_NOW | RTLD_LOCAL);
  if (!lib) return Fail("loading libvulkan.so.1");
#endif
  g.vk.vkGetInstanceProcAddr =
      reinterpret_cast<PFN_vkGetInstanceProcAddr>(dlsym(lib, "vkGetInstanceProcAddr"));
  if (!g.vk.vkGetInstanceProcAddr) return Fail("finding vkGetInstanceProcAddr");
#define SF3_VK_LOAD(name) \
  g.vk.name = reinterpret_cast<PFN_##name>(g.vk.vkGetInstanceProcAddr(nullptr, #name));
  SF3_VK_GLOBAL(SF3_VK_LOAD)
#undef SF3_VK_LOAD
  return g.vk.vkCreateInstance != nullptr || Fail("loading vkCreateInstance");
}

bool CreateInstance() {
#ifdef _WIN32
  const char* platform = VK_KHR_WIN32_SURFACE_EXTENSION_NAME;
#else
  const char* platform = g.window.type == rex::NativeWindow::Type::kWayland
                             ? VK_KHR_WAYLAND_SURFACE_EXTENSION_NAME
                             : VK_KHR_XLIB_SURFACE_EXTENSION_NAME;
#endif
  const char* extensions[] = {VK_KHR_SURFACE_EXTENSION_NAME, platform};
  VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
  app.pApplicationName = "sf3-recomp";
  app.pEngineName = "sf3 native";
  app.apiVersion = VK_API_VERSION_1_2;  // the translated shaders: buffer addresses, bindless
  VkInstanceCreateInfo info{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
  info.pApplicationInfo = &app;
  info.enabledExtensionCount = 2;
  info.ppEnabledExtensionNames = extensions;
  if (VkResult r = g.vk.vkCreateInstance(&info, nullptr, &g.instance); r != VK_SUCCESS)
    return Fail("vkCreateInstance", r);
#define SF3_VK_LOAD(name) \
  g.vk.name = reinterpret_cast<PFN_##name>(g.vk.vkGetInstanceProcAddr(g.instance, #name));
  SF3_VK_INSTANCE(SF3_VK_LOAD)
#undef SF3_VK_LOAD
  return true;
}

bool CreateSurface() {
  VkResult r = VK_ERROR_EXTENSION_NOT_PRESENT;
#ifdef _WIN32
  if (g.window.type == rex::NativeWindow::Type::kWin32 && g.vk.vkCreateWin32SurfaceKHR) {
    VkWin32SurfaceCreateInfoKHR info{VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR};
    info.hinstance = GetModuleHandleW(nullptr);
    info.hwnd = static_cast<HWND>(g.window.window);
    r = g.vk.vkCreateWin32SurfaceKHR(g.instance, &info, nullptr, &g.surface);
  }
#else
  if (g.window.type == rex::NativeWindow::Type::kWayland && g.vk.vkCreateWaylandSurfaceKHR) {
    VkWaylandSurfaceCreateInfoKHR info{VK_STRUCTURE_TYPE_WAYLAND_SURFACE_CREATE_INFO_KHR};
    info.display = static_cast<wl_display*>(g.window.display);
    info.surface = static_cast<wl_surface*>(g.window.window);
    r = g.vk.vkCreateWaylandSurfaceKHR(g.instance, &info, nullptr, &g.surface);
  } else if (g.window.type == rex::NativeWindow::Type::kX11 && g.vk.vkCreateXlibSurfaceKHR) {
    VkXlibSurfaceCreateInfoKHR info{VK_STRUCTURE_TYPE_XLIB_SURFACE_CREATE_INFO_KHR};
    info.dpy = static_cast<Display*>(g.window.display);
    info.window = static_cast<Window>(reinterpret_cast<uintptr_t>(g.window.window));
    r = g.vk.vkCreateXlibSurfaceKHR(g.instance, &info, nullptr, &g.surface);
  }
#endif
  return r == VK_SUCCESS || Fail("creating the window surface", r);
}

// The first device with a graphics queue that can present to the window, a discrete GPU first.
// gpu.vulkan.device (the index in Vulkan's list, -1 for automatic), as the emulated renderer reads
// it; automatic prefers a dedicated GPU, then an integrated one. A chosen GPU that is missing or
// cannot show the window falls back to automatic.
bool PickDevice() {
  uint32_t count = 0;
  g.vk.vkEnumeratePhysicalDevices(g.instance, &count, nullptr);
  std::vector<VkPhysicalDevice> devices(count);
  g.vk.vkEnumeratePhysicalDevices(g.instance, &count, devices.data());
  const std::string chosen_text = SettingText("gpu.vulkan.device");
  const int chosen = chosen_text.empty() ? -1 : std::atoi(chosen_text.c_str());
  std::vector<std::string> names;
  int best_score = -1;
  for (uint32_t i = 0; i < count; ++i) {
    const VkPhysicalDevice d = devices[i];
    VkPhysicalDeviceProperties props;
    g.vk.vkGetPhysicalDeviceProperties(d, &props);
    names.push_back(props.deviceName);
    uint32_t qcount = 0;
    g.vk.vkGetPhysicalDeviceQueueFamilyProperties(d, &qcount, nullptr);
    std::vector<VkQueueFamilyProperties> queues(qcount);
    g.vk.vkGetPhysicalDeviceQueueFamilyProperties(d, &qcount, queues.data());
    for (uint32_t q = 0; q < qcount; ++q) {
      VkBool32 present = VK_FALSE;
      g.vk.vkGetPhysicalDeviceSurfaceSupportKHR(d, q, g.surface, &present);
      if (!(queues[q].queueFlags & VK_QUEUE_GRAPHICS_BIT) || !present) continue;
      int score = props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU     ? 3
                  : props.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU ? 2
                                                                                : 1;
      if (int(i) == chosen) score = 100;  // the player's choice wins
      if (score > best_score) {
        best_score = score;
        g.physical = d;
        g.queue_family = q;
      }
      break;
    }
  }
  {
    std::lock_guard lock(g.mutex);
    g.gpu_names = names;
  }
  if (!g.physical) return Fail("finding a GPU that can present to the window");
  VkPhysicalDeviceProperties props;
  g.vk.vkGetPhysicalDeviceProperties(g.physical, &props);
  if (chosen >= 0 && best_score != 100)
    REXLOG_WARN("[sf3 native] gpu.vulkan.device {} {}: picked automatically", chosen,
                chosen < int(count) ? "cannot show the window" : "does not exist");
  REXLOG_INFO("[sf3 native] GPU: {} (Vulkan {}.{}; {} of {}, {})", props.deviceName,
              VK_API_VERSION_MAJOR(props.apiVersion), VK_API_VERSION_MINOR(props.apiVersion),
              std::find(devices.begin(), devices.end(), g.physical) - devices.begin(), count,
              best_score == 100 ? "chosen" : "automatic");
  return true;
}

bool CreateDevice() {
  float priority = 1.0f;
  VkDeviceQueueCreateInfo queue{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
  queue.queueFamilyIndex = g.queue_family;
  queue.queueCount = 1;
  queue.pQueuePriorities = &priority;
  const char* extensions[] = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
  // What the translated shaders use (XenosRecomp's interface): constants read through buffer
  // addresses (64-bit integers), bindless texture and sampler arrays updated while in use.
  VkPhysicalDeviceVulkan12Features have12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
  VkPhysicalDeviceFeatures2 have{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
  have.pNext = &have12;
  g.vk.vkGetPhysicalDeviceFeatures2(g.physical, &have);
  VkPhysicalDeviceVulkan12Features want12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
  want12.bufferDeviceAddress = have12.bufferDeviceAddress;
  want12.descriptorIndexing = have12.descriptorIndexing;
  want12.runtimeDescriptorArray = have12.runtimeDescriptorArray;
  want12.descriptorBindingPartiallyBound = have12.descriptorBindingPartiallyBound;
  want12.descriptorBindingSampledImageUpdateAfterBind =
      have12.descriptorBindingSampledImageUpdateAfterBind;
  want12.descriptorBindingUpdateUnusedWhilePending = have12.descriptorBindingUpdateUnusedWhilePending;
  want12.shaderSampledImageArrayNonUniformIndexing = have12.shaderSampledImageArrayNonUniformIndexing;
  VkPhysicalDeviceFeatures2 want{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
  want.pNext = &want12;
  want.features.shaderInt64 = have.features.shaderInt64;
  want.features.independentBlend = have.features.independentBlend;
  want.features.samplerAnisotropy = have.features.samplerAnisotropy;
  if (have.features.samplerAnisotropy) {
    VkPhysicalDeviceProperties props;
    g.vk.vkGetPhysicalDeviceProperties(g.physical, &props);
    g.max_anisotropy = props.limits.maxSamplerAnisotropy;
  }
  g.can_draw = have12.bufferDeviceAddress && have12.runtimeDescriptorArray &&
               have12.descriptorBindingPartiallyBound &&
               have12.descriptorBindingSampledImageUpdateAfterBind &&
               have12.descriptorBindingUpdateUnusedWhilePending && have.features.shaderInt64;
  if (!g.can_draw)
    REXLOG_WARN("[sf3 native] the GPU lacks a feature the translated shaders need: no draws");
  VkDeviceCreateInfo info{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
  info.pNext = &want;
  info.queueCreateInfoCount = 1;
  info.pQueueCreateInfos = &queue;
  info.enabledExtensionCount = 1;
  info.ppEnabledExtensionNames = extensions;
  if (VkResult r = g.vk.vkCreateDevice(g.physical, &info, nullptr, &g.device); r != VK_SUCCESS)
    return Fail("vkCreateDevice", r);
#define SF3_VK_LOAD(name) \
  g.vk.name = reinterpret_cast<PFN_##name>(g.vk.vkGetDeviceProcAddr(g.device, #name));
  SF3_VK_DEVICE(SF3_VK_LOAD)
#undef SF3_VK_LOAD
  g.vk.vkGetDeviceQueue(g.device, g.queue_family, 0, &g.queue);

  VkCommandPoolCreateInfo pool{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
  pool.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
  pool.queueFamilyIndex = g.queue_family;
  if (VkResult r = g.vk.vkCreateCommandPool(g.device, &pool, nullptr, &g.pool); r != VK_SUCCESS)
    return Fail("vkCreateCommandPool", r);
  for (Frame& f : g.frames) {
    VkCommandBufferAllocateInfo alloc{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    alloc.commandPool = g.pool;
    alloc.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    alloc.commandBufferCount = 1;
    VkSemaphoreCreateInfo sem{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    VkFenceCreateInfo fence{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    fence.flags = VK_FENCE_CREATE_SIGNALED_BIT;
    if (g.vk.vkAllocateCommandBuffers(g.device, &alloc, &f.cmd) != VK_SUCCESS ||
        g.vk.vkCreateSemaphore(g.device, &sem, nullptr, &f.acquired) != VK_SUCCESS ||
        g.vk.vkCreateFence(g.device, &fence, nullptr, &f.done) != VK_SUCCESS)
      return Fail("creating the frame objects");
  }
  return true;
}

// The window's size in pixels, for surfaces that leave it to the swap chain (Wayland).
VkExtent2D WindowExtent() {
  int w = 1280, h = 720;
  if (auto* sdl = static_cast<SDL_Window*>(g.window.sdl)) SDL_GetWindowSizeInPixels(sdl, &w, &h);
  return {static_cast<uint32_t>(std::max(w, 1)), static_cast<uint32_t>(std::max(h, 1))};
}

// One colour attachment: cleared, drawn, then presented.
bool CreateRenderPass() {
  VkAttachmentDescription colour{};
  colour.format = g.format;
  colour.samples = VK_SAMPLE_COUNT_1_BIT;
  colour.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
  colour.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
  colour.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
  colour.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
  colour.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  colour.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
  VkAttachmentReference ref{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
  VkSubpassDescription subpass{};
  subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
  subpass.colorAttachmentCount = 1;
  subpass.pColorAttachments = &ref;
  // The image comes from the acquire semaphore, waited on at the colour output stage.
  VkSubpassDependency dependency{};
  dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
  dependency.dstSubpass = 0;
  dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
  dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
  dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
  VkRenderPassCreateInfo info{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
  info.attachmentCount = 1;
  info.pAttachments = &colour;
  info.subpassCount = 1;
  info.pSubpasses = &subpass;
  info.dependencyCount = 1;
  info.pDependencies = &dependency;
  if (VkResult r = g.vk.vkCreateRenderPass(g.device, &info, nullptr, &g.render_pass);
      r != VK_SUCCESS)
    return Fail("vkCreateRenderPass", r);
  return true;
}

// gpu.vsync: FIFO (always supported) waits for the display; without VSync, immediate (may tear),
// else mailbox, else FIFO, as ReXGlue's presenter picks. The game's own pace follows gpu.vsync
// already: the null driver's vblank interrupt comes every millisecond without it.
VkPresentModeKHR PresentMode() {
  if (g.vsync) return VK_PRESENT_MODE_FIFO_KHR;
  uint32_t count = 0;
  g.vk.vkGetPhysicalDeviceSurfacePresentModesKHR(g.physical, g.surface, &count, nullptr);
  std::vector<VkPresentModeKHR> modes(count);
  g.vk.vkGetPhysicalDeviceSurfacePresentModesKHR(g.physical, g.surface, &count, modes.data());
  for (VkPresentModeKHR want : {VK_PRESENT_MODE_IMMEDIATE_KHR, VK_PRESENT_MODE_MAILBOX_KHR})
    if (std::find(modes.begin(), modes.end(), want) != modes.end()) return want;
  return VK_PRESENT_MODE_FIFO_KHR;
}

bool CreateSwapchain() {
  VkSurfaceCapabilitiesKHR caps;
  if (VkResult r = g.vk.vkGetPhysicalDeviceSurfaceCapabilitiesKHR(g.physical, g.surface, &caps);
      r != VK_SUCCESS)
    return Fail("reading the surface capabilities", r);
  VkExtent2D extent = caps.currentExtent;
  if (extent.width == UINT32_MAX) {
    extent = WindowExtent();
    extent.width = std::clamp(extent.width, caps.minImageExtent.width, caps.maxImageExtent.width);
    extent.height =
        std::clamp(extent.height, caps.minImageExtent.height, caps.maxImageExtent.height);
  }
  if (extent.width == 0 || extent.height == 0) return false;  // minimized: try next frame
  if (!(caps.supportedUsageFlags & VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT))
    return Fail("a swap chain that can be drawn to");

  if (g.format == VK_FORMAT_UNDEFINED) {
    uint32_t count = 0;
    g.vk.vkGetPhysicalDeviceSurfaceFormatsKHR(g.physical, g.surface, &count, nullptr);
    std::vector<VkSurfaceFormatKHR> formats(count);
    g.vk.vkGetPhysicalDeviceSurfaceFormatsKHR(g.physical, g.surface, &count, formats.data());
    if (formats.empty()) return Fail("finding a surface format");
    g.format = formats[0].format;
    for (const VkSurfaceFormatKHR& f : formats) {
      if (f.format == VK_FORMAT_B8G8R8A8_UNORM || f.format == VK_FORMAT_R8G8B8A8_UNORM) {
        g.format = f.format;
        break;
      }
    }
  }
  if (!g.render_pass && !CreateRenderPass()) return false;

  uint32_t image_count = std::max(caps.minImageCount, 3u);
  if (caps.maxImageCount) image_count = std::min(image_count, caps.maxImageCount);
  VkSwapchainKHR old = g.swapchain;
  VkSwapchainCreateInfoKHR info{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
  info.surface = g.surface;
  info.minImageCount = image_count;
  info.imageFormat = g.format;
  info.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
  info.imageExtent = extent;
  info.imageArrayLayers = 1;
  info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
  info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
  info.preTransform = caps.currentTransform;
  info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
  info.presentMode = PresentMode();
  info.clipped = VK_TRUE;
  info.oldSwapchain = old;
  if (VkResult r = g.vk.vkCreateSwapchainKHR(g.device, &info, nullptr, &g.swapchain);
      r != VK_SUCCESS)
    return Fail("vkCreateSwapchainKHR", r);
  if (old) {
    g.vk.vkDeviceWaitIdle(g.device);
    g.vk.vkDestroySwapchainKHR(g.device, old, nullptr);
  }
  for (VkSemaphore s : g.rendered) g.vk.vkDestroySemaphore(g.device, s, nullptr);
  for (VkFramebuffer fb : g.framebuffers) g.vk.vkDestroyFramebuffer(g.device, fb, nullptr);
  for (VkImageView v : g.views) g.vk.vkDestroyImageView(g.device, v, nullptr);
  g.framebuffers.clear();
  g.views.clear();

  uint32_t count = 0;
  g.vk.vkGetSwapchainImagesKHR(g.device, g.swapchain, &count, nullptr);
  g.images.resize(count);
  g.vk.vkGetSwapchainImagesKHR(g.device, g.swapchain, &count, g.images.data());
  g.rendered.assign(count, VK_NULL_HANDLE);
  for (VkSemaphore& s : g.rendered) {
    VkSemaphoreCreateInfo sem{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    g.vk.vkCreateSemaphore(g.device, &sem, nullptr, &s);
  }
  for (VkImage image : g.images) {
    VkImageViewCreateInfo view{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    view.image = image;
    view.viewType = VK_IMAGE_VIEW_TYPE_2D;
    view.format = g.format;
    view.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    VkImageView v = VK_NULL_HANDLE;
    if (g.vk.vkCreateImageView(g.device, &view, nullptr, &v) != VK_SUCCESS)
      return Fail("creating the swap chain image views");
    g.views.push_back(v);
    VkFramebufferCreateInfo fb{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
    fb.renderPass = g.render_pass;
    fb.attachmentCount = 1;
    fb.pAttachments = &v;
    fb.width = extent.width;
    fb.height = extent.height;
    fb.layers = 1;
    VkFramebuffer framebuffer = VK_NULL_HANDLE;
    if (g.vk.vkCreateFramebuffer(g.device, &fb, nullptr, &framebuffer) != VK_SUCCESS)
      return Fail("creating the framebuffers");
    g.framebuffers.push_back(framebuffer);
  }
  if (g.imgui_ready) ImGui_ImplVulkan_SetMinImageCount(std::max(2u, image_count));
  g.extent = extent;
  g.resize = false;
  REXLOG_INFO("[sf3 native] swap chain {}x{}, {} images, format {}, {}", extent.width,
              extent.height, count, static_cast<int>(g.format),
              info.presentMode == VK_PRESENT_MODE_FIFO_KHR ? "VSync" : "no VSync");
  return true;
}

// Loads shaders/*.spv from next to the executable into shader modules, which also has the driver
// check each one. A missing folder is not an error: the build skips the shaders when the effect
// files, XenosRecomp or DXC are missing (cmake/sf3_shaders.cmake), and nothing draws with them yet.
// A release's game gets them from spectralforce3 --prepare, which builds them from the disc.
std::vector<ShaderInput> ReflectInputs(const std::vector<uint32_t>& code);

void LoadShaders() {
  std::error_code ec;
  const std::filesystem::path dir = rex::platform::GetExecutableFolder() / "shaders";
  if (!std::filesystem::is_directory(dir, ec)) {
    REXLOG_WARN("[sf3 native] no shaders folder next to the executable: built without the game's "
                "effect files (cmake/sf3_shaders.cmake, or spectralforce3 --prepare in a release)");
    return;
  }
  int vertex = 0, pixel = 0, bad = 0;
  for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
    if (entry.path().extension() != ".spv") continue;
    const std::string name = entry.path().stem().string();
    std::ifstream file(entry.path(), std::ios::binary);
    std::vector<char> bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    std::vector<uint32_t> code(bytes.size() / 4);
    std::memcpy(code.data(), bytes.data(), code.size() * 4);
    VkShaderModuleCreateInfo info{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    info.codeSize = code.size() * 4;
    info.pCode = code.data();
    VkShaderModule module = VK_NULL_HANDLE;
    VkResult r = VK_ERROR_INITIALIZATION_FAILED;
    if (bytes.size() >= 20 && bytes.size() % 4 == 0 && code[0] == 0x07230203)  // SPIR-V magic
      r = g.vk.vkCreateShaderModule(g.device, &info, nullptr, &module);
    if (r != VK_SUCCESS) {
      ++bad;
      REXLOG_ERROR("[sf3 native] shader {} did not load ({})", name, static_cast<int>(r));
      continue;
    }
    g.shaders[name] = module;
    if (name.ends_with("_vs")) g.shader_inputs[name] = ReflectInputs(code);
    (name.ends_with("_vs") ? vertex : pixel)++;
  }
  // index.tsv (shader build): each translated shader's name and its container's hash.
  std::ifstream index(dir / "index.tsv");
  std::string line;
  while (std::getline(index, line)) {
    const size_t tab = line.find('\t');
    if (tab == std::string::npos) continue;
    g.shader_names[std::stoull(line.substr(tab + 1), nullptr, 16)] = line.substr(0, tab);
  }
  REXLOG_INFO("[sf3 native] {} shaders loaded ({} vertex, {} pixel), {} failed", g.shaders.size(),
              vertex, pixel, bad);
}

VkFormat ToVk(textures::HostFormat f) {
  using H = textures::HostFormat;
  switch (f) {
    case H::kRGBA8: return VK_FORMAT_R8G8B8A8_UNORM;
    case H::kR8: return VK_FORMAT_R8_UNORM;
    case H::kR5G6B5: return VK_FORMAT_R5G6B5_UNORM_PACK16;
    case H::kRGBA4: return VK_FORMAT_R4G4B4A4_UNORM_PACK16;
    case H::kA1RGB5: return VK_FORMAT_A1R5G5B5_UNORM_PACK16;
    case H::kBC1: return VK_FORMAT_BC1_RGBA_UNORM_BLOCK;
    case H::kBC2: return VK_FORMAT_BC2_UNORM_BLOCK;
    case H::kBC3: return VK_FORMAT_BC3_UNORM_BLOCK;
    case H::kBC5: return VK_FORMAT_BC5_UNORM_BLOCK;
  }
  return VK_FORMAT_UNDEFINED;
}

VkComponentSwizzle ToVk(uint8_t s) {
  static constexpr VkComponentSwizzle kMap[6] = {
      VK_COMPONENT_SWIZZLE_R, VK_COMPONENT_SWIZZLE_G,    VK_COMPONENT_SWIZZLE_B,
      VK_COMPONENT_SWIZZLE_A, VK_COMPONENT_SWIZZLE_ZERO, VK_COMPONENT_SWIZZLE_ONE};
  return kMap[s < 6 ? s : 4];
}

bool FindMemory(uint32_t type_bits, VkMemoryPropertyFlags want, uint32_t* index) {
  VkPhysicalDeviceMemoryProperties props;
  g.vk.vkGetPhysicalDeviceMemoryProperties(g.physical, &props);
  for (uint32_t i = 0; i < props.memoryTypeCount; ++i) {
    if ((type_bits & (1u << i)) && (props.memoryTypes[i].propertyFlags & want) == want) {
      *index = i;
      return true;
    }
  }
  return false;
}

void ImageBarrier(VkCommandBuffer cmd, VkImage image, uint32_t levels, VkImageLayout from,
                  VkImageLayout to, VkAccessFlags src_access, VkAccessFlags dst_access,
                  VkPipelineStageFlags src_stage, VkPipelineStageFlags dst_stage) {
  VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
  b.srcAccessMask = src_access;
  b.dstAccessMask = dst_access;
  b.oldLayout = from;
  b.newLayout = to;
  b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  b.image = image;
  b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, levels, 0, 1};
  g.vk.vkCmdPipelineBarrier(cmd, src_stage, dst_stage, 0, 0, nullptr, 0, nullptr, 1, &b);
}

// Makes the image, its memory and its view for a converted texture; the data comes later.
bool CreateTextureImage(GpuTexture& t) {
  const VkFormat format = ToVk(t.info.format);
  VkFormatProperties props;
  g.vk.vkGetPhysicalDeviceFormatProperties(g.physical, format, &props);
  if (!(props.optimalTilingFeatures & VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT)) {
    REXLOG_WARN("[sf3 native] the GPU cannot sample format {} ({})", static_cast<int>(format),
                t.info.description);
    return false;
  }
  VkImageCreateInfo image{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
  image.imageType = VK_IMAGE_TYPE_2D;
  image.format = format;
  image.extent = {t.info.width, t.info.height, 1};
  image.mipLevels = static_cast<uint32_t>(t.info.levels.size());
  image.arrayLayers = 1;
  image.samples = VK_SAMPLE_COUNT_1_BIT;
  image.tiling = VK_IMAGE_TILING_OPTIMAL;
  image.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
  image.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  if (g.vk.vkCreateImage(g.device, &image, nullptr, &t.image) != VK_SUCCESS) return false;
  VkMemoryRequirements req;
  g.vk.vkGetImageMemoryRequirements(g.device, t.image, &req);
  VkMemoryAllocateInfo alloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
  alloc.allocationSize = req.size;
  if (!FindMemory(req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, &alloc.memoryTypeIndex) ||
      g.vk.vkAllocateMemory(g.device, &alloc, nullptr, &t.memory) != VK_SUCCESS ||
      g.vk.vkBindImageMemory(g.device, t.image, t.memory, 0) != VK_SUCCESS)
    return false;
  VkImageViewCreateInfo view{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
  view.image = t.image;
  view.viewType = VK_IMAGE_VIEW_TYPE_2D;
  view.format = format;
  view.components = {ToVk(t.info.swizzle[0]), ToVk(t.info.swizzle[1]), ToVk(t.info.swizzle[2]),
                     ToVk(t.info.swizzle[3])};
  view.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, image.mipLevels, 0, 1};
  return g.vk.vkCreateImageView(g.device, &view, nullptr, &t.view) == VK_SUCCESS;
}

void DestroyTexture(GpuTexture& t) {
  if (t.view) g.vk.vkDestroyImageView(g.device, t.view, nullptr);
  if (t.image) g.vk.vkDestroyImage(g.device, t.image, nullptr);
  if (t.memory) g.vk.vkFreeMemory(g.device, t.memory, nullptr);
  t = {};
}

// The bindless texture heap (step 6, below), which textures and resolve targets go into.
constexpr uint32_t kTextureHeap = 4096, kSmallHeap = 16, kSamplerHeap = 256;
constexpr VkDeviceSize kSharedBytes = 288;

void WriteTextureDescriptor(uint32_t index, VkImageView view, VkImageLayout layout) {
  if (!g.heaps[0] || index >= kTextureHeap) return;
  VkDescriptorImageInfo image{VK_NULL_HANDLE, view, layout};
  VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
  w.dstSet = g.heaps[0];
  w.dstArrayElement = index;
  w.descriptorCount = 1;
  w.descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
  w.pImageInfo = &image;
  g.vk.vkUpdateDescriptorSets(g.device, 1, &w, 0, nullptr);
}

// --- Render targets and resolves (step 5) ---

VkFormat ColourTargetFormat(uint32_t format) {
  switch (format) {  // ColorRenderTargetFormat
    case 0: case 1: return VK_FORMAT_R8G8B8A8_UNORM;  // k_8_8_8_8 (_GAMMA)
    case 2: case 10: return VK_FORMAT_A2B10G10R10_UNORM_PACK32;
    case 3: case 7: case 12: return VK_FORMAT_R16G16B16A16_SFLOAT;
    case 4: return VK_FORMAT_R16G16_SNORM;
    case 5: return VK_FORMAT_R16G16B16A16_SNORM;
    case 6: return VK_FORMAT_R16G16_SFLOAT;
    case 14: return VK_FORMAT_R32_SFLOAT;
    case 15: return VK_FORMAT_R32G32_SFLOAT;
    default: return VK_FORMAT_UNDEFINED;
  }
}

bool Supports(VkFormat format, VkFormatFeatureFlags features) {
  VkFormatProperties props;
  g.vk.vkGetPhysicalDeviceFormatProperties(g.physical, format, &props);
  return (props.optimalTilingFeatures & features) == features;
}

VkFormat DepthTargetFormat(uint32_t format) {
  if (format == 0 && Supports(VK_FORMAT_D24_UNORM_S8_UINT,
                              VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT))
    return VK_FORMAT_D24_UNORM_S8_UINT;
  return VK_FORMAT_D32_SFLOAT_S8_UINT;  // D24FS8, or no D24S8 on this GPU
}

// A resolve destination's TextureFormat as a host format (UNDEFINED: not done yet).
VkFormat ResolveFormat(uint32_t format) {
  switch (format) {
    case 2: return VK_FORMAT_R8_UNORM;                  // k_8
    case 4: return VK_FORMAT_R5G6B5_UNORM_PACK16;       // k_5_6_5
    case 6: return VK_FORMAT_R8G8B8A8_UNORM;            // k_8_8_8_8
    case 7: return VK_FORMAT_A2B10G10R10_UNORM_PACK32;  // k_2_10_10_10
    case 10: return VK_FORMAT_R8G8_UNORM;               // k_8_8
    case 31: return VK_FORMAT_R16G16_SFLOAT;            // k_16_16_FLOAT
    case 32: return VK_FORMAT_R16G16B16A16_SFLOAT;      // k_16_16_16_16_FLOAT
    case 36: return VK_FORMAT_R32_SFLOAT;               // k_32_FLOAT
    case 37: return VK_FORMAT_R32G32_SFLOAT;            // k_32_32_FLOAT
    default: return VK_FORMAT_UNDEFINED;
  }
}

bool CreateImage(VkFormat format, uint32_t width, uint32_t height, VkImageUsageFlags usage,
                 VkImageAspectFlags aspect, VkImage* image, VkDeviceMemory* memory,
                 VkImageView* view, VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT) {
  VkImageCreateInfo info{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
  info.imageType = VK_IMAGE_TYPE_2D;
  info.format = format;
  info.extent = {width, height, 1};
  info.mipLevels = 1;
  info.arrayLayers = 1;
  info.samples = samples;
  info.tiling = VK_IMAGE_TILING_OPTIMAL;
  info.usage = usage;
  info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  if (g.vk.vkCreateImage(g.device, &info, nullptr, image) != VK_SUCCESS) return false;
  VkMemoryRequirements req;
  g.vk.vkGetImageMemoryRequirements(g.device, *image, &req);
  VkMemoryAllocateInfo alloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
  alloc.allocationSize = req.size;
  if (!FindMemory(req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, &alloc.memoryTypeIndex) ||
      g.vk.vkAllocateMemory(g.device, &alloc, nullptr, memory) != VK_SUCCESS ||
      g.vk.vkBindImageMemory(g.device, *image, *memory, 0) != VK_SUCCESS)
    return false;
  VkImageViewCreateInfo v{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
  v.image = *image;
  v.viewType = VK_IMAGE_VIEW_TYPE_2D;
  v.format = format;
  v.subresourceRange = {aspect, 0, 1, 0, 1};
  return g.vk.vkCreateImageView(g.device, &v, nullptr, view) == VK_SUCCESS;
}

// Every earlier command's writes visible to every later command: the passes are a few dozen
// small operations a frame, so one kind of barrier between them all is enough.
void FullBarrier(VkCommandBuffer cmd) {
  VkMemoryBarrier b{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
  b.srcAccessMask = VK_ACCESS_MEMORY_WRITE_BIT;
  b.dstAccessMask = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT;
  g.vk.vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
                            VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 1, &b, 0, nullptr, 0, nullptr);
}

void ToGeneral(VkCommandBuffer cmd, VkImage image, VkImageAspectFlags aspect) {
  VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
  b.dstAccessMask = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT;
  b.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  b.newLayout = VK_IMAGE_LAYOUT_GENERAL;
  b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  b.image = image;
  b.subresourceRange = {aspect, 0, 1, 0, 1};
  g.vk.vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                            VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 0, nullptr, 0, nullptr, 1, &b);
}

void DestroyRenderTarget(RenderTarget& rt) {
  if (rt.framebuffer) g.vk.vkDestroyFramebuffer(g.device, rt.framebuffer, nullptr);
  if (rt.pass) g.vk.vkDestroyRenderPass(g.device, rt.pass, nullptr);
  if (rt.view) g.vk.vkDestroyImageView(g.device, rt.view, nullptr);
  if (rt.image) g.vk.vkDestroyImage(g.device, rt.image, nullptr);
  if (rt.memory) g.vk.vkFreeMemory(g.device, rt.memory, nullptr);
  if (rt.single_view) g.vk.vkDestroyImageView(g.device, rt.single_view, nullptr);
  if (rt.single) g.vk.vkDestroyImage(g.device, rt.single, nullptr);
  if (rt.single_memory) g.vk.vkFreeMemory(g.device, rt.single_memory, nullptr);
  rt = {};
}

// The host image of an EDRAM surface, made on first use: as wide as the surface's pitch and as
// tall as the EDRAM from its base can hold (2048 rows at most; 1280-pixel 32-bit surfaces take
// 16 tiles a row of 16 pixels), times the resolution scale. With MSAA, surfaces as wide as the
// screen (the scene, its depth, the UI) are multisampled, capped at 1024 rows (the game draws
// 720), and the smaller ones (shadow map, bloom) are not.
RenderTarget* GetRenderTarget(VkCommandBuffer cmd, const draws::Surface& s) {
  for (RenderTarget& rt : g.render_targets)
    if (rt.surface == s) return rt.image ? &rt : nullptr;
  RenderTarget rt;
  rt.surface = s;
  rt.format = s.depth ? DepthTargetFormat(s.format) : ColourTargetFormat(s.format);
  const bool wide = !s.depth && (s.format == 5 || s.format == 7 || s.format == 15);
  const uint32_t tiles_per_row = std::max(1u, (s.pitch + 79) / 80) * (wide ? 2 : 1);
  rt.width = std::clamp(s.pitch, 1u, 8192u);
  rt.height = std::clamp(s.edram < 2048 ? (2048 - s.edram) / tiles_per_row * 16 : 0u, 16u, 2048u);
  if (g.samples != VK_SAMPLE_COUNT_1_BIT && s.pitch >= 1280) {
    rt.samples = g.samples;
    rt.height = std::min(rt.height, 1024u);
  }
  rt.width *= uint32_t(g.scale_x);
  rt.height *= uint32_t(g.scale_y);
  const VkImageAspectFlags aspect =
      s.depth ? VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT : VK_IMAGE_ASPECT_COLOR_BIT;
  bool ok = rt.format != VK_FORMAT_UNDEFINED && s.pitch > 0;
  if (ok) {
    const VkImageUsageFlags usage =
        VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT |
        (s.depth ? VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT
                 : VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
                       (rt.samples == VK_SAMPLE_COUNT_1_BIT ? VK_IMAGE_USAGE_SAMPLED_BIT : 0));
    VkImageAspectFlags view_aspect = aspect;
    ok = CreateImage(rt.format, rt.width, rt.height, usage, view_aspect, &rt.image, &rt.memory,
                     &rt.view, rt.samples);
  }
  if (ok) {
    VkAttachmentDescription a{};
    a.format = rt.format;
    a.samples = rt.samples;
    a.loadOp = a.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
    a.storeOp = a.stencilStoreOp = VK_ATTACHMENT_STORE_OP_STORE;
    a.initialLayout = a.finalLayout = VK_IMAGE_LAYOUT_GENERAL;
    VkAttachmentReference ref{0, VK_IMAGE_LAYOUT_GENERAL};
    VkSubpassDescription sub{};
    sub.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    if (s.depth) {
      sub.pDepthStencilAttachment = &ref;
    } else {
      sub.colorAttachmentCount = 1;
      sub.pColorAttachments = &ref;
    }
    VkRenderPassCreateInfo info{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
    info.attachmentCount = 1;
    info.pAttachments = &a;
    info.subpassCount = 1;
    info.pSubpasses = &sub;
    ok = g.vk.vkCreateRenderPass(g.device, &info, nullptr, &rt.pass) == VK_SUCCESS;
  }
  if (ok) {
    VkFramebufferCreateInfo fb{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
    fb.renderPass = rt.pass;
    fb.attachmentCount = 1;
    fb.pAttachments = &rt.view;
    fb.width = rt.width;
    fb.height = rt.height;
    fb.layers = 1;
    ok = g.vk.vkCreateFramebuffer(g.device, &fb, nullptr, &rt.framebuffer) == VK_SUCCESS;
  }
  REXLOG_INFO("[sf3 native] render target: {} format {} at EDRAM tile {}, pitch {}{}: {}x{} "
              "host format {}{}{}",
              s.depth ? "depth" : "colour", s.format, s.edram, s.pitch,
              s.msaa ? std::format(", game MSAA {} (drawn without)", 1 << s.msaa) : "", rt.width,
              rt.height, static_cast<int>(rt.format),
              rt.samples != VK_SAMPLE_COUNT_1_BIT ? std::format(", {}x MSAA", int(rt.samples)) : "",
              ok ? "" : ": FAILED");
  if (!ok) {
    DestroyRenderTarget(rt);
    rt.surface = s;  // remembered, so it fails once
    g.render_targets.push_back(rt);
    return nullptr;
  }
  ToGeneral(cmd, rt.image, aspect);
  g.render_targets.push_back(rt);
  return &g.render_targets.back();
}

// Clears part of a render target (a null rect: all of it).
void ClearTarget(VkCommandBuffer cmd, RenderTarget& rt, const draws::Rect* rect,
                 const float* colour, bool depth, bool stencil, float z, uint32_t s) {
  int32_t x1 = 0, y1 = 0, x2 = int32_t(rt.width), y2 = int32_t(rt.height);
  if (rect) {  // guest pixels
    x1 = std::clamp(rect->x1 * g.scale_x, 0, x2);
    y1 = std::clamp(rect->y1 * g.scale_y, 0, y2);
    x2 = std::clamp(rect->x2 * g.scale_x, x1, x2);
    y2 = std::clamp(rect->y2 * g.scale_y, y1, y2);
  }
  if (x2 <= x1 || y2 <= y1) return;
  VkClearAttachment a{};
  if (rt.surface.depth) {
    a.aspectMask = (depth ? VK_IMAGE_ASPECT_DEPTH_BIT : 0) | (stencil ? VK_IMAGE_ASPECT_STENCIL_BIT : 0);
    if (!a.aspectMask) return;
    a.clearValue.depthStencil = {std::clamp(z, 0.0f, 1.0f), s};
  } else {
    a.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    std::memcpy(a.clearValue.color.float32, colour, 16);
  }
  VkClearRect r{};
  r.rect = {{x1, y1}, {uint32_t(x2 - x1), uint32_t(y2 - y1)}};
  r.layerCount = 1;
  VkRenderPassBeginInfo begin{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
  begin.renderPass = rt.pass;
  begin.framebuffer = rt.framebuffer;
  begin.renderArea.extent = {rt.width, rt.height};
  FullBarrier(cmd);
  g.vk.vkCmdBeginRenderPass(cmd, &begin, VK_SUBPASS_CONTENTS_INLINE);
  g.vk.vkCmdClearAttachments(cmd, 1, &a, 1, &r);
  g.vk.vkCmdEndRenderPass(cmd);
  ++g.pass_clears;
}

// The image a resolve writes for a texture address, remade when its size or format changes.
ResolveTarget* GetResolveTarget(VkCommandBuffer cmd, const draws::Event& e) {
  const VkFormat format = ResolveFormat(e.dest_format);
  for (ResolveTarget& r : g.resolve_targets) {
    if (r.address != e.dest_address) continue;
    if (r.format == e.dest_format && r.texture.info.width == e.dest_width * g.scale_x &&
        r.texture.info.height == e.dest_height * g.scale_y)
      return r.texture.image ? &r : nullptr;
    // A new size or format at the same address: the old image may still be in use by a frame
    // in flight, so it is only marked here (the address is reused rarely, if ever).
    REXLOG_WARN("[sf3 native] resolve target {:08X} changed to {}x{} format {}: not handled yet",
                e.dest_address, e.dest_width, e.dest_height, e.dest_format);
    return nullptr;
  }
  ResolveTarget r;
  r.address = e.dest_address;
  r.format = e.dest_format;
  r.texture.info.address = e.dest_address;
  r.texture.info.width = e.dest_width * g.scale_x;  // host pixels
  r.texture.info.height = e.dest_height * g.scale_y;
  r.texture.info.description = std::format("resolve {:08X} {}x{} format {}", e.dest_address,
                                           e.dest_width, e.dest_height, e.dest_format);
  if (g.scale_x != 1 || g.scale_y != 1)
    r.texture.info.description += std::format(" (drawn {}x{})", r.texture.info.width,
                                              r.texture.info.height);
  bool ok = format != VK_FORMAT_UNDEFINED &&
            Supports(format, VK_FORMAT_FEATURE_BLIT_DST_BIT | VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT) &&
            CreateImage(format, r.texture.info.width, r.texture.info.height,
                        VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
                        VK_IMAGE_ASPECT_COLOR_BIT, &r.texture.image, &r.texture.memory,
                        &r.texture.view);
  REXLOG_INFO("[sf3 native] {}{}", r.texture.info.description, ok ? "" : ": NOT DONE (format)");
  if (!ok) {
    DestroyTexture(r.texture);
    g.resolve_targets.push_back(std::move(r));
    return nullptr;
  }
  ToGeneral(cmd, r.texture.image, VK_IMAGE_ASPECT_COLOR_BIT);
  if (g.can_draw && g.next_texture < kTextureHeap) {
    r.texture.heap = g.next_texture++;
    WriteTextureDescriptor(r.texture.heap, r.texture.view, VK_IMAGE_LAYOUT_GENERAL);
  }
  g.resolve_targets.push_back(std::move(r));
  return &g.resolve_targets.back();
}

bool IsResolveTarget(uint32_t address) {
  address &= 0x1FFFFFFFu;
  for (const ResolveTarget& r : g.resolve_targets)
    if (r.address == address) return true;
  return false;
}

void Problem(const std::string& what);

// A multisampled render target's rect averaged into its single-sampled copy (made on first use),
// for a resolve to blit from; null when the copy cannot be made.
VkImage Downsample(VkCommandBuffer cmd, RenderTarget& rt, const draws::Rect& r, int32_t w,
                   int32_t h) {
  if (!rt.single) {
    if (!CreateImage(rt.format, rt.width, rt.height,
                     VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT |
                         VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
                     VK_IMAGE_ASPECT_COLOR_BIT, &rt.single, &rt.single_memory, &rt.single_view)) {
      Problem("a single-sampled copy of an MSAA render target");
      return VK_NULL_HANDLE;
    }
    ToGeneral(cmd, rt.single, VK_IMAGE_ASPECT_COLOR_BIT);
  }
  VkImageResolve region{};
  region.srcSubresource = region.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
  region.srcOffset = region.dstOffset = {r.x1, r.y1, 0};
  region.extent = {uint32_t(w), uint32_t(h), 1};
  FullBarrier(cmd);
  g.vk.vkCmdResolveImage(cmd, rt.image, VK_IMAGE_LAYOUT_GENERAL, rt.single,
                         VK_IMAGE_LAYOUT_GENERAL, 1, &region);
  return rt.single;
}

// A resolve: the source rect of the bound render target copied (converted by a blit) into the
// destination texture, then the clears the flags ask for.
void Resolve(VkCommandBuffer cmd, const draws::Event& e, RenderTarget* const* colour,
             RenderTarget* depth) {
  const uint32_t source = e.flags & 7;
  RenderTarget* src = source < 4 ? colour[source] : nullptr;
  if (source >= 4 || e.dest_level != 0 || !src) {
    ++g.pass_skipped;  // depth resolves, mip levels: not seen yet
  } else if (ResolveTarget* dst = GetResolveTarget(cmd, e)) {
    draws::Rect r = e.has_rect ? e.rect
                               : draws::Rect{0, 0, int32_t(e.dest_width), int32_t(e.dest_height)};
    // Guest pixels to host pixels.
    const int32_t sx = g.scale_x, sy = g.scale_y;
    r = {r.x1 * sx, r.y1 * sy, r.x2 * sx, r.y2 * sy};
    const int32_t dest_x = int32_t(e.dest_x) * sx, dest_y = int32_t(e.dest_y) * sy;
    r.x1 = std::clamp(r.x1, 0, int32_t(src->width));
    r.y1 = std::clamp(r.y1, 0, int32_t(src->height));
    r.x2 = std::clamp(r.x2, r.x1, int32_t(src->width));
    r.y2 = std::clamp(r.y2, r.y1, int32_t(src->height));
    const int32_t w = std::min(r.x2 - r.x1, int32_t(dst->texture.info.width) - dest_x);
    const int32_t h = std::min(r.y2 - r.y1, int32_t(dst->texture.info.height) - dest_y);
    VkImage from = src->image;
    if (w > 0 && h > 0 && src->samples != VK_SAMPLE_COUNT_1_BIT) from = Downsample(cmd, *src, r, w, h);
    if (w > 0 && h > 0 && from && Supports(src->format, VK_FORMAT_FEATURE_BLIT_SRC_BIT)) {
      VkImageBlit blit{};
      blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
      blit.srcOffsets[0] = {r.x1, r.y1, 0};
      blit.srcOffsets[1] = {r.x1 + w, r.y1 + h, 1};
      blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
      blit.dstOffsets[0] = {dest_x, dest_y, 0};
      blit.dstOffsets[1] = {dest_x + w, dest_y + h, 1};
      FullBarrier(cmd);
      g.vk.vkCmdBlitImage(cmd, from, VK_IMAGE_LAYOUT_GENERAL, dst->texture.image,
                          VK_IMAGE_LAYOUT_GENERAL, 1, &blit, VK_FILTER_NEAREST);
      ++dst->resolves;
      ++g.pass_resolves;
    } else {
      ++g.pass_skipped;
    }
  } else {
    ++g.pass_skipped;
  }
  const draws::Rect* rect = e.has_rect ? &e.rect : nullptr;
  if ((e.flags & 0x100) && src) ClearTarget(cmd, *src, rect, e.colour, false, false, 0, 0);
  if ((e.flags & 0x200) && depth) ClearTarget(cmd, *depth, rect, nullptr, true, true, e.depth, e.stencil);
}

// --- Drawing (step 6) ---
//
// The translated shaders' interface (XenosRecomp, SPIR-V): push constants hold the addresses of
// three blocks in the frame's buffer: the vertex shader constants (c0-c255, guest layout), the
// pixel shader constants and a shared block (texture and sampler heap indices per sampler slot,
// booleans, position scale); textures and samplers come from bindless heaps (descriptor sets
// 0-3: 2D, 3D, cube textures, samplers).

// The heaps, the pipeline layout, the dummy texture and the zero vertex buffer.
bool CreateBindless() {
  const VkDescriptorType types[4] = {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,
                                     VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, VK_DESCRIPTOR_TYPE_SAMPLER};
  const uint32_t counts[4] = {kTextureHeap, kSmallHeap, kSmallHeap, kSamplerHeap};
  for (int i = 0; i < 4; ++i) {
    VkDescriptorSetLayoutBinding b{0, types[i], counts[i],
                                   VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, nullptr};
    VkDescriptorBindingFlags bf = VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT |
                                  VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT |
                                  VK_DESCRIPTOR_BINDING_UPDATE_UNUSED_WHILE_PENDING_BIT;
    VkDescriptorSetLayoutBindingFlagsCreateInfo flags{
        VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO};
    flags.bindingCount = 1;
    flags.pBindingFlags = &bf;
    VkDescriptorSetLayoutCreateInfo info{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    info.pNext = &flags;
    info.flags = VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT;
    info.bindingCount = 1;
    info.pBindings = &b;
    if (g.vk.vkCreateDescriptorSetLayout(g.device, &info, nullptr, &g.heap_layouts[i]) != VK_SUCCESS)
      return false;
  }
  VkDescriptorPoolSize sizes[2] = {{VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, kTextureHeap + 2 * kSmallHeap},
                                   {VK_DESCRIPTOR_TYPE_SAMPLER, kSamplerHeap}};
  VkDescriptorPoolCreateInfo pool{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
  pool.flags = VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT;
  pool.maxSets = 4;
  pool.poolSizeCount = 2;
  pool.pPoolSizes = sizes;
  if (g.vk.vkCreateDescriptorPool(g.device, &pool, nullptr, &g.heap_pool) != VK_SUCCESS) return false;
  VkDescriptorSetAllocateInfo alloc{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
  alloc.descriptorPool = g.heap_pool;
  alloc.descriptorSetCount = 4;
  alloc.pSetLayouts = g.heap_layouts;
  if (g.vk.vkAllocateDescriptorSets(g.device, &alloc, g.heaps) != VK_SUCCESS) return false;
  VkPushConstantRange push{VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 24};
  VkPipelineLayoutCreateInfo layout{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
  layout.setLayoutCount = 4;
  layout.pSetLayouts = g.heap_layouts;
  layout.pushConstantRangeCount = 1;
  layout.pPushConstantRanges = &push;
  if (g.vk.vkCreatePipelineLayout(g.device, &layout, nullptr, &g.pipeline_layout) != VK_SUCCESS)
    return false;
  // The dummy texture (cleared magenta on first use) at index 0, a default sampler at index 0.
  if (!CreateImage(VK_FORMAT_R8G8B8A8_UNORM, 1, 1,
                   VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
                   VK_IMAGE_ASPECT_COLOR_BIT, &g.dummy.image, &g.dummy.memory, &g.dummy.view))
    return false;
  WriteTextureDescriptor(0, g.dummy.view, VK_IMAGE_LAYOUT_GENERAL);
  // The zero buffer: 64 bytes of zeros, read with stride 0.
  VkBufferCreateInfo buffer{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
  buffer.size = 64;
  buffer.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
  if (g.vk.vkCreateBuffer(g.device, &buffer, nullptr, &g.zero_buffer) != VK_SUCCESS) return false;
  VkMemoryRequirements req;
  g.vk.vkGetBufferMemoryRequirements(g.device, g.zero_buffer, &req);
  VkMemoryAllocateInfo memory{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
  memory.allocationSize = req.size;
  void* mapped = nullptr;
  if (!FindMemory(req.memoryTypeBits,
                  VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                  &memory.memoryTypeIndex) ||
      g.vk.vkAllocateMemory(g.device, &memory, nullptr, &g.zero_memory) != VK_SUCCESS ||
      g.vk.vkBindBufferMemory(g.device, g.zero_buffer, g.zero_memory, 0) != VK_SUCCESS ||
      g.vk.vkMapMemory(g.device, g.zero_memory, 0, VK_WHOLE_SIZE, 0, &mapped) != VK_SUCCESS)
    return false;
  std::memset(mapped, 0, 64);
  g.vk.vkUnmapMemory(g.device, g.zero_memory);
  return true;
}

void DestroyBindless() {
  for (auto& [k, p] : g.pipelines) g.vk.vkDestroyPipeline(g.device, p, nullptr);
  g.pipelines.clear();
  for (auto& [k, fb] : g.draw_framebuffers) g.vk.vkDestroyFramebuffer(g.device, fb.first, nullptr);
  g.draw_framebuffers.clear();
  if (g.display.framebuffer) g.vk.vkDestroyFramebuffer(g.device, g.display.framebuffer, nullptr);
  if (g.display.view) g.vk.vkDestroyImageView(g.device, g.display.view, nullptr);
  if (g.display.image) g.vk.vkDestroyImage(g.device, g.display.image, nullptr);
  if (g.display.memory) g.vk.vkFreeMemory(g.device, g.display.memory, nullptr);
  if (g.fxaa.framebuffer) g.vk.vkDestroyFramebuffer(g.device, g.fxaa.framebuffer, nullptr);
  if (g.fxaa.view) g.vk.vkDestroyImageView(g.device, g.fxaa.view, nullptr);
  if (g.fxaa.image) g.vk.vkDestroyImage(g.device, g.fxaa.image, nullptr);
  if (g.fxaa.memory) g.vk.vkFreeMemory(g.device, g.fxaa.memory, nullptr);
  g.display = {};
  for (auto& [k, p] : g.draw_passes) g.vk.vkDestroyRenderPass(g.device, p, nullptr);
  g.draw_passes.clear();
  for (VkSampler s : g.samplers) g.vk.vkDestroySampler(g.device, s, nullptr);
  g.samplers.clear();
  DestroyTexture(g.dummy);
  if (g.zero_buffer) g.vk.vkDestroyBuffer(g.device, g.zero_buffer, nullptr);
  if (g.zero_memory) g.vk.vkFreeMemory(g.device, g.zero_memory, nullptr);
  if (g.pipeline_layout) g.vk.vkDestroyPipelineLayout(g.device, g.pipeline_layout, nullptr);
  if (g.heap_pool) g.vk.vkDestroyDescriptorPool(g.device, g.heap_pool, nullptr);
  for (VkDescriptorSetLayout& l : g.heap_layouts) {
    if (l) g.vk.vkDestroyDescriptorSetLayout(g.device, l, nullptr);
    l = VK_NULL_HANDLE;
  }
}

// A vertex shader's inputs: variables of the Input storage class with a Location decoration,
// and whether their type is integer.
std::vector<ShaderInput> ReflectInputs(const std::vector<uint32_t>& code) {
  std::unordered_map<uint32_t, uint32_t> location, pointee, component;
  std::set<uint32_t> integer_types, builtins;
  std::vector<uint32_t> inputs;
  for (size_t i = 5; i < code.size();) {
    const uint32_t words = code[i] >> 16, op = code[i] & 0xFFFF;
    if (words == 0 || i + words > code.size()) break;
    const uint32_t* w = &code[i];
    if (op == 71 && words >= 4 && w[2] == 30) location[w[1]] = w[3];     // OpDecorate Location
    if (op == 71 && words >= 3 && w[2] == 11) builtins.insert(w[1]);      // OpDecorate BuiltIn
    if (op == 21) integer_types.insert(w[1]);                              // OpTypeInt
    if (op == 23) component[w[1]] = w[2];                                  // OpTypeVector
    if (op == 32 && w[2] == 1) pointee[w[1]] = w[3];                       // OpTypePointer Input
    if (op == 59 && words >= 4 && w[3] == 1) inputs.push_back(i);          // OpVariable Input
    i += words;
  }
  std::vector<ShaderInput> out;
  for (uint32_t at : inputs) {
    const uint32_t type = code[at + 1], id = code[at + 2];
    auto loc = location.find(id);
    if (loc == location.end() || builtins.count(id)) continue;
    uint32_t base = pointee.count(type) ? pointee[type] : 0;
    if (component.count(base)) base = component[base];
    out.push_back({loc->second, integer_types.count(base) > 0});
  }
  return out;
}

// The shader module for a container hash: from shaders/index.tsv, or one of the renderer's own
// for the shaders the game compiles at start-up (their hashes, from the log, below).
VkShaderModule ShaderFor(uint64_t hash, bool vertex, std::string* name) {
  // The containers the game's start-up compile gives (the same every run), and the renderer's
  // own versions of them (src/native/shaders).
  static const std::map<uint64_t, std::string> kCompiledAtStart = {
      {0x3cbb884bc482bcceull, "native_sprite_vs"},      // 524 bytes
      {0x6cee1d383b04c75dull, "native_sprite_tex_ps"},  // 228 bytes: texture times colour
      {0x4331ac92ae2c1d6cull, "native_sprite_col_ps"},  // 160 bytes: colour
  };
  auto it = g.shader_names.find(hash);
  if (it == g.shader_names.end()) {
    auto own = kCompiledAtStart.find(hash);
    if (own == kCompiledAtStart.end() || own->second.empty()) {
      if (g.unknown_shaders.insert(hash).second)
        REXLOG_WARN("[sf3 native] no translation for {} shader {:016x}", vertex ? "vertex" : "pixel",
                    hash);
      return VK_NULL_HANDLE;
    }
    *name = own->second;
  } else {
    *name = it->second;
  }
  auto module = g.shaders.find(*name);
  return module == g.shaders.end() ? VK_NULL_HANDLE : module->second;
}

int InputLocation(uint8_t usage, uint8_t index) {
  switch (usage) {  // XenosRecomp's table (shader_recompiler.cpp, with sf3.patch)
    case 0: return index == 0 ? 0 : index == 1 ? 15 : index == 2 ? 14 : -1;  // POSITION
    case 3: return index == 0 ? 1 : -1;                                     // NORMAL
    case 6: return index == 0 ? 2 : -1;                                     // TANGENT
    case 7: return index == 0 ? 3 : -1;                                     // BINORMAL
    case 5: return index < 4 ? 4 + index : index < 8 ? 8 + index : -1;      // TEXCOORD
    case 10: return index == 0 ? 8 : index == 1 ? 11 : -1;                  // COLOR
    case 2: return index == 0 ? 9 : -1;                                     // BLENDINDICES
    case 1: return index == 0 ? 10 : -1;                                    // BLENDWEIGHT
    default: return -1;
  }
}

// A declaration type as a Vulkan format, for a float or an integer shader input. The data is in
// host-order 32-bit words (swapped per the fetch constant), so little-endian component formats
// give the Xenos order: X in the lowest bits of each word. Integer inputs are XenosRecomp's packed
// ones (NORMAL, TANGENT, BINORMAL, BLENDINDICES): floats go in as their bits (the shader's
// tfetchR11G11B10 takes asfloat with the packed-normal constant off), bytes as integers.
VkFormat InputFormat(uint32_t type, bool integer) {
  switch (type) {
    case 0x2C83A4: return integer ? VK_FORMAT_R32_UINT : VK_FORMAT_R32_SFLOAT;
    case 0x2C23A5: return integer ? VK_FORMAT_R32G32_UINT : VK_FORMAT_R32G32_SFLOAT;
    case 0x2A23B9: return integer ? VK_FORMAT_R32G32B32_UINT : VK_FORMAT_R32G32B32_SFLOAT;
    case 0x1A23A6: return integer ? VK_FORMAT_R32G32B32A32_UINT : VK_FORMAT_R32G32B32A32_SFLOAT;
    case 0x182886: return integer ? VK_FORMAT_UNDEFINED : VK_FORMAT_B8G8R8A8_UNORM;  // D3DCOLOR
    case 0x1A2286: return integer ? VK_FORMAT_R8G8B8A8_UINT : VK_FORMAT_R8G8B8A8_USCALED;  // UBYTE4
    case 0x1A2086: return integer ? VK_FORMAT_UNDEFINED : VK_FORMAT_R8G8B8A8_UNORM;   // UBYTE4N
    case 0x2C2359: return integer ? VK_FORMAT_R16G16_SINT : VK_FORMAT_R16G16_SSCALED;  // SHORT2
    case 0x1A235A: return integer ? VK_FORMAT_R16G16B16A16_SINT : VK_FORMAT_R16G16B16A16_SSCALED;
    case 0x2C2159: return integer ? VK_FORMAT_UNDEFINED : VK_FORMAT_R16G16_SNORM;     // SHORT2N
    case 0x1A215A: return integer ? VK_FORMAT_UNDEFINED : VK_FORMAT_R16G16B16A16_SNORM;
    case 0x2C2059: return integer ? VK_FORMAT_UNDEFINED : VK_FORMAT_R16G16_UNORM;     // USHORT2N
    case 0x1A205A: return integer ? VK_FORMAT_UNDEFINED : VK_FORMAT_R16G16B16A16_UNORM;
    case 0x2C235F: return integer ? VK_FORMAT_UNDEFINED : VK_FORMAT_R16G16_SFLOAT;    // FLOAT16_2
    case 0x1A2360: return integer ? VK_FORMAT_UNDEFINED : VK_FORMAT_R16G16B16A16_SFLOAT;
    default: return VK_FORMAT_UNDEFINED;  // DEC3N, UDEC3: packed, not seen yet
  }
}

void Problem(const std::string& what) {
  ++g.not_drawn;
  if (g.draw_problems.size() < 60 && g.draw_problems.insert(what).second)
    REXLOG_WARN("[sf3 native] draw not done: {}", what);
}

VkRenderPass DrawPass(VkFormat colour, VkFormat depth,
                      VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT) {
  auto& pass = g.draw_passes[{colour, depth, samples}];
  if (pass) return pass;
  VkAttachmentDescription a[2]{};
  VkAttachmentReference refs[2] = {{0, VK_IMAGE_LAYOUT_GENERAL}, {1, VK_IMAGE_LAYOUT_GENERAL}};
  const VkFormat formats[2] = {colour, depth};
  for (int i = 0; i < 2; ++i) {
    a[i].format = formats[i];
    a[i].samples = samples;
    a[i].loadOp = a[i].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
    a[i].storeOp = a[i].stencilStoreOp = VK_ATTACHMENT_STORE_OP_STORE;
    a[i].initialLayout = a[i].finalLayout = VK_IMAGE_LAYOUT_GENERAL;
  }
  VkSubpassDescription sub{};
  sub.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
  sub.colorAttachmentCount = 1;
  sub.pColorAttachments = &refs[0];
  if (depth != VK_FORMAT_UNDEFINED) sub.pDepthStencilAttachment = &refs[1];
  VkRenderPassCreateInfo info{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
  info.attachmentCount = depth != VK_FORMAT_UNDEFINED ? 2 : 1;
  info.pAttachments = a;
  info.subpassCount = 1;
  info.pSubpasses = &sub;
  if (g.vk.vkCreateRenderPass(g.device, &info, nullptr, &pass) != VK_SUCCESS) pass = VK_NULL_HANDLE;
  return pass;
}

VkSampler SamplerFor(const std::array<uint32_t, 6>& fetch, uint32_t* index) {
  const uint32_t clamp = (fetch[0] >> 10) & 0x1FF, filter = (fetch[3] >> 19) & 0x3F;
  // Anisotropic filtering (AnisoFilter: 0 off, 1-5 for 1x-16x), as ReXGlue's texture cache picks
  // it: the fetch constant's, or gpu.anisotropic_override's for mipmapped textures filtered
  // linearly; it forces linear filters.
  uint32_t aniso = (fetch[3] >> 25) & 7;
  const bool mipmapped = ((fetch[4] >> 6) & 15) > ((fetch[4] >> 2) & 15);
  const uint32_t mip_filter = (filter >> 4) & 3;
  if (g.anisotropy >= 0 && g.anisotropy <= 5 && mipmapped && (filter & 3) == 1 &&
      ((filter >> 2) & 3) == 1 && mip_filter <= 1)
    aniso = uint32_t(g.anisotropy);
  if (aniso > 5 || g.max_anisotropy < 1) aniso = 0;
  const uint32_t key = clamp | (filter << 9) | (aniso << 15);
  if (auto it = g.sampler_by_state.find(key); it != g.sampler_by_state.end()) {
    *index = it->second;
    return g.samplers[it->second];
  }
  auto address = [](uint32_t mode) {
    switch (mode) {  // ClampMode
      case 0: return VK_SAMPLER_ADDRESS_MODE_REPEAT;
      case 1: case 3: case 5: case 7: return VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT;
      case 2: return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
      default: return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
    }
  };
  VkSamplerCreateInfo info{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
  info.magFilter = (filter & 3) == 0 ? VK_FILTER_NEAREST : VK_FILTER_LINEAR;
  info.minFilter = ((filter >> 2) & 3) == 0 ? VK_FILTER_NEAREST : VK_FILTER_LINEAR;
  const uint32_t mip = (filter >> 4) & 3;
  info.mipmapMode = mip == 1 ? VK_SAMPLER_MIPMAP_MODE_LINEAR : VK_SAMPLER_MIPMAP_MODE_NEAREST;
  info.addressModeU = address(clamp & 7);
  info.addressModeV = address((clamp >> 3) & 7);
  info.addressModeW = address((clamp >> 6) & 7);
  info.maxLod = mip == 2 ? 0.0f : VK_LOD_CLAMP_NONE;  // base map only
  info.borderColor = VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK;
  if (aniso) {
    info.anisotropyEnable = VK_TRUE;
    info.maxAnisotropy = std::min(float(1u << (aniso - 1)), g.max_anisotropy);
    info.magFilter = info.minFilter = VK_FILTER_LINEAR;
    info.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
  }
  VkSampler sampler = VK_NULL_HANDLE;
  if (g.samplers.size() >= kSamplerHeap ||
      g.vk.vkCreateSampler(g.device, &info, nullptr, &sampler) != VK_SUCCESS) {
    *index = 0;
    return g.samplers.empty() ? VK_NULL_HANDLE : g.samplers[0];
  }
  *index = static_cast<uint32_t>(g.samplers.size());
  g.samplers.push_back(sampler);
  g.sampler_by_state[key] = *index;
  VkDescriptorImageInfo image{sampler, VK_NULL_HANDLE, VK_IMAGE_LAYOUT_UNDEFINED};
  VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
  w.dstSet = g.heaps[3];
  w.dstArrayElement = *index;
  w.descriptorCount = 1;
  w.descriptorType = VK_DESCRIPTOR_TYPE_SAMPLER;
  w.pImageInfo = &image;
  g.vk.vkUpdateDescriptorSets(g.device, 1, &w, 0, nullptr);
  return sampler;
}

// The heap index of the texture in a fetch constant: a resolve target at its address, else the
// uploaded texture with its key, else the dummy.
uint32_t TextureFor(const std::array<uint32_t, 6>& fetch) {
  if ((fetch[0] & 3) != 2 || !(fetch[1] & 0xFFFFF000u)) return 0;
  const uint32_t address = (fetch[1] & 0xFFFFF000u) & 0x1FFFFFFFu;
  for (const ResolveTarget& r : g.resolve_targets)
    if (r.address == address && r.texture.view) return r.texture.heap;
  textures::Fetch f;
  std::copy(fetch.begin(), fetch.end(), f.begin());
  if (auto it = g.texture_by_key.find(textures::KeyOf(f)); it != g.texture_by_key.end())
    return it->second;
  return 0;
}

VkBlendFactor BlendFactor(uint32_t f) {
  switch (f) {
    case 0: return VK_BLEND_FACTOR_ZERO;
    case 1: return VK_BLEND_FACTOR_ONE;
    case 4: return VK_BLEND_FACTOR_SRC_COLOR;
    case 5: return VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR;
    case 6: return VK_BLEND_FACTOR_SRC_ALPHA;
    case 7: return VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    case 8: return VK_BLEND_FACTOR_DST_COLOR;
    case 9: return VK_BLEND_FACTOR_ONE_MINUS_DST_COLOR;
    case 10: return VK_BLEND_FACTOR_DST_ALPHA;
    case 11: return VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA;
    case 12: return VK_BLEND_FACTOR_CONSTANT_COLOR;
    case 13: return VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_COLOR;
    case 14: return VK_BLEND_FACTOR_CONSTANT_ALPHA;
    case 15: return VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_ALPHA;
    case 16: return VK_BLEND_FACTOR_SRC_ALPHA_SATURATE;
    default: return VK_BLEND_FACTOR_ONE;
  }
}

VkBlendOp BlendOp(uint32_t op) {
  switch (op) {
    case 1: return VK_BLEND_OP_SUBTRACT;
    case 2: return VK_BLEND_OP_MIN;
    case 3: return VK_BLEND_OP_MAX;
    case 4: return VK_BLEND_OP_REVERSE_SUBTRACT;
    default: return VK_BLEND_OP_ADD;
  }
}

VkPipeline PipelineFor(const PipelineKey& key, VkRenderPass pass) {
  const uint64_t hash = draws::ShaderHash(reinterpret_cast<const uint8_t*>(&key), sizeof(key));
  if (auto it = g.pipelines.find(hash); it != g.pipelines.end()) return it->second;
  VkPipelineShaderStageCreateInfo stages[2]{};
  for (int i = 0; i < 2; ++i) {
    stages[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[i].stage = i == 0 ? VK_SHADER_STAGE_VERTEX_BIT : VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[i].module = i == 0 ? key.vs : key.ps;
    stages[i].pName = "main";
  }
  VkVertexInputBindingDescription bindings[8];
  for (uint32_t i = 0; i < key.binding_count; ++i)
    bindings[i] = {i, key.strides[i], VK_VERTEX_INPUT_RATE_VERTEX};
  VkVertexInputAttributeDescription attributes[16];
  for (uint32_t i = 0; i < key.attribute_count; ++i)
    attributes[i] = {key.attributes[i].location, key.attributes[i].binding,
                     static_cast<VkFormat>(key.attributes[i].format), key.attributes[i].offset};
  VkPipelineVertexInputStateCreateInfo input{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
  input.vertexBindingDescriptionCount = key.binding_count;
  input.pVertexBindingDescriptions = bindings;
  input.vertexAttributeDescriptionCount = key.attribute_count;
  input.pVertexAttributeDescriptions = attributes;
  VkPipelineInputAssemblyStateCreateInfo assembly{
      VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
  assembly.topology = static_cast<VkPrimitiveTopology>(key.topology);
  VkPipelineViewportStateCreateInfo viewport{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
  viewport.viewportCount = 1;
  viewport.scissorCount = 1;
  VkPipelineRasterizationStateCreateInfo raster{
      VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
  raster.polygonMode = VK_POLYGON_MODE_FILL;
  raster.cullMode = ((key.cull & 1) ? VK_CULL_MODE_FRONT_BIT : 0) |
                    ((key.cull & 2) ? VK_CULL_MODE_BACK_BIT : 0);
  raster.frontFace = (key.cull & 4) ? VK_FRONT_FACE_CLOCKWISE : VK_FRONT_FACE_COUNTER_CLOCKWISE;
  raster.lineWidth = 1.0f;
  VkPipelineMultisampleStateCreateInfo multisample{
      VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
  multisample.rasterizationSamples =
      key.samples ? static_cast<VkSampleCountFlagBits>(key.samples) : VK_SAMPLE_COUNT_1_BIT;
  VkPipelineDepthStencilStateCreateInfo depth{
      VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
  depth.depthTestEnable = (key.depth_control >> 1) & 1;
  depth.depthWriteEnable = (key.depth_control >> 2) & 1;
  depth.depthCompareOp = static_cast<VkCompareOp>((key.depth_control >> 4) & 7);
  VkPipelineColorBlendAttachmentState blend{};
  const uint32_t b = key.blend;
  blend.srcColorBlendFactor = BlendFactor(b & 0x1F);
  blend.colorBlendOp = BlendOp((b >> 5) & 7);
  blend.dstColorBlendFactor = BlendFactor((b >> 8) & 0x1F);
  blend.srcAlphaBlendFactor = BlendFactor((b >> 16) & 0x1F);
  blend.alphaBlendOp = BlendOp((b >> 21) & 7);
  blend.dstAlphaBlendFactor = BlendFactor((b >> 24) & 0x1F);
  blend.blendEnable = (b & 0x1FFF1FFF) != 0x00010001;  // not ONE, ZERO, ADD for both
  blend.colorWriteMask = key.colour_mask;
  VkPipelineColorBlendStateCreateInfo blending{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
  blending.attachmentCount = 1;
  blending.pAttachments = &blend;
  const VkDynamicState dynamic_states[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
  VkPipelineDynamicStateCreateInfo dynamic{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
  dynamic.dynamicStateCount = 2;
  dynamic.pDynamicStates = dynamic_states;
  VkGraphicsPipelineCreateInfo info{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
  info.stageCount = 2;
  info.pStages = stages;
  info.pVertexInputState = &input;
  info.pInputAssemblyState = &assembly;
  info.pViewportState = &viewport;
  info.pRasterizationState = &raster;
  info.pMultisampleState = &multisample;
  info.pDepthStencilState = key.depth != VK_FORMAT_UNDEFINED ? &depth : nullptr;
  info.pColorBlendState = &blending;
  info.pDynamicState = &dynamic;
  info.layout = g.pipeline_layout;
  info.renderPass = pass;
  VkPipeline pipeline = VK_NULL_HANDLE;
  if (g.vk.vkCreateGraphicsPipelines(g.device, VK_NULL_HANDLE, 1, &info, nullptr, &pipeline) !=
      VK_SUCCESS)
    pipeline = VK_NULL_HANDLE;
  g.pipelines[hash] = pipeline;
  return pipeline;
}

// The state of a render pass being recorded.
struct PassState {
  bool open = false;
  const RenderTarget* colour = nullptr;
  const RenderTarget* depth = nullptr;
  VkExtent2D extent{};
  VkPipeline pipeline = VK_NULL_HANDLE;
};

void EndPass(VkCommandBuffer cmd, PassState& p) {
  if (p.open) g.vk.vkCmdEndRenderPass(cmd);
  p.open = false;
  p.pipeline = VK_NULL_HANDLE;
}

// Records one captured draw into the bound render targets.
void DrawOne(VkCommandBuffer cmd, Frame& f, const draws::Draw& d, const GeometryDraw& gd,
             RenderTarget* colour, RenderTarget* depth, PassState& p) {
  if (!g.can_draw || !g.pipeline_layout || !f.geometry || !gd.uploaded) return Problem("no buffer");
  if (!colour) return Problem("no render target bound");
  std::string vs_name, ps_name;
  const VkShaderModule vs = ShaderFor(d.vs_hash, true, &vs_name);
  const VkShaderModule ps = ShaderFor(d.ps_hash, false, &ps_name);
  if (!vs || !ps) return Problem("shader without a translation");
  // Primitive type.
  uint32_t topology;
  switch (d.primitive) {
    case 1: topology = VK_PRIMITIVE_TOPOLOGY_POINT_LIST; break;
    case 2: topology = VK_PRIMITIVE_TOPOLOGY_LINE_LIST; break;
    case 3: topology = VK_PRIMITIVE_TOPOLOGY_LINE_STRIP; break;
    case 4: case 13: topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST; break;  // quads: converted
    case 5: topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN; break;
    case 6: topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP; break;
    default: return Problem(std::format("primitive type {}", d.primitive));
  }
  // Vertex input: the declaration's elements the shader reads, zeros for the rest.
  PipelineKey key;
  std::memset(&key, 0, sizeof(key));
  key.vs = vs;
  key.ps = ps;
  if (depth && depth->samples != colour->samples)
    return Problem("colour and depth targets with different MSAA");
  key.colour = colour->format;
  key.depth = depth ? depth->format : VK_FORMAT_UNDEFINED;
  key.samples = colour->samples;
  key.topology = topology;
  key.blend = d.state.regs[1];
  key.depth_control = depth ? d.state.regs[0] : 0;
  key.cull = d.state.regs[5] & 7;
  key.colour_mask = d.state.colour_mask;
  const auto& inputs = g.shader_inputs[vs_name];
  if (d.streams.size() > 7) return Problem("more than 7 vertex streams");
  key.binding_count = static_cast<uint32_t>(d.streams.size());
  for (size_t i = 0; i < d.streams.size(); ++i) key.strides[i] = d.streams[i].stride;
  bool need_zero = false;
  for (const ShaderInput& in : inputs) {
    const draws::Element* found = nullptr;
    for (const draws::Element& e : d.elements)
      if (InputLocation(e.usage, e.usage_index) == int(in.location)) found = &e;
    if (key.attribute_count >= 16) break;
    auto& a = key.attributes[key.attribute_count++];
    a.location = in.location;
    if (!found) {
      need_zero = true;
      a.binding = key.binding_count;
      a.format = in.integer ? VK_FORMAT_R32G32B32A32_UINT : VK_FORMAT_R32G32B32A32_SFLOAT;
      continue;
    }
    const VkFormat format = InputFormat(found->type, in.integer);
    uint32_t size;
    if (format == VK_FORMAT_UNDEFINED)
      return Problem(std::format("vertex element {} for a {} input", draws::TypeName(found->type, &size),
                                 in.integer ? "integer" : "float"));
    uint32_t binding = UINT32_MAX;
    for (size_t i = 0; i < d.streams.size(); ++i)
      if (d.streams[i].index == found->stream) binding = static_cast<uint32_t>(i);
    if (binding == UINT32_MAX) return Problem("element of a stream not captured");
    a.binding = binding;
    a.format = format;
    a.offset = found->offset;
  }
  if (need_zero) key.strides[key.binding_count++] = 0;
  // The render pass: the bound colour target, and the depth target when the draw tests depth.
  if (!p.open || p.colour != colour || p.depth != depth) {
    EndPass(cmd, p);
    const VkRenderPass pass =
        DrawPass(colour->format, depth ? depth->format : VK_FORMAT_UNDEFINED, colour->samples);
    auto& fb = g.draw_framebuffers[{colour, depth}];
    if (!fb.first) {
      VkImageView views[2] = {colour->view, depth ? depth->view : VK_NULL_HANDLE};
      fb.second = {colour->width, colour->height};
      if (depth) {
        fb.second.width = std::min(fb.second.width, depth->width);
        fb.second.height = std::min(fb.second.height, depth->height);
      }
      VkFramebufferCreateInfo info{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
      info.renderPass = pass;
      info.attachmentCount = depth ? 2 : 1;
      info.pAttachments = views;
      info.width = fb.second.width;
      info.height = fb.second.height;
      info.layers = 1;
      if (g.vk.vkCreateFramebuffer(g.device, &info, nullptr, &fb.first) != VK_SUCCESS) {
        fb.first = VK_NULL_HANDLE;
        return Problem("framebuffer");
      }
    }
    FullBarrier(cmd);
    VkRenderPassBeginInfo begin{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
    begin.renderPass = pass;
    begin.framebuffer = fb.first;
    begin.renderArea.extent = fb.second;
    g.vk.vkCmdBeginRenderPass(cmd, &begin, VK_SUBPASS_CONTENTS_INLINE);
    p.open = true;
    p.colour = colour;
    p.depth = depth;
    p.extent = fb.second;
  }
  const VkPipeline pipeline =
      PipelineFor(key, DrawPass(colour->format, depth ? depth->format : VK_FORMAT_UNDEFINED,
                                colour->samples));
  if (!pipeline) return Problem(std::format("pipeline for {} + {}", vs_name, ps_name));
  if (pipeline != p.pipeline) {
    g.vk.vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
    p.pipeline = pipeline;
  }
  // The shared block: texture and sampler indices per slot, booleans, position mapping.
  uint8_t* shared = f.geometry_mapped + gd.shared;
  std::memset(shared, 0, kSharedBytes);
  for (uint32_t slot = 0; slot < 16; ++slot) {
    const auto& fetch = d.fetch[slot];
    if ((fetch[0] & 3) != 2) continue;
    const uint32_t texture = TextureFor(fetch);
    uint32_t sampler = 0;
    SamplerFor(fetch, &sampler);
    std::memcpy(shared + 4 * slot, &texture, 4);
    std::memcpy(shared + 192 + 4 * slot, &sampler, 4);
  }
  const auto& c = *d.constants;
  const uint32_t booleans = (c.booleans[0] & 0xFFFF) | ((c.booleans[4] & 0xFFFF) << 16);
  std::memcpy(shared + 256, &booleans, 4);
  float half_pixel[2] = {0, 0}, scale[2] = {1, 1};
  VkViewport viewport{0, 0, float(p.extent.width), float(p.extent.height), 0, 1};
  if (d.screen_space) {  // guest pixels to clip space (y flipped again by -fvk-invert-y)
    scale[0] = 2.0f * float(g.scale_x) / float(p.extent.width);
    scale[1] = -2.0f * float(g.scale_y) / float(p.extent.height);
    half_pixel[0] = -1.0f;
    half_pixel[1] = 1.0f;
  } else {  // the device keeps the viewport as six floats: x, y, width, height, min z, max z
    float v[6];
    std::memcpy(v, d.state.viewport.data(), sizeof(v));
    if (v[2] > 0 && v[3] > 0 && v[2] <= 16384 && v[3] <= 16384) {
      viewport = {v[0] * float(g.scale_x), v[1] * float(g.scale_y), v[2] * float(g.scale_x),
                  v[3] * float(g.scale_y), v[4], v[5]};
      if (!(viewport.minDepth >= 0 && viewport.minDepth <= 1)) viewport.minDepth = 0;
      if (!(viewport.maxDepth >= 0 && viewport.maxDepth <= 1)) viewport.maxDepth = 1;
    }
  }
  std::memcpy(shared + 264, half_pixel, 8);
  std::memcpy(shared + 280, scale, 8);
  g.vk.vkCmdSetViewport(cmd, 0, 1, &viewport);
  VkRect2D scissor{{0, 0}, p.extent};
  g.vk.vkCmdSetScissor(cmd, 0, 1, &scissor);
  const uint64_t push[3] = {f.geometry_address + gd.vs_constants, f.geometry_address + gd.ps_constants,
                            f.geometry_address + gd.shared};
  g.vk.vkCmdPushConstants(cmd, g.pipeline_layout,
                          VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 24, push);
  VkBuffer buffers[8];
  VkDeviceSize offsets[8];
  for (size_t i = 0; i < d.streams.size(); ++i) {
    buffers[i] = f.geometry;
    offsets[i] = gd.stream_offsets[i];
  }
  if (need_zero) {
    buffers[d.streams.size()] = g.zero_buffer;
    offsets[d.streams.size()] = 0;
  }
  g.vk.vkCmdBindVertexBuffers(cmd, 0, key.binding_count, buffers, offsets);
  // SF3_DRAW_LOG=<frame>: every draw of that game frame and of five more, 300 frames apart, for
  // checking a screen draw by draw.
  static const uint64_t log_frame = [] {
    const char* v = std::getenv("SF3_DRAW_LOG");
    return v ? std::strtoull(v, nullptr, 10) : 0;
  }();
  if (log_frame && g.current_frame >= log_frame && (g.current_frame - log_frame) % 300 == 0 &&
      g.current_frame < log_frame + 1800) {
    const uint32_t t0 = *reinterpret_cast<const uint32_t*>(shared);
    std::string tex = "-";
    for (const GpuTexture& x : g.textures)
      if (x.heap == t0) tex = x.info.description;
    for (const ResolveTarget& r : g.resolve_targets)
      if (r.texture.heap == t0) tex = r.texture.info.description;
    std::string first;
    if (!d.streams.empty() && d.streams[0].bytes.size() >= 24)
      for (int k = 0; k < 6; ++k) {
        float v;
        std::memcpy(&v, d.streams[0].bytes.data() + 4 * k, 4);
        first += std::format(" {:.3g}", v);
      }
    REXLOG_INFO("[sf3 draw] f{} {} + {} prim {} n {} screen {} blend {:08X} mask {:X} tex {} ({}) "
                "fetch0 {:08X} {:08X} {:08X} {:08X} v0{} depth {:08X} mode {:08X} z {}",
                g.current_frame, vs_name, ps_name, d.primitive, d.index_count ? d.index_count : d.vertex_count,
                d.screen_space, d.state.regs[1], d.state.colour_mask, t0, tex, d.fetch[0][0],
                d.fetch[0][1], d.fetch[0][2], d.fetch[0][3], first, d.state.regs[0],
                d.state.regs[5], depth != nullptr);
    if (ps_name.starts_with("BasicWorld") && d.constants) {  // fog
      const float* vs = d.constants->vs.data();
      const float* ps = d.constants->ps.data();
      std::string decl;
      for (const draws::Element& el : d.elements)
        decl += std::format(" [s{} +{} {:06X} u{}.{}]", el.stream, el.offset, el.type, el.usage,
                            el.usage_index);
      std::string bytes;
      if (!d.streams.empty())
        for (size_t k = 0; k < std::min<size_t>(64, d.streams[0].bytes.size()); ++k)
          bytes += std::format("{:02X}{}", d.streams[0].bytes[k], k % 4 == 3 ? " " : "");
      REXLOG_INFO("[sf3 draw]   decl{} stride {} bytes {}", decl,
                  d.streams.empty() ? 0 : d.streams[0].stride, bytes);
      REXLOG_INFO("[sf3 draw]   fog value {} {} {} {} cam {} {} {} colour {} {} {} {} ambient {} {} {} {} "
                  "mtl {} {} {} {}",
                  vs[224], vs[225], vs[226], vs[227], vs[228], vs[229], vs[230], ps[0], ps[1],
                  ps[2], ps[3], vs[60], vs[61], vs[62], vs[63], vs[44], vs[45], vs[46], vs[47]);
    }
    if (ps_name.starts_with("PostProcess")) {
      const uint32_t t1 = reinterpret_cast<const uint32_t*>(shared)[1];
      std::string tex1 = "-";
      for (const ResolveTarget& r : g.resolve_targets)
        if (r.texture.heap == t1) tex1 = r.texture.info.description;
      float v[6];
      std::memcpy(v, d.state.viewport.data(), sizeof(v));
      std::string cs;
      if (d.constants)
        for (int k = 0; k < 32; ++k) cs += std::format(" {:.3g}", d.constants->ps[k]);
      REXLOG_INFO("[sf3 draw]   tex1 {} ({}) viewport {} {} {} {} pass {}x{} vte {:08X} PS c0-c7{}",
                  t1, tex1, v[0], v[1], v[2], v[3], p.extent.width, p.extent.height,
                  d.state.regs[6], cs);
    }
  }
  // SF3_SKIP_PS=<name>: leave out the draws with that pixel shader (to see what it adds).
  static const std::string skip_ps = [] {
    const char* v = std::getenv("SF3_SKIP_PS");
    return std::string(v ? v : "");
  }();
  if (!skip_ps.empty() && ps_name == skip_ps) return;
  if (gd.index_count) {
    g.vk.vkCmdBindIndexBuffer(cmd, f.geometry, gd.index_offset,
                              gd.index32 ? VK_INDEX_TYPE_UINT32 : VK_INDEX_TYPE_UINT16);
    g.vk.vkCmdDrawIndexed(cmd, gd.index_count, 1, 0, 0, 0);
  } else {
    g.vk.vkCmdDraw(cmd, d.vertex_count, 1, 0, 0);
  }
  ++g.drawn;
}

// The Xbox 360's scanout applies the display gamma ramp to the front buffer; ReXGlue's presenter
// does the same. This pass does it into g.display, which the window then shows.
void ApplyDisplayGamma(VkCommandBuffer cmd, Frame& f) {
  auto& dp = g.display;
  if (!dp.have_ramp || !g.can_draw || !g.pipeline_layout || !f.geometry_mapped) return;
  const ResolveTarget* front = nullptr;
  for (const ResolveTarget& r : g.resolve_targets)
    if (r.address == g.front_address && r.texture.view) front = &r;
  if (!front) return;
  const VkShaderModule vs = g.shaders.contains("native_gamma_vs") ? g.shaders["native_gamma_vs"]
                                                                  : VK_NULL_HANDLE;
  const VkShaderModule ps = g.shaders.contains("native_gamma_ps") ? g.shaders["native_gamma_ps"]
                                                                  : VK_NULL_HANDLE;
  if (!vs || !ps) return;
  constexpr VkFormat kFormat = VK_FORMAT_R8G8B8A8_UNORM;
  const VkRenderPass pass = DrawPass(kFormat, VK_FORMAT_UNDEFINED);
  const uint32_t width = front->texture.info.width, height = front->texture.info.height;
  if (dp.width != width || dp.height != height) {
    if (dp.width) return;  // a front buffer of another size: not seen; keep the first
    if (!CreateImage(kFormat, width, height,
                     VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
                     VK_IMAGE_ASPECT_COLOR_BIT, &dp.image, &dp.memory, &dp.view))
      return;
    VkFramebufferCreateInfo info{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
    info.renderPass = pass;
    info.attachmentCount = 1;
    info.pAttachments = &dp.view;
    info.width = width;
    info.height = height;
    info.layers = 1;
    if (g.vk.vkCreateFramebuffer(g.device, &info, nullptr, &dp.framebuffer) != VK_SUCCESS) return;
    ToGeneral(cmd, dp.image, VK_IMAGE_ASPECT_COLOR_BIT);
    dp.width = width;
    dp.height = height;
    if (g.next_texture < kTextureHeap) {
      dp.heap = g.next_texture++;
      WriteTextureDescriptor(dp.heap, dp.view, VK_IMAGE_LAYOUT_GENERAL);
    }
  }
  PipelineKey key{};
  key.vs = vs;
  key.ps = ps;
  key.colour = kFormat;
  key.depth = VK_FORMAT_UNDEFINED;
  key.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
  key.blend = 0x00010001;  // ONE, ZERO
  key.colour_mask = 0xF;
  const VkPipeline pipeline = PipelineFor(key, pass);
  if (!pipeline) return;
  // Texture 0: the front buffer, point sampled with clamped coordinates.
  std::array<uint32_t, 6> fetch{};
  fetch[0] = (2u << 10) | (2u << 13) | (2u << 16);
  uint32_t sampler = 0;
  SamplerFor(fetch, &sampler);
  uint8_t* shared = f.geometry_mapped + dp.shared_offset;
  std::memset(shared, 0, kSharedBytes);
  const uint32_t texture = front->texture.heap;
  std::memcpy(shared, &texture, 4);
  std::memcpy(shared + 192, &sampler, 4);
  FullBarrier(cmd);
  VkRenderPassBeginInfo begin{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
  begin.renderPass = pass;
  begin.framebuffer = dp.framebuffer;
  begin.renderArea.extent = {width, height};
  g.vk.vkCmdBeginRenderPass(cmd, &begin, VK_SUBPASS_CONTENTS_INLINE);
  g.vk.vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
  VkViewport viewport{0, 0, float(width), float(height), 0, 1};
  VkRect2D scissor{{0, 0}, {width, height}};
  g.vk.vkCmdSetViewport(cmd, 0, 1, &viewport);
  g.vk.vkCmdSetScissor(cmd, 0, 1, &scissor);
  const uint64_t push[3] = {f.geometry_address + dp.ramp_offset, f.geometry_address + dp.ramp_offset,
                            f.geometry_address + dp.shared_offset};
  g.vk.vkCmdPushConstants(cmd, g.pipeline_layout,
                          VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 24, push);
  g.vk.vkCmdDraw(cmd, 3, 1, 0, 0);
  g.vk.vkCmdEndRenderPass(cmd);
  FullBarrier(cmd);
  dp.drawn = true;
}

// FXAA (gpu.xenos.swap_post_effect, as ReXGlue's swap post effect): the picture after the display
// gamma (or the front buffer before the game has written a ramp) through native_fxaa_ps into
// g.fxaa, which the window then shows.
void ApplyFxaa(VkCommandBuffer cmd, Frame& f) {
  auto& aa = g.fxaa;
  aa.drawn = false;
  if (!aa.mode || !g.can_draw || !g.pipeline_layout || !f.geometry_mapped) return;
  const ResolveTarget* front = nullptr;
  for (const ResolveTarget& r : g.resolve_targets)
    if (r.address == g.front_address && r.texture.view) front = &r;
  if (!front) return;
  const bool gamma = g.display.drawn && g.display.have_ramp && g.display.heap;
  const uint32_t input = gamma ? g.display.heap : front->texture.heap;
  const uint32_t width = front->texture.info.width, height = front->texture.info.height;
  const VkShaderModule vs = g.shaders.contains("native_gamma_vs") ? g.shaders["native_gamma_vs"]
                                                                  : VK_NULL_HANDLE;
  const VkShaderModule ps = g.shaders.contains("native_fxaa_ps") ? g.shaders["native_fxaa_ps"]
                                                                 : VK_NULL_HANDLE;
  if (!vs || !ps || !input) return;
  constexpr VkFormat kFormat = VK_FORMAT_R8G8B8A8_UNORM;
  const VkRenderPass pass = DrawPass(kFormat, VK_FORMAT_UNDEFINED);
  if (aa.width != width || aa.height != height) {
    if (aa.width) return;  // a front buffer of another size: not seen; keep the first
    if (!CreateImage(kFormat, width, height,
                     VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
                     VK_IMAGE_ASPECT_COLOR_BIT, &aa.image, &aa.memory, &aa.view))
      return;
    VkFramebufferCreateInfo info{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
    info.renderPass = pass;
    info.attachmentCount = 1;
    info.pAttachments = &aa.view;
    info.width = width;
    info.height = height;
    info.layers = 1;
    if (g.vk.vkCreateFramebuffer(g.device, &info, nullptr, &aa.framebuffer) != VK_SUCCESS) return;
    ToGeneral(cmd, aa.image, VK_IMAGE_ASPECT_COLOR_BIT);
    aa.width = width;
    aa.height = height;
  }
  PipelineKey key{};
  key.vs = vs;
  key.ps = ps;
  key.colour = kFormat;
  key.depth = VK_FORMAT_UNDEFINED;
  key.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
  key.blend = 0x00010001;  // ONE, ZERO
  key.colour_mask = 0xF;
  const VkPipeline pipeline = PipelineFor(key, pass);
  if (!pipeline) return;
  // Texture 0: the picture, filtered linearly with clamped coordinates (the search samples
  // between pixels).
  std::array<uint32_t, 6> fetch{};
  fetch[0] = (2u << 10) | (2u << 13) | (2u << 16);
  fetch[3] = (1u << 19) | (1u << 21);  // linear magnification and minification
  uint32_t sampler = 0;
  SamplerFor(fetch, &sampler);
  uint8_t* shared = f.geometry_mapped + aa.shared_offset;
  std::memset(shared, 0, kSharedBytes);
  std::memcpy(shared, &input, 4);
  std::memcpy(shared + 192, &sampler, 4);
  // c0: the texel size; c1: sub-pixel amount, edge thresholds (relative, absolute), search steps.
  // The extreme preset finds fainter edges and blends lone pixels fully.
  const float constants[8] = {1.0f / float(width), 1.0f / float(height), 0, 0,
                              aa.mode == 2 ? 1.0f : 0.75f, aa.mode == 2 ? 0.063f : 0.166f,
                              aa.mode == 2 ? 0.0312f : 0.0833f, 12.0f};
  std::memcpy(f.geometry_mapped + aa.constants_offset, constants, sizeof(constants));
  FullBarrier(cmd);
  VkRenderPassBeginInfo begin{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
  begin.renderPass = pass;
  begin.framebuffer = aa.framebuffer;
  begin.renderArea.extent = {width, height};
  g.vk.vkCmdBeginRenderPass(cmd, &begin, VK_SUBPASS_CONTENTS_INLINE);
  g.vk.vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
  VkViewport viewport{0, 0, float(width), float(height), 0, 1};
  VkRect2D scissor{{0, 0}, {width, height}};
  g.vk.vkCmdSetViewport(cmd, 0, 1, &viewport);
  g.vk.vkCmdSetScissor(cmd, 0, 1, &scissor);
  const uint64_t push[3] = {f.geometry_address + aa.constants_offset,
                            f.geometry_address + aa.constants_offset,
                            f.geometry_address + aa.shared_offset};
  g.vk.vkCmdPushConstants(cmd, g.pipeline_layout,
                          VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 24, push);
  g.vk.vkCmdDraw(cmd, 3, 1, 0, 0);
  g.vk.vkCmdEndRenderPass(cmd);
  FullBarrier(cmd);
  aa.drawn = true;
}

// Runs a game frame's work: binds, clears, resolves and draws.
void RunPasses(VkCommandBuffer cmd, Frame& f, const draws::Frame& frame) {
  RenderTarget** colour = g.bound_colour;
  RenderTarget*& depth = g.bound_depth;
  PassState pass;
  g.current_frame = frame.number;
  if (g.can_draw && g.pipeline_layout) {
    if (!g.dummy_ready) {
      ToGeneral(cmd, g.dummy.image, VK_IMAGE_ASPECT_COLOR_BIT);
      VkClearColorValue magenta{{1, 0, 1, 1}};
      VkImageSubresourceRange range{VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
      g.vk.vkCmdClearColorImage(cmd, g.dummy.image, VK_IMAGE_LAYOUT_GENERAL, &magenta, 1, &range);
      g.dummy_ready = true;
    }
    g.vk.vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, g.pipeline_layout, 0, 4,
                                 g.heaps, 0, nullptr);
  }
  std::string shape;
  uint32_t draws_in_a_row = 0;
  auto flush_draws = [&] {
    if (draws_in_a_row) shape += std::format(" {} draws |", draws_in_a_row);
    draws_in_a_row = 0;
  };
  for (const draws::Event& e : frame.events) {
    if (e.kind != draws::Event::Kind::kDraw) {
      flush_draws();
      EndPass(cmd, pass);
    }
    switch (e.kind) {
      case draws::Event::Kind::kDraw:
        ++draws_in_a_row;
        if (e.draw < frame.draws.size() && e.draw < g.geometry_draws.size()) {
          const draws::Draw& d = frame.draws[e.draw];
          // Depth only when the draw tests or writes it.
          RenderTarget* z = (d.state.regs[0] & 6) ? depth : nullptr;
          DrawOne(cmd, f, d, g.geometry_draws[e.draw], colour[0], z, pass);
        }
        break;
      case draws::Event::Kind::kRenderTarget:
        colour[e.target] = e.surface.bound ? GetRenderTarget(cmd, e.surface) : nullptr;
        shape += e.surface.bound ? std::format(" RT{} {}@{}x{} |", e.target, e.surface.format,
                                               e.surface.edram, e.surface.pitch)
                                 : std::format(" RT{} none |", e.target);
        break;
      case draws::Event::Kind::kDepthStencil:
        depth = e.surface.bound ? GetRenderTarget(cmd, e.surface) : nullptr;
        shape += e.surface.bound ? std::format(" depth {}@{} |", e.surface.format, e.surface.edram)
                                 : " depth none |";
        break;
      case draws::Event::Kind::kClear: {
        const draws::Rect* rect = e.has_rect ? &e.rect : nullptr;
        for (int i = 0; i < 4; ++i)
          if ((e.flags & (1u << i)) && colour[i])
            ClearTarget(cmd, *colour[i], rect, e.colour, false, false, 0, 0);
        if ((e.flags & 0x30) && depth)
          ClearTarget(cmd, *depth, rect, nullptr, e.flags & 0x10, e.flags & 0x20, e.depth, e.stencil);
        shape += std::format(" clear {:X} |", e.flags);
        break;
      }
      case draws::Event::Kind::kResolve:
        Resolve(cmd, e, colour, depth);
        if (e.dest_width == 1280 && e.dest_height == 720 && e.dest_format == 6 &&
            (e.flags & 7) == 0)
          g.front_address = e.dest_address;
        shape += std::format(" resolve {:X} -> {:08X} {}x{} f{} |", e.flags, e.dest_address,
                             e.dest_width, e.dest_height, e.dest_format);
        break;
    }
  }
  flush_draws();
  EndPass(cmd, pass);
  FullBarrier(cmd);
  ApplyDisplayGamma(cmd, f);
  ApplyFxaa(cmd, f);
  ++g.pass_frames;
  // Each frame structure once (draw counts left out, they change every frame).
  std::string key;
  for (size_t i = 0; i < shape.size();) {
    const size_t d = shape.find(" draws |", i);
    if (d == std::string::npos) {
      key += shape.substr(i);
      break;
    }
    size_t n = shape.rfind(' ', d - 1);
    key += shape.substr(i, n - i) + " N draws |";
    i = d + 8;
  }
  const char* log_env = std::getenv("SF3_DRAW_LOG");
  const uint64_t log_from = log_env ? std::strtoull(log_env, nullptr, 10) : 0;
  const bool logged = log_from && frame.number >= log_from && (frame.number - log_from) % 300 == 0 &&
                      frame.number < log_from + 1800;
  if (logged || (g.pass_shapes.size() < 30 && g.pass_shapes.insert(key).second))
    REXLOG_INFO("[sf3 native] frame {} passes:{}", frame.number, shape);
  if (g.pass_frames % 600 == 0) {
    REXLOG_INFO("[sf3 native] passes per frame: {:.1f} clears, {:.1f} resolves, {:.1f} not done; "
                "{} render targets, {} resolve targets; draws per frame: {:.1f} drawn, {:.1f} not, "
                "{} pipelines",
                g.pass_clears / 600.0, g.pass_resolves / 600.0, g.pass_skipped / 600.0,
                g.render_targets.size(), g.resolve_targets.size(), g.drawn / 600.0,
                g.not_drawn / 600.0, g.pipelines.size());
    g.pass_clears = g.pass_resolves = g.pass_skipped = 0;
    g.drawn = g.not_drawn = 0;
  }
}

// Converts and uploads the textures the game started drawing with since the last frame: one
// staging buffer and one submission for all of them, waited on (a handful a frame at most, once
// each).
void UploadTextures() {
  const std::vector<textures::Fetch> fresh = textures::TakeNew();
  if (fresh.empty()) return;
  std::vector<GpuTexture> batch;
  size_t staging_size = 0;
  for (const textures::Fetch& fetch : fresh) {
    GpuTexture t;
    std::string why;
    if (!textures::Convert(fetch, &t.info, &why)) {
      if (++g.texture_failures <= 50)
        REXLOG_WARN("[sf3 native] texture not converted: {} ({})", t.info.description, why);
      continue;
    }
    if (IsResolveTarget(t.info.address)) continue;  // the GPU writes it (resolves)
    // Changed in place: same layout, so the new contents go into the same image.
    auto same = std::find_if(g.textures.begin(), g.textures.end(),
                             [&](const GpuTexture& u) { return u.info.key == t.info.key; });
    if (same != g.textures.end()) {
      t.image = same->image;
      t.replaces = static_cast<int32_t>(same - g.textures.begin());
    } else if (!CreateTextureImage(t)) {
      ++g.texture_failures;
      DestroyTexture(t);
      continue;
    }
    for (const auto& l : t.info.levels) staging_size += (l.data.size() + 15) & ~size_t(15);
    batch.push_back(std::move(t));
  }
  if (batch.empty()) return;

  VkBuffer staging = VK_NULL_HANDLE;
  VkDeviceMemory staging_memory = VK_NULL_HANDLE;
  VkBufferCreateInfo buffer{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
  buffer.size = staging_size;
  buffer.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
  VkMemoryRequirements req{};
  bool ok = g.vk.vkCreateBuffer(g.device, &buffer, nullptr, &staging) == VK_SUCCESS;
  if (ok) {
    g.vk.vkGetBufferMemoryRequirements(g.device, staging, &req);
    VkMemoryAllocateInfo alloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    alloc.allocationSize = req.size;
    ok = FindMemory(req.memoryTypeBits,
                    VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                    &alloc.memoryTypeIndex) &&
         g.vk.vkAllocateMemory(g.device, &alloc, nullptr, &staging_memory) == VK_SUCCESS &&
         g.vk.vkBindBufferMemory(g.device, staging, staging_memory, 0) == VK_SUCCESS;
  }
  void* mapped = nullptr;
  ok = ok && g.vk.vkMapMemory(g.device, staging_memory, 0, VK_WHOLE_SIZE, 0, &mapped) == VK_SUCCESS;
  VkCommandBuffer cmd = VK_NULL_HANDLE;
  if (ok) {
    VkCommandBufferAllocateInfo alloc{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    alloc.commandPool = g.pool;
    alloc.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    alloc.commandBufferCount = 1;
    ok = g.vk.vkAllocateCommandBuffers(g.device, &alloc, &cmd) == VK_SUCCESS;
  }
  if (ok) {
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    g.vk.vkBeginCommandBuffer(cmd, &begin);
    size_t offset = 0;
    for (GpuTexture& t : batch) {
      const uint32_t levels = static_cast<uint32_t>(t.info.levels.size());
      // A replaced image may still be read by frames submitted before: the barrier waits for
      // them (same queue).
      if (t.replaces >= 0)
        ImageBarrier(cmd, t.image, levels, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                     VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_ACCESS_SHADER_READ_BIT,
                     VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
                     VK_PIPELINE_STAGE_TRANSFER_BIT);
      else
        ImageBarrier(cmd, t.image, levels, VK_IMAGE_LAYOUT_UNDEFINED,
                     VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0, VK_ACCESS_TRANSFER_WRITE_BIT,
                     VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
      for (uint32_t i = 0; i < levels; ++i) {
        auto& l = t.info.levels[i];
        std::memcpy(static_cast<uint8_t*>(mapped) + offset, l.data.data(), l.data.size());
        VkBufferImageCopy copy{};
        copy.bufferOffset = offset;
        copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, i, 0, 1};
        copy.imageExtent = {l.width, l.height, 1};
        g.vk.vkCmdCopyBufferToImage(cmd, staging, t.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1,
                                    &copy);
        offset += (l.data.size() + 15) & ~size_t(15);
        l.data = {};
      }
      ImageBarrier(cmd, t.image, levels, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                   VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_ACCESS_TRANSFER_WRITE_BIT,
                   VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
                   VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
    }
    g.vk.vkEndCommandBuffer(cmd);
    VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &cmd;
    ok = g.vk.vkQueueSubmit(g.queue, 1, &submit, VK_NULL_HANDLE) == VK_SUCCESS &&
         g.vk.vkQueueWaitIdle(g.queue) == VK_SUCCESS;
  }
  if (cmd) g.vk.vkFreeCommandBuffers(g.device, g.pool, 1, &cmd);
  if (staging) g.vk.vkDestroyBuffer(g.device, staging, nullptr);
  if (staging_memory) g.vk.vkFreeMemory(g.device, staging_memory, nullptr);
  if (!ok) {
    REXLOG_ERROR("[sf3 native] uploading {} textures failed", batch.size());
    for (GpuTexture& t : batch) {
      if (t.replaces >= 0) t = {};  // the image belongs to the one it replaces
      DestroyTexture(t);
    }
    return;
  }
  for (GpuTexture& t : batch) {
    if (t.replaces >= 0) continue;  // updated in place
    REXLOG_INFO("[sf3 native] texture {}", t.info.description);
    if (g.can_draw && g.next_texture < kTextureHeap) {
      t.heap = g.next_texture++;
      WriteTextureDescriptor(t.heap, t.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
      g.texture_by_key[t.info.key] = t.heap;
    }
    g.textures.push_back(std::move(t));
  }
}

// Puts a game frame's data in the frame's buffer: each draw's vertex streams, its indices (quad
// lists converted to triangle lists), its shader constants (once per distinct set) and room for
// its shared block (written while recording, when texture indices are known); pieces 256-byte
// aligned. The buffer grows when needed (its fence has been waited on).
void UploadGeometry(Frame& f, const draws::Frame& frame) {
  auto align = [](size_t v) { return (v + 255) & ~size_t(255); };
  constexpr size_t kConstantBytes = 256 * 16;
  std::vector<std::vector<uint32_t>> quads(frame.draws.size());
  std::unordered_map<const draws::Constants*, size_t> constant_offsets;
  size_t need = 0;
  for (size_t i = 0; i < frame.draws.size(); ++i) {
    const draws::Draw& d = frame.draws[i];
    for (const draws::Stream& st : d.streams) need += align(st.bytes.size());
    if (d.primitive == 13) {  // quad list: two triangles a quad
      const uint32_t n = d.index_count ? d.index_count : d.vertex_count;
      auto index = [&](uint32_t k) -> uint32_t {
        if (!d.index_count) return k;
        uint32_t v = 0;
        std::memcpy(&v, d.indices.data() + size_t(k) * (d.index32 ? 4 : 2), d.index32 ? 4 : 2);
        return v;
      };
      for (uint32_t q = 0; q + 3 < n; q += 4)
        for (uint32_t k : {0u, 1u, 2u, 0u, 2u, 3u}) quads[i].push_back(index(q + k));
      need += align(quads[i].size() * 4);
    } else {
      need += align(d.indices.size());
    }
    if (d.constants && constant_offsets.emplace(d.constants.get(), 0).second)
      need += 2 * kConstantBytes;
    need += align(kSharedBytes);
  }
  need += 256 * 16 + align(kSharedBytes);  // the display gamma pass
  need += 2 * 16 + align(kSharedBytes);      // the FXAA pass
  if (need > f.geometry_capacity) {
    if (f.geometry) g.vk.vkDestroyBuffer(g.device, f.geometry, nullptr);
    if (f.geometry_memory) g.vk.vkFreeMemory(g.device, f.geometry_memory, nullptr);
    f.geometry = VK_NULL_HANDLE;
    f.geometry_memory = VK_NULL_HANDLE;
    f.geometry_mapped = nullptr;
    f.geometry_capacity = 0;
    f.geometry_address = 0;
    const size_t size = std::max<size_t>(align(need + need / 2), 1u << 20);
    VkBufferCreateInfo buffer{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    buffer.size = size;
    buffer.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT |
                   (g.can_draw ? VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT : 0);
    if (g.vk.vkCreateBuffer(g.device, &buffer, nullptr, &f.geometry) != VK_SUCCESS) return;
    VkMemoryRequirements req;
    g.vk.vkGetBufferMemoryRequirements(g.device, f.geometry, &req);
    VkMemoryAllocateFlagsInfo flags{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO};
    flags.flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;
    VkMemoryAllocateInfo alloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    alloc.pNext = g.can_draw ? &flags : nullptr;
    alloc.allocationSize = req.size;
    void* mapped = nullptr;
    if (!FindMemory(req.memoryTypeBits,
                    VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                    &alloc.memoryTypeIndex) ||
        g.vk.vkAllocateMemory(g.device, &alloc, nullptr, &f.geometry_memory) != VK_SUCCESS ||
        g.vk.vkBindBufferMemory(g.device, f.geometry, f.geometry_memory, 0) != VK_SUCCESS ||
        g.vk.vkMapMemory(g.device, f.geometry_memory, 0, VK_WHOLE_SIZE, 0, &mapped) != VK_SUCCESS) {
      REXLOG_ERROR("[sf3 native] no geometry buffer of {} bytes", size);
      return;
    }
    f.geometry_mapped = static_cast<uint8_t*>(mapped);
    f.geometry_capacity = size;
    if (g.can_draw) {
      VkBufferDeviceAddressInfo address{VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO};
      address.buffer = f.geometry;
      f.geometry_address = g.vk.vkGetBufferDeviceAddress(g.device, &address);
    }
  }
  g.geometry_draws.assign(frame.draws.size(), {});
  if (!f.geometry_mapped) return;
  constant_offsets.clear();
  size_t offset = 0;
  auto put = [&](const void* data, size_t size) {
    std::memcpy(f.geometry_mapped + offset, data, size);
    const size_t at = offset;
    offset += align(size);
    return at;
  };
  for (size_t i = 0; i < frame.draws.size(); ++i) {
    const draws::Draw& d = frame.draws[i];
    GeometryDraw& gd = g.geometry_draws[i];
    for (const draws::Stream& st : d.streams) gd.stream_offsets.push_back(put(st.bytes.data(), st.bytes.size()));
    if (!quads[i].empty()) {
      gd.index_offset = put(quads[i].data(), quads[i].size() * 4);
      gd.index_count = static_cast<uint32_t>(quads[i].size());
      gd.index32 = true;
    } else if (!d.indices.empty()) {
      gd.index_offset = put(d.indices.data(), d.indices.size());
      gd.index_count = d.index_count;
      gd.index32 = d.index32;
    }
    if (d.constants) {
      auto [it, added] = constant_offsets.emplace(d.constants.get(), offset);
      if (added) {
        put(d.constants->vs.data(), kConstantBytes);
        put(d.constants->ps.data(), kConstantBytes);
      }
      gd.vs_constants = it->second;
      gd.ps_constants = it->second + kConstantBytes;
    }
    gd.shared = offset;
    offset += align(kSharedBytes);
    gd.uploaded = d.constants != nullptr;
  }
  // The display gamma ramp, as 256 float4 (red, green, blue, unused), and the pass's shared block.
  std::array<uint16_t, 768> ramp;
  uint32_t generation = 0;
  g.display.have_ramp = draws::GammaRamp(&ramp, &generation);
  if (g.display.have_ramp) {
    std::array<float, 256 * 4> values{};
    for (int i = 0; i < 256; ++i)
      for (int c = 0; c < 3; ++c) values[4 * i + c] = float(ramp[256 * c + i] >> 6) / 1023.0f;
    g.display.ramp_offset = put(values.data(), sizeof(values));
    g.display.shared_offset = offset;
    offset += align(kSharedBytes);
  }
  // The FXAA pass's constants and shared block, filled in when the pass is recorded.
  {
    const std::array<float, 8> zero{};
    g.fxaa.constants_offset = put(zero.data(), sizeof(zero));
    g.fxaa.shared_offset = offset;
    offset += align(kSharedBytes);
  }
  ++g.geometry_frames;
  g.geometry_bytes += offset;
  if (g.geometry_frames % 600 == 0) {
    REXLOG_INFO("[sf3 native] geometry: {} draws, {} KiB uploaded per frame (last 600 frames)",
                frame.draws.size(), g.geometry_bytes / 600 / 1024);
    g.geometry_bytes = 0;
  }
}

// SF3_NATIVE_WIREFRAME=1: the edges of every screen-space draw (menus, sprites), from the captured
// positions: a check of the vertex capture before anything draws with it.
void BuildWireframe(const draws::Frame& frame) {
  std::vector<float> lines;
  for (const draws::Draw& d : frame.draws) {
    if (!d.screen_space) continue;
    const draws::Element* pos = nullptr;
    for (const draws::Element& e : d.elements)
      if (e.usage == 0 && e.usage_index == 0) pos = &e;
    if (!pos) continue;
    uint32_t size = 0;
    draws::TypeName(pos->type, &size);
    if (pos->type != 0x2C23A5 && pos->type != 0x2A23B9 && pos->type != 0x1A23A6) continue;
    const draws::Stream* st = nullptr;
    for (const draws::Stream& s : d.streams)
      if (s.index == pos->stream) st = &s;
    if (!st || st->bytes.empty()) continue;
    auto vertex = [&](uint32_t i, float* xy) {
      if (i >= st->vertices || size_t(i) * st->stride + pos->offset + 8 > st->bytes.size()) return false;
      std::memcpy(xy, st->bytes.data() + size_t(i) * st->stride + pos->offset, 8);
      return true;
    };
    const uint32_t n = d.index_count ? d.index_count : d.vertex_count;
    auto index = [&](uint32_t i) -> uint32_t {
      if (!d.index_count) return i;
      uint32_t v = 0;
      std::memcpy(&v, d.indices.data() + size_t(i) * (d.index32 ? 4 : 2), d.index32 ? 4 : 2);
      return v;
    };
    auto edge = [&](uint32_t a, uint32_t b) {
      float p[2], q[2];
      if (lines.size() < 4 * 20000 && vertex(index(a), p) && vertex(index(b), q))
        lines.insert(lines.end(), {p[0], p[1], q[0], q[1]});
    };
    switch (d.primitive) {
      case 4:  // triangle list
      case 8:  // rect list (three corners)
        for (uint32_t i = 0; i + 2 < n; i += 3) { edge(i, i + 1); edge(i + 1, i + 2); edge(i + 2, i); }
        break;
      case 5:  // fan
        for (uint32_t i = 1; i + 1 < n; ++i) { edge(0, i); edge(i, i + 1); edge(i + 1, 0); }
        break;
      case 6:  // strip
        for (uint32_t i = 0; i + 2 < n; ++i) { edge(i, i + 1); edge(i + 1, i + 2); edge(i + 2, i); }
        break;
      case 13:  // quad list
        for (uint32_t i = 0; i + 3 < n; i += 4) { edge(i, i + 1); edge(i + 1, i + 2); edge(i + 2, i + 3); edge(i + 3, i); }
        break;
      default:
        break;
    }
  }
  std::lock_guard lock(g.viewer_mutex);
  g.wireframe = std::move(lines);
}

// The game's picture: its frame's last full-screen resolve (the front buffer), behind the
// overlays.
class GameView final : public rex::ui::DialogBase {
 public:
  bool Draw(ImGuiIO& io) override {
    std::lock_guard lock(g.viewer_mutex);
    if (!g.front_view) return true;
    // gpu.xenos.present_letterbox ("Keep aspect ratio"), as ReXGlue's presenter: 16:9 with black
    // bars, else stretched to the window.
    static rex::SettingBase* const letterbox = [] {
      auto s = REX_SETTINGS().Find("gpu.xenos.present_letterbox");
      return s ? *s : nullptr;
    }();
    ImVec2 min{0, 0}, max = io.DisplaySize;
    if (letterbox && letterbox->GetText() == "true" && io.DisplaySize.y > 0) {
      const float aspect = 16.0f / 9.0f, window = io.DisplaySize.x / io.DisplaySize.y;
      if (window > aspect) {
        const float w = io.DisplaySize.y * aspect;
        min.x = std::floor((io.DisplaySize.x - w) / 2);
        max.x = min.x + w;
      } else {
        const float h = io.DisplaySize.x / aspect;
        min.y = std::floor((io.DisplaySize.y - h) / 2);
        max.y = min.y + h;
      }
    }
    ImGui::GetBackgroundDrawList()->AddImage(g.front_view, min, max);
    return true;
  }
};

class WireframeView final : public rex::ui::DialogBase {
 public:
  bool Draw(ImGuiIO& io) override {
    std::lock_guard lock(g.viewer_mutex);
    ImDrawList* list = ImGui::GetForegroundDrawList();
    const float sx = io.DisplaySize.x / 1280.0f, sy = io.DisplaySize.y / 720.0f;
    for (size_t i = 0; i + 3 < g.wireframe.size(); i += 4)
      list->AddLine({g.wireframe[i] * sx, g.wireframe[i + 1] * sy},
                    {g.wireframe[i + 2] * sx, g.wireframe[i + 3] * sy}, IM_COL32(80, 255, 120, 200));
    return true;
  }
};

// The texture viewer's thumbnails: an ImGui descriptor for each uploaded texture.
void PublishViewer() {
  if (!g.imgui_ready) return;
  if (!g.sampler) {
    VkSamplerCreateInfo info{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
    info.magFilter = VK_FILTER_LINEAR;
    info.minFilter = VK_FILTER_LINEAR;
    info.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    info.addressModeU = info.addressModeV = info.addressModeW =
        VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    info.maxLod = VK_LOD_CLAMP_NONE;
    if (g.vk.vkCreateSampler(g.device, &info, nullptr, &g.sampler) != VK_SUCCESS) return;
  }
  std::lock_guard lock(g.viewer_mutex);
  for (GpuTexture& t : g.textures) {
    if (t.imgui) continue;
    t.imgui = ImGui_ImplVulkan_AddTexture(g.sampler, t.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    if (!t.imgui) return;
    g.viewer.push_back({reinterpret_cast<ImTextureID>(t.imgui), t.info.width, t.info.height,
                        t.info.description});
  }
  for (ResolveTarget& r : g.resolve_targets) {
    GpuTexture& t = r.texture;
    if (!t.imgui && t.view) {
      t.imgui = ImGui_ImplVulkan_AddTexture(g.sampler, t.view, VK_IMAGE_LAYOUT_GENERAL);
      if (!t.imgui) return;
      g.viewer.push_back({reinterpret_cast<ImTextureID>(t.imgui), t.info.width, t.info.height,
                          t.info.description});
    }
    if (r.address == g.front_address && t.view) {
      if (!r.opaque) {
        VkImageViewCreateInfo v{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        v.image = t.image;
        v.viewType = VK_IMAGE_VIEW_TYPE_2D;
        v.format = ResolveFormat(r.format);
        v.components = {VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY,
                        VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_ONE};
        v.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        if (g.vk.vkCreateImageView(g.device, &v, nullptr, &r.opaque) != VK_SUCCESS)
          r.opaque = VK_NULL_HANDLE;
        else
          r.opaque_imgui = ImGui_ImplVulkan_AddTexture(g.sampler, r.opaque, VK_IMAGE_LAYOUT_GENERAL);
      }
      if (r.opaque_imgui) g.front_view = reinterpret_cast<ImTextureID>(r.opaque_imgui);
    }
  }
  if (g.display.drawn) {
    if (!g.display.imgui)
      g.display.imgui = ImGui_ImplVulkan_AddTexture(g.sampler, g.display.view, VK_IMAGE_LAYOUT_GENERAL);
    if (g.display.imgui) g.front_view = reinterpret_cast<ImTextureID>(g.display.imgui);
  }
  if (g.fxaa.drawn) {
    if (!g.fxaa.imgui)
      g.fxaa.imgui = ImGui_ImplVulkan_AddTexture(g.sampler, g.fxaa.view, VK_IMAGE_LAYOUT_GENERAL);
    if (g.fxaa.imgui) g.front_view = reinterpret_cast<ImTextureID>(g.fxaa.imgui);
  }
}

// SF3_NATIVE_TEXTURES=1: a window with every texture the native renderer has uploaded.
class TextureViewer final : public rex::ui::DialogBase {
 public:
  bool Draw(ImGuiIO& io) override {
    ImGui::SetNextWindowPos({10, 10}, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize({io.DisplaySize.x * 0.6f, io.DisplaySize.y * 0.8f},
                             ImGuiCond_FirstUseEver);
    std::lock_guard lock(g.viewer_mutex);
    ImGui::Begin("Native textures", nullptr, ImGuiWindowFlags_NoSavedSettings);
    ImGui::Text("%zu textures", g.viewer.size());
    const float box = 112.0f;
    const int columns =
        std::max(1, static_cast<int>(ImGui::GetContentRegionAvail().x / (box + 8.0f)));
    for (size_t i = 0; i < g.viewer.size(); ++i) {
      const ViewerEntry& e = g.viewer[i];
      const float scale = box / static_cast<float>(std::max(e.width, e.height));
      ImGui::ImageWithBg(ImTextureRef(e.id), {e.width * scale, e.height * scale}, {0, 0}, {1, 1},
                         {0.35f, 0.35f, 0.4f, 1});
      if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", e.description.c_str());
      if ((i + 1) % columns != 0) ImGui::SameLine(0, 8.0f);
    }
    ImGui::End();
    return true;
  }
};


// The emulated renderer's video settings, read once the device is known: the resolution scale
// (1-4, both ways, as large as the device's images allow), MSAA from sf3.battle_msaa (the game then
// draws one pass without its own MSAA, sf3_render.cpp, and the host GPU adds 4x), anisotropic
// filtering and VSync.
void ReadVideoSettings() {
  auto number = [](const char* name, double fallback) {
    const std::string text = SettingText(name);
    return text.empty() ? fallback : std::strtod(text.c_str(), nullptr);
  };
  VkPhysicalDeviceProperties props;
  g.vk.vkGetPhysicalDeviceProperties(g.physical, &props);
  const uint32_t largest = props.limits.maxImageDimension2D;
  g.scale_x = std::clamp(int32_t(number("gpu.resolution_scale_x", 1)), 1, 4);
  g.scale_y = std::clamp(int32_t(number("gpu.resolution_scale_y", 1)), 1, 4);
  while (g.scale_x > 1 && 1280u * uint32_t(g.scale_x) > largest) --g.scale_x;
  while (g.scale_y > 1 && 2048u * uint32_t(g.scale_y) > largest) --g.scale_y;
  if (SettingText("sf3.battle_msaa") == "true") {
    const VkSampleCountFlags ok =
        props.limits.framebufferColorSampleCounts & props.limits.framebufferDepthSampleCounts;
    g.samples = (ok & VK_SAMPLE_COUNT_4_BIT)   ? VK_SAMPLE_COUNT_4_BIT
                : (ok & VK_SAMPLE_COUNT_2_BIT) ? VK_SAMPLE_COUNT_2_BIT
                                               : VK_SAMPLE_COUNT_1_BIT;
  }
  g.anisotropy = int32_t(number("gpu.anisotropic_override", 3));
  g.vsync = SettingText("gpu.vsync") != "false";
  REXLOG_INFO("[sf3 native] video: resolution scale {}x{}, MSAA {}x, anisotropic filtering {} "
              "(device up to {}x), VSync {}",
              g.scale_x, g.scale_y, int(g.samples),
              g.anisotropy < 0 ? std::string("as the game sets it")
                               : g.anisotropy == 0 ? std::string("off")
                                                   : std::format("{}x", 1 << (g.anisotropy - 1)),
              g.max_anisotropy, g.vsync ? "on" : "off");
}

bool Init() {
  auto window = g.ui->GetNativeWindow();
  if (!window) return Fail("getting the window");
  g.window = *window;
  if (!(LoadLoader() && CreateInstance() && CreateSurface() && PickDevice() && CreateDevice()))
    return false;
  ReadVideoSettings();
  LoadShaders();
  if (g.can_draw && !CreateBindless()) {
    REXLOG_ERROR("[sf3 native] creating the texture heaps failed: no draws");
    g.can_draw = false;
  }
  CreateSwapchain();  // may wait for a later frame while the window is minimized
  return !g.failed;
}

// SF3_DUMP_FRAME=<game frame>: after that frame's passes, every 8888 resolve target is copied out
// and written to SF3_DUMP_DIR (default: the working folder) as <address>.ppm (colour) and
// <address>_a.pgm (alpha), for checking a frame's intermediate images.
struct Dump {
  VkBuffer buffer = VK_NULL_HANDLE;
  VkDeviceMemory memory = VK_NULL_HANDLE;
  std::vector<std::tuple<uint32_t, uint32_t, uint32_t, VkDeviceSize>> images;  // address, w, h, offset
};

bool RecordDump(VkCommandBuffer cmd, Dump& dump) {
  VkDeviceSize size = 0;
  for (const ResolveTarget& r : g.resolve_targets)
    if (r.format == 6) {
      dump.images.emplace_back(r.address, r.texture.info.width, r.texture.info.height, size);
      size += VkDeviceSize(r.texture.info.width) * r.texture.info.height * 4;
    }
  if (!size) return false;
  VkBufferCreateInfo buffer{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
  buffer.size = size;
  buffer.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
  if (g.vk.vkCreateBuffer(g.device, &buffer, nullptr, &dump.buffer) != VK_SUCCESS) return false;
  VkMemoryRequirements req{};
  g.vk.vkGetBufferMemoryRequirements(g.device, dump.buffer, &req);
  VkMemoryAllocateInfo alloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
  alloc.allocationSize = req.size;
  if (!FindMemory(req.memoryTypeBits,
                  VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                  &alloc.memoryTypeIndex) ||
      g.vk.vkAllocateMemory(g.device, &alloc, nullptr, &dump.memory) != VK_SUCCESS ||
      g.vk.vkBindBufferMemory(g.device, dump.buffer, dump.memory, 0) != VK_SUCCESS)
    return false;
  FullBarrier(cmd);
  size_t i = 0;
  for (const ResolveTarget& r : g.resolve_targets) {
    if (r.format != 6) continue;
    VkBufferImageCopy copy{};
    copy.bufferOffset = std::get<3>(dump.images[i++]);
    copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    copy.imageExtent = {r.texture.info.width, r.texture.info.height, 1};
    g.vk.vkCmdCopyImageToBuffer(cmd, r.texture.image, VK_IMAGE_LAYOUT_GENERAL, dump.buffer, 1,
                                &copy);
  }
  FullBarrier(cmd);
  return true;
}

void WriteDump(Dump& dump, uint64_t frame) {
  void* mapped = nullptr;
  if (g.vk.vkMapMemory(g.device, dump.memory, 0, VK_WHOLE_SIZE, 0, &mapped) == VK_SUCCESS) {
    const char* dir = std::getenv("SF3_DUMP_DIR");
    const std::string folder = dir ? dir : ".";
    for (const auto& [address, w, h, offset] : dump.images) {
      const uint8_t* src = static_cast<const uint8_t*>(mapped) + offset;
      std::string rgb = std::format("P6\n{} {}\n255\n", w, h), a = std::format("P5\n{} {}\n255\n", w, h);
      for (size_t k = 0; k < size_t(w) * h; ++k) {
        rgb.append(reinterpret_cast<const char*>(src + 4 * k), 3);
        a.push_back(static_cast<char>(src[4 * k + 3]));
      }
      const std::string base = std::format("{}/f{}_{:08X}_{}x{}", folder, frame, address, w, h);
      if (FILE* file = std::fopen((base + ".ppm").c_str(), "wb")) {
        std::fwrite(rgb.data(), 1, rgb.size(), file);
        std::fclose(file);
      }
      if (FILE* file = std::fopen((base + "_a.pgm").c_str(), "wb")) {
        std::fwrite(a.data(), 1, a.size(), file);
        std::fclose(file);
      }
    }
    g.vk.vkUnmapMemory(g.device, dump.memory);
    REXLOG_INFO("[sf3 native] frame {}: {} resolve targets written to {}", frame,
                dump.images.size(), folder);
  }
  g.vk.vkDestroyBuffer(g.device, dump.buffer, nullptr);
  g.vk.vkFreeMemory(g.device, dump.memory, nullptr);
}

// Draws and presents one frame; false when there was nothing to draw to (minimized, resizing).
bool Present() {
  if ((g.presented & 15) == 0) {  // gpu.vsync and the post effect can change while the game runs
    const std::string effect = SettingText("gpu.xenos.swap_post_effect");
    g.fxaa.mode = effect == "fxaa" ? 1 : effect == "fxaa_extreme" ? 2 : 0;
    const bool vsync = SettingText("gpu.vsync") != "false";
    if (vsync != g.vsync) {
      g.vsync = vsync;
      g.resize = true;
    }
  }
  if ((g.resize || !g.swapchain) && !CreateSwapchain()) return false;
  Frame& f = g.frames[g.frame_index];
  g.vk.vkWaitForFences(g.device, 1, &f.done, VK_TRUE, UINT64_MAX);

  uint32_t image = 0;
  VkResult r = g.vk.vkAcquireNextImageKHR(g.device, g.swapchain, UINT64_MAX, f.acquired,
                                          VK_NULL_HANDLE, &image);
  if (r == VK_ERROR_OUT_OF_DATE_KHR) {
    g.resize = true;
    return false;
  }
  if (r != VK_SUCCESS && r != VK_SUBOPTIMAL_KHR) {
    Fail("vkAcquireNextImageKHR", r);
    return false;
  }
  g.vk.vkResetFences(g.device, 1, &f.done);
  const bool fresh = !g.game_frame_uploaded && g.game_frame;
  if (fresh) {
    UploadGeometry(f, *g.game_frame);
    g.game_frame_uploaded = true;
  }

  VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
  begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
  g.vk.vkBeginCommandBuffer(f.cmd, &begin);
  if (fresh) RunPasses(f.cmd, f, *g.game_frame);
  static const uint64_t dump_frame = [] {
    const char* v = std::getenv("SF3_DUMP_FRAME");
    return v ? std::strtoull(v, nullptr, 10) : 0;
  }();
  Dump dump;
  const bool dumping = fresh && dump_frame && g.game_frame->number == dump_frame &&
                       RecordDump(f.cmd, dump);
  // A dark colour drifting with the game's frames: a full cycle every 240 (8 s at 30 fps).
  uint64_t game_frames;
  {
    std::lock_guard lock(g.mutex);
    game_frames = g.game_frames;
  }
  const float t = static_cast<float>(game_frames % 240) / 240.0f * 6.2831853f;
  VkClearValue clear{};
  clear.color.float32[0] = 0.10f + 0.08f * std::sin(t);
  clear.color.float32[1] = 0.10f + 0.08f * std::sin(t + 2.094f);
  clear.color.float32[2] = 0.16f + 0.08f * std::sin(t + 4.189f);
  clear.color.float32[3] = 1.0f;
  VkRenderPassBeginInfo pass{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
  pass.renderPass = g.render_pass;
  pass.framebuffer = g.framebuffers[image];
  pass.renderArea.extent = g.extent;
  pass.clearValueCount = 1;
  pass.pClearValues = &clear;
  g.vk.vkCmdBeginRenderPass(f.cmd, &pass, VK_SUBPASS_CONTENTS_INLINE);
  g.overlay.cmd = f.cmd;
  g.ui->DrawOverlays(g.overlay);  // builds the ImGui frame on the UI thread, draws it here
  g.vk.vkCmdEndRenderPass(f.cmd);
  g.vk.vkEndCommandBuffer(f.cmd);

  VkPipelineStageFlags wait_stage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
  VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
  submit.waitSemaphoreCount = 1;
  submit.pWaitSemaphores = &f.acquired;
  submit.pWaitDstStageMask = &wait_stage;
  submit.commandBufferCount = 1;
  submit.pCommandBuffers = &f.cmd;
  submit.signalSemaphoreCount = 1;
  submit.pSignalSemaphores = &g.rendered[image];
  if (r = g.vk.vkQueueSubmit(g.queue, 1, &submit, f.done); r != VK_SUCCESS) {
    Fail("vkQueueSubmit", r);
    return false;
  }
  if (dumping) {
    g.vk.vkWaitForFences(g.device, 1, &f.done, VK_TRUE, UINT64_MAX);
    WriteDump(dump, dump_frame);
  }

  VkPresentInfoKHR present{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
  present.waitSemaphoreCount = 1;
  present.pWaitSemaphores = &g.rendered[image];
  present.swapchainCount = 1;
  present.pSwapchains = &g.swapchain;
  present.pImageIndices = &image;
  r = g.vk.vkQueuePresentKHR(g.queue, &present);
  if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) {
    g.resize = true;
  } else if (r != VK_SUCCESS) {
    Fail("vkQueuePresentKHR", r);
    return false;
  }
  // X11 reports a new size only through the surface; check it now and then.
  if ((g.presented & 31) == 0) {
    VkSurfaceCapabilitiesKHR caps;
    if (g.vk.vkGetPhysicalDeviceSurfaceCapabilitiesKHR(g.physical, g.surface, &caps) ==
        VK_SUCCESS) {
      VkExtent2D want = caps.currentExtent.width == UINT32_MAX ? WindowExtent() : caps.currentExtent;
      if (want.width != g.extent.width || want.height != g.extent.height) g.resize = true;
    }
  }
  g.frame_index = (g.frame_index + 1) % kFramesInFlight;
  ++g.presented;
  return true;
}

// ImGui's Vulkan backend, on the first overlay frame (the ImGui context is ReXGlue's, shared
// through librexbase).
bool InitImGui() {
  if (!ImGui_ImplVulkan_LoadFunctions(
          VK_API_VERSION_1_1,
          [](const char* name, void*) { return g.vk.vkGetInstanceProcAddr(g.instance, name); }))
    return false;
  ImGui_ImplVulkan_InitInfo info{};
  info.ApiVersion = VK_API_VERSION_1_1;
  info.Instance = g.instance;
  info.PhysicalDevice = g.physical;
  info.Device = g.device;
  info.QueueFamily = g.queue_family;
  info.Queue = g.queue;
  info.DescriptorPoolSize = 2048;  // the backend's own pool: the font atlas, the texture viewer
  info.MinImageCount = 2;
  info.ImageCount = static_cast<uint32_t>(std::max<size_t>(2, g.images.size()));
  info.PipelineInfoMain.RenderPass = g.render_pass;
  info.PipelineInfoMain.Subpass = 0;
  info.PipelineInfoMain.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
  return ImGui_ImplVulkan_Init(&info);
}

void Overlay::RenderOverlays(ImDrawData& draw_data) {
  if (!g.imgui_ready && !g.imgui_failed) {
    g.imgui_ready = InitImGui();
    g.imgui_failed = !g.imgui_ready;
    if (g.imgui_failed) REXLOG_ERROR("[sf3 native] ImGui's Vulkan backend did not start: no overlays");
  }
  if (g.imgui_ready) ImGui_ImplVulkan_RenderDrawData(&draw_data, cmd);
}

}  // namespace

bool Enabled() {
#ifndef SF3_RETAIL
  return false;  // the frame hook (sf3_present.cpp) exists only in the retail build
#endif
  // The null driver is the native renderer's: the driver is chosen by the time this is first asked
  // (after Init), from gpu.driver (main.cpp sets its default).
  static const bool on = [] {
    auto driver = REX_SETTINGS().Find("gpu.driver");
    return driver && (*driver)->GetText() == "null";
  }();
  return on;
}

// The present thread: presents frame after frame at the display's pace (FIFO), with the overlays
// on top, from before the launcher until the game stops. The game only counts its frames
// (OnFrame) and never waits for the display, so a hidden window (which XWayland lets present only
// once a second) does not slow it down.
void PresentThread() {
  while (true) {
    {
      std::lock_guard lock(g.mutex);
      if (g.stop) break;
    }
    if (!g.ready && !g.failed) g.ready = Init();
    if (g.ready && !g.failed) {
      UploadTextures();
      PublishViewer();
      if (auto frame = draws::TakeFrame()) {
        draws::Resolve(*frame);
        if (g.wireframe_on) BuildWireframe(*frame);
        g.game_frame = std::move(frame);
        g.game_frame_uploaded = false;
      }
    }
    const bool presented = g.ready && !g.failed && Present();
    if (g.failed) break;
    if (!presented) {
      std::unique_lock lock(g.mutex);
      g.wake.wait_for(lock, std::chrono::milliseconds(5), [] { return g.stop; });
    }
  }
  if (g.device) g.vk.vkDeviceWaitIdle(g.device);
  if (g.imgui_ready) ImGui_ImplVulkan_Shutdown();
  for (auto& [name, module] : g.shaders) g.vk.vkDestroyShaderModule(g.device, module, nullptr);
  g.shaders.clear();
  {
    std::lock_guard lock(g.viewer_mutex);
    g.viewer.clear();
  }
  DestroyBindless();
  for (GpuTexture& t : g.textures) DestroyTexture(t);
  g.textures.clear();
  for (RenderTarget& rt : g.render_targets) DestroyRenderTarget(rt);
  g.render_targets.clear();
  std::fill(std::begin(g.bound_colour), std::end(g.bound_colour), nullptr);
  g.bound_depth = nullptr;
  for (ResolveTarget& r : g.resolve_targets) {
    if (r.opaque) g.vk.vkDestroyImageView(g.device, r.opaque, nullptr);
    DestroyTexture(r.texture);
  }
  g.resolve_targets.clear();
  for (Frame& f : g.frames) {
    if (f.geometry) g.vk.vkDestroyBuffer(g.device, f.geometry, nullptr);
    if (f.geometry_memory) g.vk.vkFreeMemory(g.device, f.geometry_memory, nullptr);
    f.geometry = VK_NULL_HANDLE;
    f.geometry_memory = VK_NULL_HANDLE;
    f.geometry_mapped = nullptr;
    f.geometry_capacity = 0;
  }
  if (g.sampler) g.vk.vkDestroySampler(g.device, g.sampler, nullptr);
  g.sampler = VK_NULL_HANDLE;
  g.imgui_ready = false;
}

// gpu.vulkan.device belongs to ReXGlue's Vulkan driver, which is not loaded when the native
// renderer runs (the null driver is). The renderer then registers the same setting itself, so the
// config file, REX_GPU_VULKAN_DEVICE, --gpu.vulkan.device and the launcher reach it.
class GpuChoice : public rex::SettingOwner {
 public:
  GpuChoice() : SettingOwner("gpu.vulkan") {}
  // Not kInitOnly as the driver's: registered after the modules init, a start-only setting would
  // refuse the value it was given. Read once, when the renderer picks its GPU.
  REX_SETTING(i32, device, -1, "Physical device index, -1 selects automatically",
              rex::Range{-1, 15}, rex::kRequiresRestart);
};

void Attach(rex::ui::IUISystem& ui, rex::gpu::IGraphicsSystem& graphics) {
  if (!REX_SETTINGS().Find("gpu.vulkan.device")) {
    static GpuChoice choice;
    if (auto r = REX_SETTINGS().Register(choice); !r)
      REXLOG_WARN("[sf3 native] registering gpu.vulkan.device failed: the GPU is picked "
                  "automatically");
  }
  g.ui = &ui;
  g.graphics = &graphics;
  g.attached = true;
  draws::g_on = true;  // the draw capture, from the game's first frame
  g.thread = std::thread(PresentThread);
  if (const char* v = std::getenv("SF3_NATIVE_TEXTURES"); v && *v == '1')
    ui.AddDialog(std::make_unique<TextureViewer>());
  ui.AddDialog(std::make_unique<GameView>());
  if (const char* v = std::getenv("SF3_NATIVE_WIREFRAME"); v && *v == '1') {
    g.wireframe_on = true;
    ui.AddDialog(std::make_unique<WireframeView>());
  }
  REXLOG_INFO("[sf3 native] native renderer on: the {} driver runs the command stream",
              graphics.GetDriverName());
}

void Detach() {
  if (!g.attached) return;
  {
    std::lock_guard lock(g.mutex);
    g.stop = true;
  }
  g.wake.notify_one();
  if (g.thread.joinable()) g.thread.join();
  g.attached = false;
  REXLOG_INFO("[sf3 native] stopped after {} presents of {} game frames", g.presented,
              g.game_frames);
}

// gpu.frame_limit (frames a second, 0 for none): the game's render thread waits here, just before
// its swap, so the game draws no faster. The emulated renderer limits its presents instead, which
// the game then waits for; the native one never makes the game wait for the display.
void LimitFrameRate() {
  using Clock = std::chrono::steady_clock;
  static Clock::time_point next{}, checked{};
  static double limit = 0;
  const Clock::time_point now = Clock::now();
  if (now - checked > std::chrono::milliseconds(250)) {
    checked = now;
    limit = std::strtod(SettingText("gpu.frame_limit").c_str(), nullptr);
  }
  if (!(limit > 0)) {
    next = now;
    return;
  }
  const auto period =
      std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(1.0 / limit));
  next += period;
  if (next + period < now) next = now;  // fell behind (loading): start again from now
  std::this_thread::sleep_until(next);
}

std::vector<std::string> GpuNames() {
  std::lock_guard lock(g.mutex);
  return g.gpu_names;
}

void OnFrame() {
  if (!g.attached) return;
  {
    std::lock_guard lock(g.mutex);
    ++g.game_frames;
  }
  // IGraphicsSystem::ReportFrame only in Direct3D direct mode: otherwise the null driver runs the
  // command stream and counts each swap for the frame stats (the FPS counter) itself.
  draws::EndFrame();
  textures::NextFrame();
  if (d3d::Direct()) {
    g.graphics->ReportFrame();
    d3d::OnFrame();
  }
  LimitFrameRate();
}

}  // namespace sf3::native

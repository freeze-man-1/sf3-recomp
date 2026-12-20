// sf3 - the native renderer's graphics driver: ReXGlue's null Xenos driver with our own GPU
// interrupts. Retail build; the interrupt thread runs only in Direct3D direct mode (sf3_native_d3d.cpp).
//
// In direct mode nothing executes Direct3D's commands, so the interrupts its packets would raise
// never come; Direct3D's callbacks (821935F0's packets: a callback and its argument, written to
// the record at *(device +2A94) +10/+14, then interrupt 1 for a set of CPUs) are queued instead.
// They must run soon, on a thread of their own (not the one that queued them: Direct3D's streaming
// thread 8219E9A8 submits and then waits for its callback) and as the CPU the packet names (the
// callbacks pick per-CPU state by the processor number). ReXGlue raises interrupts that way only
// for a graphics driver: IGuestInterrupts, given at AttachTitle, starts host threads that may call
// the title and raises the title's graphics interrupt on them.
//
// So this module serves a graphics driver named "null", which ReXGlue then picks in place of its
// own (gpu.driver stays "null", as the launcher writes it). It creates ReXGlue's null driver
// (rexgpu-xenos-null, loaded as an ordinary module, main.cpp) and passes every call through,
// keeps the interrupts and runs the interrupt thread (d3d::RunInterrupts).

#ifdef SF3_RETAIL

#include "sf3_native_d3d.h"
#include "sf3_native_driver.h"

#include <memory>
#include <optional>

#include <rex/driver_module.h>
#include <rex/gpu/xenos_graphics_driver.h>
#include <rex/guest.h>
#include <rex/logging/log_category.h>
#include <rex/module.h>

namespace sf3::native::driver {
namespace {

// The factory our module connected with; from Init on it finds every module's interfaces.
rex::IInterfaceFactory* g_factory = nullptr;

class Driver final : public rex::gpu::IXenosGraphicsDriver {
 public:
  std::string_view GetName() const override { return "null"; }

  rex::Result<void> Initialize(rex::IDriverContext& context) override {
    rex::IInterfaceFactory* factory = g_factory;
    if (!factory) return rex::Err(rex::ErrorCategory::kNotFound, "sf3 driver: no interface factory");
    for (rex::IDriverModule* module : factory->FindAll<rex::IDriverModule>()) {
      for (const rex::DriverRegistration& r : module->GetDrivers()) {
        if (r.type != rex::DriverType::kGraphics || r.family != rex::GraphicsFamily::kXenos ||
            r.name != "null" || r.create == &Create)
          continue;
        inner_ = r.create();
      }
    }
    if (!inner_) return rex::Err(rex::ErrorCategory::kNotFound, "sf3 driver: ReXGlue's null driver (rexgpu-xenos-null) not loaded");
    xenos_ = static_cast<rex::gpu::IGraphicsDriver*>(inner_.get())->AsXenos();
    if (!xenos_) return rex::Err(rex::ErrorCategory::kNotFound, "sf3 driver: the null driver is not a Xenos driver");
    REXLOG_INFO("[sf3 driver] ReXGlue's null driver, with the native renderer's GPU interrupts");
    return inner_->Initialize(context);
  }

  void Shutdown() override { inner_->Shutdown(); }

  rex::Result<void> SetSurface(const rex::NativeWindow& window) override {
    return xenos_->SetSurface(window);
  }

  rex::Result<void> AttachTitle(const rex::TitleInfo& info, rex::IPhysicalMemory& memory,
                                rex::IPhysicalWriteWatch& watch,
                                rex::IGuestInterrupts& interrupts) override {
    REX_TRY_VOID(xenos_->AttachTitle(info, memory, watch, interrupts));
    if (d3d::Direct()) {
      auto thread = interrupts.StartHostThread(
          "sf3 GPU interrupts",
          [&interrupts](std::stop_token stop) { d3d::RunInterrupts(interrupts, stop); });
      if (!thread) return rex::Err(rex::ErrorCategory::kNotFound, "sf3 driver: the interrupt thread did not start");
      thread_.emplace(std::move(*thread));
    }
    return {};
  }

  void DetachTitle() override {
    thread_.reset();  // stops and joins it
    xenos_->DetachTitle();
  }

  rex::gpu::FrameStatus WaitForFrame(rex::u32 timeout_ms) override {
    return xenos_->WaitForFrame(timeout_ms);
  }
  void ResizeSurface(rex::u32 width, rex::u32 height) override {
    xenos_->ResizeSurface(width, height);
  }
  bool BeginPresent() override { return xenos_->BeginPresent(); }
  void EndPresent() override { xenos_->EndPresent(); }
  void RenderOverlays(ImDrawData& draw_data) override { xenos_->RenderOverlays(draw_data); }

  void InitializeRingBuffer(rex::u32 address, rex::u32 size_log2) override {
    xenos_->InitializeRingBuffer(address, size_log2);
  }
  void EnableReadPointerWriteBack(rex::u32 address, rex::u32 block_size_log2) override {
    xenos_->EnableReadPointerWriteBack(address, block_size_log2);
  }
  rex::u32 ReadRegister(rex::u32 index) override { return xenos_->ReadRegister(index); }
  void WriteRegister(rex::u32 index, rex::u32 value) override {
    xenos_->WriteRegister(index, value);
  }

  static std::unique_ptr<rex::IDriver> Create() { return std::make_unique<Driver>(); }

 private:
  std::unique_ptr<rex::IDriver> inner_;
  rex::gpu::IXenosGraphicsDriver* xenos_ = nullptr;
  std::optional<rex::ScopeGuard> thread_;
};

constexpr rex::DriverRegistration kDrivers[] = {
    {rex::DriverType::kGraphics, "null", rex::GraphicsFamily::kXenos, &Driver::Create}};

class Module final : public rex::IModule, public rex::IDriverModule {
 public:
  REX_MODULE_SERVES(rex::IDriverModule)
  std::string_view GetName() const override { return "sf3gpu"; }
  rex::Result<void> Connect(rex::IInterfaceFactory& factory) override {
    g_factory = &factory;
    return {};
  }
  void Disconnect() override { g_factory = nullptr; }
  rex::Result<void> Init() override { return {}; }
  void Shutdown() override {}
  rex::IInterface* QueryInterface(std::string_view name, rex::u32 version) override {
    return rex::FindModuleInterface<rex::IDriverModule>(*this, name, version);
  }
  std::span<const rex::DriverRegistration> GetDrivers() const override { return kDrivers; }
};

}  // namespace

rex::IModule& GetModule() {
  static Module module;
  return module;
}

}  // namespace sf3::native::driver

#endif  // SF3_RETAIL

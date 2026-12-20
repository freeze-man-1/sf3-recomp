// sf3 - the native renderer's graphics driver (sf3_native_driver.cpp). Retail build.

#pragma once

namespace rex {
class IModule;
}

namespace sf3::native::driver {

/**
 * The module that serves it, registered by the app (main.cpp), which then also loads
 * rexgpu-xenos-null, the driver it wraps.
 */
rex::IModule& GetModule();

}  // namespace sf3::native::driver

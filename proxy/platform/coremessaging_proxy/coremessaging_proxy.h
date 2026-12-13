#pragma once

// Phoenix clients do not load version.dll, they load CoreMessaging.dll. The same
// binary is copied under that name and forwards its exports to the system DLL.
namespace dp::platform::coremessaging_proxy
{
    void LoadOriginal();
} // namespace dp::platform::coremessaging_proxy

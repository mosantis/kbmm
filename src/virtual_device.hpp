#pragma once

#include <CoreGraphics/CoreGraphics.h>
#include <IOKit/hid/IOHIDUsageTables.h>
#include <stdint.h>

namespace KbMap {

class VirtualDevice {
public:
    VirtualDevice();
    ~VirtualDevice();
    
    bool initialize();
    void cleanup();
    
    bool post_key_event(uint32_t usage, bool key_down);
    
    // Get CGKeyCode for a given HID usage (for logging purposes)
    uint32_t hid_usage_to_cgkeycode(uint32_t usage) const;
    
private:
    bool initialized_;
    
    CGKeyCode hid_usage_to_cg_keycode(uint32_t usage) const;
};

} // namespace KbMap
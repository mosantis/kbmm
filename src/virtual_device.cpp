#include "virtual_device.hpp"
#include <iostream>
#include <unordered_map>

namespace KbMap {

VirtualDevice::VirtualDevice() : initialized_(false) {
}

VirtualDevice::~VirtualDevice() {
    cleanup();
}

bool VirtualDevice::initialize() {
    if (initialized_) {
        return true;
    }
    
    initialized_ = true;
    std::cout << "Virtual keyboard device initialized (using CGEvent)" << std::endl;
    return true;
}

void VirtualDevice::cleanup() {
    initialized_ = false;
}

bool VirtualDevice::post_key_event(uint32_t usage, bool key_down) {
    if (!initialized_) {
        std::cerr << "VirtualDevice: Not initialized" << std::endl;
        return false;
    }
    
    CGKeyCode keycode = hid_usage_to_cg_keycode(usage);
    
    if (keycode == 0xFFFF) { // Invalid keycode
        std::cerr << "VirtualDevice: Invalid CGKeyCode for usage " << usage << std::endl;
        return false;
    }
    
    // Create the key event (same as our working manual test)
    CGEventRef event = CGEventCreateKeyboardEvent(NULL, keycode, key_down);
    if (!event) {
        std::cerr << "VirtualDevice: Failed to create CGEvent" << std::endl;
        return false;
    }
    
    // Post exactly like our working manual test
    CGEventPost(kCGAnnotatedSessionEventTap, event);
    CFRelease(event);
    
    return true;
}

CGKeyCode VirtualDevice::hid_usage_to_cg_keycode(uint32_t usage) const {
    // Map common HID usage codes to macOS CGKeyCode
    static const std::unordered_map<uint32_t, CGKeyCode> usage_to_keycode = {
        // Letters
        {kHIDUsage_KeyboardA, 0x00},
        {kHIDUsage_KeyboardB, 0x0B},
        {kHIDUsage_KeyboardC, 0x08},
        {kHIDUsage_KeyboardD, 0x02},
        {kHIDUsage_KeyboardE, 0x0E},
        {kHIDUsage_KeyboardF, 0x03},
        {kHIDUsage_KeyboardG, 0x05},
        {kHIDUsage_KeyboardH, 0x04},
        {kHIDUsage_KeyboardI, 0x22},
        {kHIDUsage_KeyboardJ, 0x26},
        {kHIDUsage_KeyboardK, 0x28},
        {kHIDUsage_KeyboardL, 0x25},
        {kHIDUsage_KeyboardM, 0x2E},
        {kHIDUsage_KeyboardN, 0x2D},
        {kHIDUsage_KeyboardO, 0x1F},
        {kHIDUsage_KeyboardP, 0x23},
        {kHIDUsage_KeyboardQ, 0x0C},
        {kHIDUsage_KeyboardR, 0x0F},
        {kHIDUsage_KeyboardS, 0x01},
        {kHIDUsage_KeyboardT, 0x11},
        {kHIDUsage_KeyboardU, 0x20},
        {kHIDUsage_KeyboardV, 0x09},
        {kHIDUsage_KeyboardW, 0x0D},
        {kHIDUsage_KeyboardX, 0x07},
        {kHIDUsage_KeyboardY, 0x10},
        {kHIDUsage_KeyboardZ, 0x06},
        
        // Numbers
        {kHIDUsage_Keyboard1, 0x12},
        {kHIDUsage_Keyboard2, 0x13},
        {kHIDUsage_Keyboard3, 0x14},
        {kHIDUsage_Keyboard4, 0x15},
        {kHIDUsage_Keyboard5, 0x17},
        {kHIDUsage_Keyboard6, 0x16},
        {kHIDUsage_Keyboard7, 0x1A},
        {kHIDUsage_Keyboard8, 0x1C},
        {kHIDUsage_Keyboard9, 0x19},
        {kHIDUsage_Keyboard0, 0x1D},
        
        // Function keys
        {kHIDUsage_KeyboardF1, 0x7A},
        {kHIDUsage_KeyboardF2, 0x78},
        {kHIDUsage_KeyboardF3, 0x63},
        {kHIDUsage_KeyboardF4, 0x76},
        {kHIDUsage_KeyboardF5, 0x60},
        {kHIDUsage_KeyboardF6, 0x61},
        {kHIDUsage_KeyboardF7, 0x62},
        {kHIDUsage_KeyboardF8, 0x64},
        {kHIDUsage_KeyboardF9, 0x65},
        {kHIDUsage_KeyboardF10, 0x6D},
        {kHIDUsage_KeyboardF11, 0x67},
        {kHIDUsage_KeyboardF12, 0x6F},
        
        // Arrow keys
        {kHIDUsage_KeyboardUpArrow, 0x7E},
        {kHIDUsage_KeyboardDownArrow, 0x7D},
        {kHIDUsage_KeyboardLeftArrow, 0x7B},
        {kHIDUsage_KeyboardRightArrow, 0x7C},
        
        // Navigation keys
        {kHIDUsage_KeyboardHome, 0x73},
        {kHIDUsage_KeyboardEnd, 0x77},
        {kHIDUsage_KeyboardPageUp, 0x74},
        {kHIDUsage_KeyboardPageDown, 0x79},
        
        // Special keys
        {kHIDUsage_KeyboardDeleteForward, 0x75},
        {kHIDUsage_KeyboardDeleteOrBackspace, 0x33},
        {kHIDUsage_KeyboardReturnOrEnter, 0x24},
        {kHIDUsage_KeyboardEscape, 0x35},
        {kHIDUsage_KeyboardTab, 0x30},
        {kHIDUsage_KeyboardSpacebar, 0x31},
        {kHIDUsage_KeyboardInsert, 0x72},
        
        // Modifier keys
        {kHIDUsage_KeyboardLeftControl, 0x3B},
        {kHIDUsage_KeyboardRightControl, 0x3E},
        {kHIDUsage_KeyboardLeftGUI, 0x37},      // Left Command
        {kHIDUsage_KeyboardRightGUI, 0x36},     // Right Command
        
        // Keypad keys
        {kHIDUsage_Keypad0, 0x52},
        {kHIDUsage_Keypad1, 0x53},
        {kHIDUsage_Keypad2, 0x54},
        {kHIDUsage_Keypad3, 0x55},
        {kHIDUsage_Keypad4, 0x56},
        {kHIDUsage_Keypad5, 0x57},
        {kHIDUsage_Keypad6, 0x58},
        {kHIDUsage_Keypad7, 0x59},
        {kHIDUsage_Keypad8, 0x5B},
        {kHIDUsage_Keypad9, 0x5C},
        {kHIDUsage_KeypadPeriod, 0x41},
        {kHIDUsage_KeypadEnter, 0x4C},
        {kHIDUsage_KeypadPlus, 0x45},
        {kHIDUsage_KeypadHyphen, 0x4E},
        {kHIDUsage_KeypadAsterisk, 0x43},
        {kHIDUsage_KeypadSlash, 0x4B},
        {kHIDUsage_KeypadEqualSign, 0x51},
    };
    
    auto it = usage_to_keycode.find(usage);
    return (it != usage_to_keycode.end()) ? it->second : 0xFFFF;
}

uint32_t VirtualDevice::hid_usage_to_cgkeycode(uint32_t usage) const {
    return static_cast<uint32_t>(hid_usage_to_cg_keycode(usage));
}

} // namespace KbMap
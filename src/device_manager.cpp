#include "device_manager.hpp"
#include "key_mapper.hpp"
#include <IOKit/hid/IOHIDUsageTables.h>
#include <CoreFoundation/CoreFoundation.h>
#include <iostream>

namespace KbMap {

DeviceManager::DeviceManager() 
    : event_tap_(nullptr), run_loop_source_(nullptr), key_mapper_(nullptr), monitoring_(false) {
}

DeviceManager::~DeviceManager() {
    cleanup();
}

bool DeviceManager::initialize() {
    // Create event tap for keyboard events
    CGEventMask event_mask = (1 << kCGEventKeyDown) | (1 << kCGEventKeyUp);
    
    event_tap_ = CGEventTapCreate(kCGHIDEventTap,  // tap location (HID level)
                                  kCGHeadInsertEventTap,  // insertion point
                                  kCGEventTapOptionDefault,  // can suppress events
                                  event_mask,  // event mask
                                  event_tap_callback,  // callback
                                  this);  // user info
    
    if (!event_tap_) {
        std::cerr << "Failed to create CGEventTap." << std::endl;
        std::cerr << "This app needs Accessibility permissions to intercept keystrokes." << std::endl;
        std::cerr << "Go to: System Settings > Privacy & Security > Accessibility" << std::endl;
        std::cerr << "Add /usr/local/bin/kbmap to the allowed applications." << std::endl;
        return false;
    }
    
    // Create run loop source from event tap
    run_loop_source_ = CFMachPortCreateRunLoopSource(kCFAllocatorDefault, event_tap_, 0);
    if (!run_loop_source_) {
        std::cerr << "Failed to create run loop source" << std::endl;
        cleanup();
        return false;
    }
    
    // Add to current run loop
    CFRunLoopAddSource(CFRunLoopGetCurrent(), run_loop_source_, kCFRunLoopCommonModes);
    
    // Enable the event tap
    CGEventTapEnable(event_tap_, true);
    
    std::cout << "Device manager initialized with CGEventTap" << std::endl;
    return true;
}

void DeviceManager::cleanup() {
    stop_monitoring();
    
    if (run_loop_source_) {
        CFRunLoopRemoveSource(CFRunLoopGetCurrent(), run_loop_source_, kCFRunLoopCommonModes);
        CFRelease(run_loop_source_);
        run_loop_source_ = nullptr;
    }
    
    if (event_tap_) {
        CGEventTapEnable(event_tap_, false);
        CFRelease(event_tap_);
        event_tap_ = nullptr;
    }
}

void DeviceManager::set_key_event_callback(KeyEventCallback callback) {
    key_callback_ = callback;
}

void DeviceManager::set_key_mapper(const KeyMapper* key_mapper) {
    key_mapper_ = key_mapper;
}

void DeviceManager::start_monitoring() {
    monitoring_ = true;
    std::cout << "Started keyboard monitoring" << std::endl;
}

void DeviceManager::stop_monitoring() {
    monitoring_ = false;
    std::cout << "DeviceManager: Stopped keyboard monitoring" << std::endl;
}

// Static callback for CGEventTap
CGEventRef DeviceManager::event_tap_callback(CGEventTapProxy /*proxy*/, CGEventType type,
                                            CGEventRef event, void* userInfo) {
    DeviceManager* manager = static_cast<DeviceManager*>(userInfo);
    
    if (!manager->monitoring_ || !manager->key_callback_) {
        return event;  // Let event through
    }
    
    // Handle key events
    if (type == kCGEventKeyDown || type == kCGEventKeyUp) {
        CGKeyCode keycode = (CGKeyCode)CGEventGetIntegerValueField(event, kCGKeyboardEventKeycode);
        bool key_down = (type == kCGEventKeyDown);
        
        // Convert CGKeyCode to HID usage using KeyMapper
        uint32_t hid_usage = 0;
        if (manager->key_mapper_) {
            hid_usage = manager->key_mapper_->cgkeycode_to_hid_usage(keycode);
        }
        
        if (hid_usage != 0) {
            // TODO: Re-enable security filtering after testing
            // Security: Only process allowed keys (keypad/function keys)
            // if (manager->key_mapper_ && !manager->key_mapper_->is_usage_allowed(hid_usage)) {
            //     // Silently ignore non-allowed keys for security
            //     return event;
            // }
            
            // Call the key event callback
            if (manager->key_callback_(hid_usage, key_down)) {
                // Key was remapped, suppress the original event
                return nullptr;
            }
            // Security: Never log unmapped keys to prevent password leakage
        }
    }
    
    // Let the event through if not handled
    return event;
}


} // namespace KbMap
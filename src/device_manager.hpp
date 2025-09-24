#pragma once

#include <CoreGraphics/CoreGraphics.h>
#include <functional>
#include <memory>

namespace KbMap {

class KeyMapper;  // Forward declaration

class DeviceManager {
public:
    using KeyEventCallback = std::function<bool(uint32_t usage, bool key_down)>;
    
    DeviceManager();
    ~DeviceManager();
    
    bool initialize();
    void cleanup();
    void set_key_event_callback(KeyEventCallback callback);
    void set_key_mapper(const KeyMapper* key_mapper);
    void start_monitoring();
    void stop_monitoring();
    
private:
    CFMachPortRef event_tap_;
    CFRunLoopSourceRef run_loop_source_;
    KeyEventCallback key_callback_;
    const KeyMapper* key_mapper_;
    bool monitoring_;
    
    static CGEventRef event_tap_callback(CGEventTapProxy proxy, CGEventType type,
                                        CGEventRef event, void* userInfo);
};

} // namespace KbMap
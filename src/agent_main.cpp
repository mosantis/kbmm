#include "device_manager.hpp"
#include "key_mapper.hpp"
#include "ipc_protocol.hpp"
#include <iostream>
#include <signal.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <cstring>
#include <mach/mach_time.h>
#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/hid/IOHIDUsageTables.h>

using namespace KbMap;

// Helper function to check if a HID usage is a keypad key
static bool is_keypad_key(uint32_t usage) {
    // Keypad keys are not sequential, so check individual ranges and specific keys
    switch (usage) {
        case kHIDUsage_Keypad0:
        case kHIDUsage_Keypad1:
        case kHIDUsage_Keypad2:
        case kHIDUsage_Keypad3:
        case kHIDUsage_Keypad4:
        case kHIDUsage_Keypad5:
        case kHIDUsage_Keypad6:
        case kHIDUsage_Keypad7:
        case kHIDUsage_Keypad8:
        case kHIDUsage_Keypad9:
        case kHIDUsage_KeypadPeriod:
        case kHIDUsage_KeypadEnter:
        case kHIDUsage_KeypadPlus:
        case kHIDUsage_KeypadHyphen:
        case kHIDUsage_KeypadAsterisk:
        case kHIDUsage_KeypadSlash:
        case kHIDUsage_KeypadEqualSign:
            return true;
        default:
            return false;
    }
}

// Helper function to check if a key should be intercepted (keypad keys only)
static bool should_intercept_key(uint32_t usage) {
    return is_keypad_key(usage);
}

class KbMapAgent {
public:
    KbMapAgent() : daemon_socket_(-1) {}
    
    bool initialize() {
        std::cout << "kbmap agent v1.0" << std::endl;
        std::cout << "Starting key interception agent..." << std::endl;
        
        // Connect to daemon
        if (!connect_to_daemon()) {
            std::cerr << "Failed to connect to daemon" << std::endl;
            return false;
        }
        
        // Initialize key mapper for CGKeyCode conversion
        key_mapper_ = std::make_unique<KeyMapper>();
        
        // Initialize device manager for event interception only
        device_manager_ = std::make_unique<DeviceManager>();
        if (!device_manager_->initialize()) {
            std::cerr << "Failed to initialize device manager" << std::endl;
            return false;
        }
        
        // Set key mapper for CGKeyCode to HID conversion
        device_manager_->set_key_mapper(key_mapper_.get());
        
        // Set up key event callback
        device_manager_->set_key_event_callback(
            [this](uint32_t usage, bool key_down) -> bool {
                return this->handle_key_event(usage, key_down);
            }
        );
        
        device_manager_->start_monitoring();
        
        std::cout << "Agent is now active and connected to daemon" << std::endl;
        return true;
    }
    
    void run() {
        // Set up signal handler for graceful shutdown
        signal(SIGINT, [](int signal_num) {
            std::cout << "\nAgent received SIGINT (" << signal_num << ") - stopping CFRunLoop..." << std::endl;
            CFRunLoopStop(CFRunLoopGetCurrent());
        });
        
        signal(SIGTERM, [](int signal_num) {
            std::cout << "\nAgent received SIGTERM (" << signal_num << ") - stopping CFRunLoop..." << std::endl;
            CFRunLoopStop(CFRunLoopGetCurrent());
        });
        
        // Run the main loop
        std::cout << "Agent starting CFRunLoop..." << std::endl;
        CFRunLoopRun();
        std::cout << "Agent CFRunLoop finished, run() exiting..." << std::endl;
    }
    
    void cleanup() {
        if (device_manager_) {
            device_manager_->cleanup();
        }
        if (daemon_socket_ != -1) {
            close(daemon_socket_);
        }
        std::cout << "✓ Agent fully stopped and cleaned up" << std::endl;
    }
    
private:
    std::unique_ptr<DeviceManager> device_manager_;
    std::unique_ptr<KeyMapper> key_mapper_;
    int daemon_socket_;
    
    bool connect_to_daemon() {
        daemon_socket_ = socket(AF_UNIX, SOCK_STREAM, 0);
        if (daemon_socket_ == -1) {
            perror("socket");
            return false;
        }
        
        struct sockaddr_un addr;
        memset(&addr, 0, sizeof(addr));
        addr.sun_family = AF_UNIX;
        strcpy(addr.sun_path, IPC::SOCKET_PATH);
        
        if (connect(daemon_socket_, (struct sockaddr*)&addr, sizeof(addr)) == -1) {
            perror("connect to daemon");
            close(daemon_socket_);
            daemon_socket_ = -1;
            return false;
        }
        
        std::cout << "Connected to daemon via Unix socket" << std::endl;
        return true;
    }
    
    // Internal handler that doesn't log (for key up events)
    bool handle_key_event_internal(uint32_t usage, bool key_down) {
        // For keypad keys, check if they should be mapped or suppressed
        if (should_intercept_key(usage)) {
            // Check if this keypad key has a mapping by asking the daemon
            IPC::KeyEvent event;
            event.usage = usage;
            event.key_down = key_down;
            event.timestamp = mach_absolute_time();
            
            if (send(daemon_socket_, &event, sizeof(event), 0) != sizeof(event)) {
                std::cerr << "Failed to send event to daemon" << std::endl;
                return false;
            }
            
            // Receive response from daemon
            IPC::Response response;
            if (recv(daemon_socket_, &response, sizeof(response), 0) != sizeof(response)) {
                std::cerr << "Failed to receive response from daemon" << std::endl;
                return false;
            }
            
            return true; // Always suppress intercepted keys (mapped or unmapped)
        }
        
        // For other keys, send to daemon for possible mapping
        IPC::KeyEvent event;
        event.usage = usage;
        event.key_down = key_down;
        event.timestamp = mach_absolute_time();
        
        if (send(daemon_socket_, &event, sizeof(event), 0) != sizeof(event)) {
            std::cerr << "Failed to send event to daemon" << std::endl;
            return false;
        }
        
        // Receive response from daemon
        IPC::Response response;
        if (recv(daemon_socket_, &response, sizeof(response), 0) != sizeof(response)) {
            std::cerr << "Failed to receive response from daemon" << std::endl;
            return false;
        }
        
        return response.suppressed;
    }
    
    bool handle_key_event(uint32_t usage, bool key_down) {
        // Only log key down events to reduce verbosity
        if (!key_down) {
            return handle_key_event_internal(usage, key_down);
        }
        
        // For keypad keys, check if they should be mapped or suppressed
        if (should_intercept_key(usage)) {
            // Check if this keypad key has a mapping by asking the daemon
            IPC::KeyEvent event;
            event.usage = usage;
            event.key_down = key_down;
            event.timestamp = mach_absolute_time();
            
            if (send(daemon_socket_, &event, sizeof(event), 0) != sizeof(event)) {
                std::cerr << "Failed to send event to daemon" << std::endl;
                return false;
            }
            
            // Receive response from daemon
            IPC::Response response;
            if (recv(daemon_socket_, &response, sizeof(response), 0) != sizeof(response)) {
                std::cerr << "Failed to receive response from daemon" << std::endl;
                return false;
            }
            
            if (response.suppressed) {
                // Key was mapped - daemon handled it
                std::string key_name = key_mapper_->usage_to_name(usage);
                std::cout << "Mapped keystroke " << key_name << " (suppressed)" << std::endl;
                return true; // Suppress original
            } else {
                // Key not mapped - suppress it anyway to prevent default behavior
                std::string key_name = key_mapper_->usage_to_name(usage);
                std::cout << "Suppressed keystroke " << key_name << std::endl;
                return true; // Suppress to prevent default behavior
            }
        }
        
        // For other keys, send to daemon for possible mapping
        IPC::KeyEvent event;
        event.usage = usage;
        event.key_down = key_down;
        event.timestamp = mach_absolute_time();
        
        if (send(daemon_socket_, &event, sizeof(event), 0) != sizeof(event)) {
            std::cerr << "Failed to send event to daemon" << std::endl;
            return false;
        }
        
        // Receive response from daemon
        IPC::Response response;
        if (recv(daemon_socket_, &response, sizeof(response), 0) != sizeof(response)) {
            std::cerr << "Failed to receive response from daemon" << std::endl;
            return false;
        }
        
        if (response.suppressed) {
            std::string key_name = key_mapper_->usage_to_name(usage);
            std::cout << "Mapped keystroke " << key_name << " (suppressed)" << std::endl;
        }
        
        return response.suppressed;
    }
};

int main(int /*argc*/, char* /*argv*/[]) {
    KbMapAgent agent;
    
    if (!agent.initialize()) {
        return 1;
    }
    
    agent.run();
    agent.cleanup();
    
    return 0;
}
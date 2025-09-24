#include "key_mapper.hpp"
#include "virtual_device.hpp"
#include "ipc_protocol.hpp"
#include <iostream>
#include <signal.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/stat.h>
#include <cstring>
#include <mach/mach_time.h>
#include <CoreFoundation/CoreFoundation.h>

using namespace KbMap;

// Forward declaration
class KbMapDaemon;

// Global pointer for signal handling
static KbMapDaemon* daemon_instance = nullptr;

class KbMapDaemon {
public:
    KbMapDaemon() : socket_fd_(-1), listening_(false) {}
    
    bool initialize() {
        std::cout << "kbmap daemon v1.0" << std::endl;
        std::cout << "Starting key remapping daemon..." << std::endl;
        
        // Initialize key mapper
        key_mapper_ = std::make_unique<KeyMapper>();
        
        // Load JSON configuration
        std::string json_config_path = "/usr/local/etc/kbmap/keymap.json";
        
        if (key_mapper_->load_json_configuration(json_config_path)) {
            std::cout << "Loaded JSON configuration: " << json_config_path << std::endl;
            std::cout << "Active profile: " << key_mapper_->get_active_profile() << std::endl;
        } else {
            std::cout << "Could not load JSON configuration, using default mappings" << std::endl;
        }
        
        key_mapper_->print_mappings();
        
        // Initialize virtual device
        virtual_device_ = std::make_unique<VirtualDevice>();
        if (!virtual_device_->initialize()) {
            std::cerr << "Failed to initialize virtual device" << std::endl;
            return false;
        }
        
        // Set up Unix socket
        if (!setup_socket()) {
            std::cerr << "Failed to set up communication socket" << std::endl;
            return false;
        }
        
        std::cout << "Daemon initialized, waiting for agent connection..." << std::endl;
        return true;
    }
    
    void run() {
        // Store 'this' pointer for signal handlers
        daemon_instance = this;
        
        // Set up signal handler for graceful shutdown
        signal(SIGINT, [](int signal_num) {
            std::cout << "\nDaemon received SIGINT (" << signal_num << ") - initiating shutdown..." << std::endl;
            if (daemon_instance) {
                daemon_instance->stop();
            }
        });
        
        signal(SIGTERM, [](int signal_num) {
            std::cout << "\nDaemon received SIGTERM (" << signal_num << ") - initiating shutdown..." << std::endl;
            if (daemon_instance) {
                daemon_instance->stop();
            }
        });
        
        // Start listening for connections
        listening_ = true;
        listen_for_connections();
        
        std::cout << "Daemon main loop finished, run() exiting..." << std::endl;
    }
    
    void stop() {
        std::cout << "Daemon stopping: setting listening_ = false, closing socket..." << std::endl;
        listening_ = false;
        // Close socket to abort accept() call
        if (socket_fd_ != -1) {
            close(socket_fd_);
            socket_fd_ = -1;
            std::cout << "Daemon: socket closed, accept() loop should exit" << std::endl;
        }
    }
    
    void cleanup() {
        std::cout << "Cleaning up daemon..." << std::endl;
        listening_ = false;
        if (socket_fd_ != -1) {
            close(socket_fd_);
            socket_fd_ = -1;
        }
        // Clean up socket file
        unlink(IPC::SOCKET_PATH);
        
        if (virtual_device_) {
            virtual_device_->cleanup();
        }
        
        // Clear global pointer
        daemon_instance = nullptr;
        std::cout << "✓ Daemon fully stopped and cleaned up" << std::endl;
    }
    
private:
    std::unique_ptr<KeyMapper> key_mapper_;
    std::unique_ptr<VirtualDevice> virtual_device_;
    int socket_fd_;
    bool listening_;
    
    bool setup_socket() {
        // Remove any existing socket
        unlink(IPC::SOCKET_PATH);
        
        // Create Unix domain socket
        socket_fd_ = socket(AF_UNIX, SOCK_STREAM, 0);
        if (socket_fd_ == -1) {
            perror("socket");
            return false;
        }
        
        // Set up address
        struct sockaddr_un addr;
        memset(&addr, 0, sizeof(addr));
        addr.sun_family = AF_UNIX;
        strcpy(addr.sun_path, IPC::SOCKET_PATH);
        
        // Bind socket
        if (bind(socket_fd_, (struct sockaddr*)&addr, sizeof(addr)) == -1) {
            perror("bind");
            close(socket_fd_);
            socket_fd_ = -1;
            return false;
        }
        
        // Set socket permissions so user can connect
        if (chmod(IPC::SOCKET_PATH, 0666) == -1) {
            perror("chmod socket");
            close(socket_fd_);
            socket_fd_ = -1;
            return false;
        }
        
        // Listen for connections
        if (listen(socket_fd_, 1) == -1) {
            perror("listen");
            close(socket_fd_);
            socket_fd_ = -1;
            return false;
        }
        
        return true;
    }
    
    void listen_for_connections() {
        std::cout << "Listening for agent connections..." << std::endl;
        
        while (listening_) {
            int client_fd = accept(socket_fd_, nullptr, nullptr);
            if (client_fd == -1) {
                if (listening_) {
                    perror("accept");
                }
                break;
            }
            
            if (!listening_) {
                close(client_fd);
                break;
            }
            
            std::cout << "Agent connected!" << std::endl;
            handle_client(client_fd);
        }
        
        std::cout << "Stopped listening for connections" << std::endl;
    }
    
    void handle_client(int client_fd) {
        while (listening_) {
            IPC::KeyEvent event;
            ssize_t received = recv(client_fd, &event, sizeof(event), 0);
            
            if (received != sizeof(event)) {
                if (received == 0) {
                    std::cout << "Agent disconnected" << std::endl;
                } else {
                    perror("recv");
                }
                break;
            }
            
            // Process the key event
            bool suppressed = handle_key_event(event);
            
            // Send response back
            IPC::Response response;
            response.suppressed = suppressed;
            
            if (send(client_fd, &response, sizeof(response), 0) != sizeof(response)) {
                perror("send");
                break;
            }
        }
        
        close(client_fd);
    }
    
    bool handle_key_event(const IPC::KeyEvent& event) {
        // TODO: Re-enable security filtering after testing
        // Security: Only process allowed keys (keypad/function keys)
        // if (!key_mapper_->is_usage_allowed(event.usage)) {
        //     // Silently reject non-allowed keys for security
        //     return false;
        // }
        
        // Check if this key should be remapped
        if (!key_mapper_->should_remap_key(event.usage)) {
            // Security: Don't log which specific keys are not mapped
            return false; // Don't suppress original key
        }
        
        // Get the remapped key
        uint32_t remapped_usage = key_mapper_->get_remapped_key(event.usage);
        
        // Only log key down events to reduce verbosity
        if (event.key_down) {
            std::string from_name = key_mapper_->usage_to_name(event.usage);
            std::string to_name = key_mapper_->usage_to_name(remapped_usage);
            
            // Get CGKeyCode for the target key (for virtual device posting)
            uint32_t target_cgkeycode = virtual_device_->hid_usage_to_cgkeycode(remapped_usage);
            
            std::cout << from_name << " (HID:" << event.usage << ") -> " 
                     << to_name << " (CGKeyCode:" << target_cgkeycode << ")" << std::endl;
        }
        
        // Post the remapped key event
        if (virtual_device_->post_key_event(remapped_usage, event.key_down)) {
            return true; // Suppress original key
        }
        
        // Only log errors for key down events
        if (event.key_down) {
            std::cout << "Failed to post remapped key" << std::endl;
        }
        return false; // Don't suppress if we failed
    }
};

int main(int /*argc*/, char* /*argv*/[]) {
    KbMapDaemon daemon;
    
    if (!daemon.initialize()) {
        return 1;
    }
    
    daemon.run();
    daemon.cleanup();
    
    return 0;
}
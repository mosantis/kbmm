#pragma once

#include <cstdint>

namespace KbMap {
namespace IPC {

// Simple IPC protocol between agent and daemon
struct KeyEvent {
    uint32_t usage;      // HID usage code
    bool key_down;       // true for key down, false for key up
    uint64_t timestamp;  // Event timestamp
};

struct Response {
    bool suppressed;     // true if original event should be suppressed
};

// Unix socket path
constexpr const char* SOCKET_PATH = "/tmp/kbmap_socket";

} // namespace IPC
} // namespace KbMap
# kbmap

A lightweight macOS key remapping driver focused on remapping keypad keys to cursor/navigation keys and function keys.

## Features

- **Keypad Navigation**: Remap keypad keys (0-9, +, -, *, /, Enter, ., =) to cursor keys and navigation keys
- **Function Key Protection**: Keep F1-F12 as actual function keys (not media keys)
- **JSON Configuration**: Simple keymap.json format for custom mappings
- **System Integration**: Hybrid daemon/agent architecture with proper privilege management
- **Minimal Impact**: Lightweight and efficient

## Architecture

kbmap uses a **hybrid architecture** with two processes:

### kbmap-daemon (System Process)
- **Runs as**: LaunchDaemon (root privileges)
- **Handles**: Key mapping logic, configuration parsing, virtual device management
- **Files**: `daemon_main.cpp`, `key_mapper.cpp`, `virtual_device.cpp`
- **Communication**: Unix socket server at `/tmp/kbmap_socket`

### kbmap-agent (User Process)  
- **Runs as**: LaunchAgent (user session context)
- **Handles**: Keystroke interception via CGEventTap
- **Files**: `agent_main.cpp`, `device_manager.cpp`
- **Communication**: Unix socket client, connects to daemon

### Communication Flow
1. **Agent** intercepts keystrokes (has session access for CGEventTap)
2. **Agent** sends key events to **Daemon** via Unix socket
3. **Daemon** processes mapping and posts via virtual device (has root privileges)
4. **Daemon** tells **Agent** whether to suppress original keystroke
5. **Agent** suppresses original if instructed

This architecture solves the fundamental macOS limitation where:
- **CGEventTap requires user session context** (LaunchAgent)
- **Virtual device creation requires root privileges** (LaunchDaemon)

## Quick Start

### 1. Build & Install
```bash
make clean all          # Build binaries and tools
sudo make install       # Install to system paths
```

### 2. Permissions (Smart Auto-Grant)
Accessibility permissions are **automatically granted** during installation. The install process verifies success and only shows manual instructions if auto-granting fails.

### 3. Start Service
```bash
make start              # Start hybrid service (daemon + agent)
make status             # Check service status
```

### 4. Test & Configure
```bash
kbmap-discover          # Find keycode mappings for your keyboard
```

## Default Mappings

**Keypad Navigation**:
```
Keypad 0 → Insert       Keypad 7 → Home
Keypad 1 → End          Keypad 8 → Up Arrow
Keypad 2 → Down Arrow   Keypad 9 → Page Up
Keypad 3 → Page Down    Keypad . → Delete
Keypad 4 → Left Arrow
Keypad 6 → Right Arrow
```

**Function Keys**: F1-F12 remain as F1-F12 (not media keys)

## Configuration

Edit `/usr/local/etc/kbmap/keymap.json`:

```json
{
  "profiles": {
    "my_keyboard": {
      "name": "My Keyboard",
      "keymap": {
        "82": "insert",    // CGKeyCode -> function
        "91": "up_arrow"   // Use kbmap-discover to find codes
      }
    }
  },
  "active_profile": "my_keyboard"
}
```

Use `kbmap-discover` to find the correct CGKeyCodes for your keyboard.

## Commands

| Command | Purpose |
|---------|---------|
| `make clean all` | Build everything |
| `sudo make install` | Install to system (auto-stops services) |
| `make start` | Start hybrid service (daemon + agent) |
| `make stop` | Stop hybrid service |
| `make restart` | Restart service (stop + start) |
| `make status` | Check service status |
| `sudo make uninstall` | Remove from system |
| `kbmap-discover` | Interactive keycode discovery |

## Build Requirements

- macOS 13+
- Xcode 14+
- CMake 3.20+

## Security Features

### Secure Log Storage
- Logs stored in `/var/log/kbmap/` with restricted permissions (750 root:wheel)
- Requires `sudo` to read logs
- Prevents unauthorized access to keystroke information

### Privacy Protection  
- Only logs mapped keystrokes (keypad keys)
- Non-mapped keys (passwords, text) are never logged
- Minimal attack surface with focused functionality

### Code Signing
- Binaries are automatically code-signed during installation
- Set `KBMAP_DEVELOPER_IDENTITY` environment variable for developer signing
- Default: Uses ad-hoc self-signing (`codesign --sign -`)

## Advanced Usage

### Service Management
```bash
make start         # Start hybrid service (daemon + agent)
make stop          # Stop hybrid service
make status        # Check service status
make restart       # Restart service (stop + start)
```

### Manual Execution (Debug)
```bash
sudo /usr/local/bin/kbmap-daemon &    # Start daemon manually
/usr/local/bin/kbmap-agent            # Start agent manually
```

### View Logs
```bash
sudo tail -f /var/log/kbmap/daemon.log    # System daemon log
sudo tail -f /var/log/kbmap/agent.log     # User agent log
```

For troubleshooting help, see [TROUBLESHOOTING.md](TROUBLESHOOTING.md).
# kbmap Troubleshooting Guide

## Quick Fixes

### ✗ "Failed to create CGEventTap"
**Cause**: Missing or invalid Accessibility permissions  
**Solution**: 
1. **First try**: `sudo make install` (auto-grants permissions)
2. **If that fails**: Manual grant via System Settings > Privacy & Security > Accessibility
   - Add `/usr/local/bin/kbmap-agent` ✓ Enable checkbox
   - Add `/usr/local/bin/kbmap-daemon` ✓ Enable checkbox  
3. Restart service: `make stop && make start`

### ✗ No keys are being remapped  
**Cause**: Wrong keycode mappings for your keyboard  
**Solution**: Run `kbmap-discover` to find correct keycode mappings

### ✗ Service won't start
**Cause**: Permission or binary issues  
**Solution**: 
1. Check binary exists: `ls -la /usr/local/bin/kbmap-*`
2. Try manual startup: `sudo /usr/local/bin/kbmap-daemon`
3. Check accessibility permissions (see above)

### ✗ Keystrokes work in Terminal but not as Service
**Cause**: LaunchDaemon permission context issue  
**Solution**: Grant **Full Disk Access** permissions:
1. System Settings > Privacy & Security > Full Disk Access
2. Add `/usr/local/bin/kbmap-agent` ✓ Enable
3. Add `/usr/local/bin/kbmap-daemon` ✓ Enable
4. Restart service: `make restart`

## Accessibility Permissions Setup

kbmap requires **Accessibility permissions** to intercept and remap keystrokes. This is a macOS security requirement for any application that monitors keyboard input.

### Step-by-Step Guide

1. **Open System Settings**
   - Click Apple menu → System Settings
   - Or press `Cmd + Space` and type "System Settings"

2. **Navigate to Privacy & Security**
   - Click "Privacy & Security" in sidebar
   - Scroll down to find "Accessibility"

3. **Add kbmap binaries**
   - Click "Accessibility"  
   - Click "+" button to add applications
   - Navigate to `/usr/local/bin/` and add **both**:
     - `kbmap-agent` (handles keystroke interception)
     - `kbmap-daemon` (handles key mapping)
   - ✓ **Enable both checkboxes**

4. **Restart service**
   ```bash
   make stop && make start
   ```

### Alternative: Terminal Access
```bash
# Open Accessibility settings directly
open "x-apple.systempreferences:com.apple.preference.security?Privacy_Accessibility"
```

## Service vs Terminal Issues

### Problem Description
✓ **Terminal execution works**: `sudo /usr/local/bin/kbmap-daemon` maps keystrokes correctly  
✗ **Service execution fails**: `make start` runs but doesn't map keystrokes

### Root Cause
macOS LaunchDaemons run in a **different security context** than Terminal applications:
- **Terminal**: Inherits user session permissions
- **LaunchDaemon**: Runs in system context with limited permissions

### Solutions (Try in Order)

#### Solution 1: Grant Full Disk Access
1. **System Settings > Privacy & Security > Full Disk Access**
2. **Add** `/usr/local/bin/kbmap-agent` ✓ Enable
3. **Add** `/usr/local/bin/kbmap-daemon` ✓ Enable
4. **Restart service**: `make restart`

#### Solution 2: Multiple Permission Entries
Some users need to add the binaries to **both**:
- **Accessibility** (required for CGEventTap)
- **Full Disk Access** (required for LaunchDaemon context)

#### Solution 3: User Service (Alternative)
If system service continues to fail, use user-session service:
```bash
make stop              # Stop system service
make start-user        # Start user service instead
```

Note: User service has limitations but works in most cases.

## Diagnostic Commands

### Check Service Status
```bash
make status                                    # Quick status check
sudo launchctl list | grep kbmap             # List kbmap services
ps aux | grep kbmap                           # Check running processes
```

### View Logs
```bash
sudo tail -f /var/log/kbmap/daemon.log        # System daemon log
sudo tail -f /var/log/kbmap/agent.log         # User agent log
```

### Test Keycode Discovery
```bash
kbmap-discover                                 # Interactive keycode finder
```

### Manual Component Testing
```bash
# Test daemon manually
sudo /usr/local/bin/kbmap-daemon

# Test agent manually (in another terminal)
/usr/local/bin/kbmap-agent
```

## Common Error Messages

### "CGEventTap could not be created"
- **Cause**: Missing Accessibility permissions
- **Solution**: Add both binaries to Accessibility settings

### "Failed to connect to daemon"  
- **Cause**: Daemon not running or socket permission issue
- **Solution**: Check daemon is running: `sudo launchctl list | grep kbmap`

### "Virtual device creation failed"
- **Cause**: Daemon doesn't have required privileges
- **Solution**: Ensure daemon runs with root privileges via LaunchDaemon

### "No keycode mappings found"
- **Cause**: Configuration file missing or invalid
- **Solution**: Run `kbmap-discover` to generate correct mappings

## Configuration Issues

### Keymap Not Working
1. **Verify config file exists**: `ls -la /usr/local/etc/kbmap/keymap.json`
2. **Test with discovery tool**: `kbmap-discover`
3. **Check JSON syntax**: Use a JSON validator
4. **Verify active profile**: Ensure `active_profile` matches a profile name

### Wrong Key Mappings
Different keyboards report different CGKeyCodes. Use `kbmap-discover` to find the correct codes for your specific keyboard model.

## Reinstallation (Nuclear Option)

If all else fails, complete reinstallation:

```bash
# Complete removal
sudo make uninstall
make clean

# Fresh installation  
make clean all
sudo make install
make start

# Re-grant permissions
# (System Settings > Privacy & Security > Accessibility)
```

## Getting Help

If you're still having issues:

1. **Check logs**: `sudo tail -f /var/log/kbmap/*.log`
2. **Run manual test**: `sudo /usr/local/bin/kbmap-daemon` 
3. **Test keycode discovery**: `kbmap-discover`
4. **Verify permissions**: Both Accessibility and Full Disk Access

The most common issue is insufficient macOS permissions - ensure both binaries are added to Accessibility (and potentially Full Disk Access) settings.
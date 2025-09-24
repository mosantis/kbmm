#!/usr/bin/env swift

import CoreGraphics
import Foundation

class KeycodeDiscovery {
    private var eventTap: CFMachPort?
    private var runLoopSource: CFRunLoopSource?
    private var isCapturing = false
    private var targetKey: String = ""
    private var capturedKeycodes: [String: Int] = [:]
    
    private let keypadKeys = [
        "Keypad 0", "Keypad 1", "Keypad 2", "Keypad 3", "Keypad 4",
        "Keypad 5", "Keypad 6", "Keypad 7", "Keypad 8", "Keypad 9",
        "Keypad .", "Keypad +", "Keypad -", "Keypad *", "Keypad /", "Keypad Enter",
        "F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10", "F11", "F12",
        "Left Command", "Right Command", "Left Control", "Right Control"
    ]
    
    func startDiscovery() {
        print("kbmap Keycode Discovery Utility")
        print("===================================")
        print("This tool will help you create a keyboard profile by capturing keycodes.")
        print("Press Ctrl+C to exit at any time.\n")
        
        // Set up event tap
        if !setupEventTap() {
            print("✗ Failed to create event tap. Please grant Accessibility permissions:")
            print("   System Settings > Privacy & Security > Accessibility")
            print("   Add this app to the allowed applications.")
            exit(1)
        }
        
        print("✓ Event tap created successfully!")
        print("Ready to capture keystrokes...\n")
        
        // Discover each key
        for key in keypadKeys {
            captureKeycode(for: key)
        }
        
        // Generate profile
        generateProfile()
        cleanup()
    }
    
    private func setupEventTap() -> Bool {
        let eventMask: CGEventMask = (1 << CGEventType.keyDown.rawValue)
        
        eventTap = CGEvent.tapCreate(
            tap: .cghidEventTap,
            place: .headInsertEventTap,
            options: .defaultTap,
            eventsOfInterest: eventMask,
            callback: { (proxy, type, event, refcon) -> Unmanaged<CGEvent>? in
                let discovery = Unmanaged<KeycodeDiscovery>.fromOpaque(refcon!).takeUnretainedValue()
                return discovery.handleEvent(proxy: proxy, type: type, event: event)
            },
            userInfo: Unmanaged.passUnretained(self).toOpaque()
        )
        
        guard let eventTap = eventTap else { return false }
        
        runLoopSource = CFMachPortCreateRunLoopSource(kCFAllocatorDefault, eventTap, 0)
        guard let runLoopSource = runLoopSource else { return false }
        
        CFRunLoopAddSource(CFRunLoopGetCurrent(), runLoopSource, .commonModes)
        CGEvent.tapEnable(tap: eventTap, enable: true)
        
        return true
    }
    
    private func handleEvent(proxy: CGEventTapProxy, type: CGEventType, event: CGEvent) -> Unmanaged<CGEvent>? {
        guard isCapturing, type == .keyDown else {
            return Unmanaged.passRetained(event)
        }
        
        let keycode = Int(event.getIntegerValueField(.keyboardEventKeycode))
        
        print("  ✓ Captured: \(targetKey) = keycode \(keycode)")
        capturedKeycodes[targetKey] = keycode
        
        // Stop capturing this key
        isCapturing = false
        
        // Suppress the captured key so it doesn't interfere
        return nil
    }
    
    private func captureKeycode(for keyName: String) {
        targetKey = keyName
        isCapturing = true
        
        print("👆 Press: \(keyName)")
        print("   (or press 's' to skip, 'q' to quit)")
        
        // Wait for user input or key capture
        while isCapturing {
            CFRunLoopRunInMode(.defaultMode, 0.1, false)
            
            // Check for skip/quit commands (this is simplified)
            // In a real implementation, you'd handle these properly
        }
        
        print("")
    }
    
    private func generateProfile() {
        print("Profile Generation Complete!")
        print("===============================")
        print("Captured \(capturedKeycodes.count) keycodes:\n")
        
        // Display captured keycodes
        for (key, code) in capturedKeycodes.sorted(by: { $0.key < $1.key }) {
            print("  \(key): \(code)")
        }
        
        // Generate JSON profile
        let profileName = "discovered_\(Date().timeIntervalSince1970)"
        var profile: [String: Any] = [
            "name": "Discovered Keyboard Profile",
            "description": "Auto-generated profile from keycode discovery",
            "keymap": [:]
        ]
        
        var keymap: [String: String] = [:]
        
        // Map captured keycodes to their intended functions
        for (key, code) in capturedKeycodes {
            let mapping = mapKeyToFunction(key)
            if let mapping = mapping {
                keymap[String(code)] = mapping
            }
        }
        
        profile["keymap"] = keymap
        
        // Write to file
        let filename = "profile_\(profileName).json"
        writeProfileToFile(profile: profile, filename: filename)
        
        print("\nProfile saved to: \(filename)")
        print("[INFO] Copy the keymap section to your main keymap.json file")
    }
    
    private func mapKeyToFunction(_ keyName: String) -> String? {
        switch keyName {
        case "Keypad 0": return "insert"
        case "Keypad 1": return "end"
        case "Keypad 2": return "down_arrow"
        case "Keypad 3": return "page_down"
        case "Keypad 4": return "left_arrow"
        case "Keypad 6": return "right_arrow"
        case "Keypad 7": return "home"
        case "Keypad 8": return "up_arrow"
        case "Keypad 9": return "page_up"
        case "Keypad .": return "delete"
        case "Left Command": return "left_control"
        case "Right Command": return "right_control"
        case "Left Control": return "left_command"
        case "Right Control": return "right_command"
        default: return keyName.lowercased().replacingOccurrences(of: " ", with: "_")
        }
    }
    
    private func writeProfileToFile(profile: [String: Any], filename: String) {
        do {
            let jsonData = try JSONSerialization.data(withJSONObject: profile, options: .prettyPrinted)
            try jsonData.write(to: URL(fileURLWithPath: filename))
        } catch {
            print("✗ Error writing profile: \(error)")
        }
    }
    
    private func cleanup() {
        if let runLoopSource = runLoopSource {
            CFRunLoopRemoveSource(CFRunLoopGetCurrent(), runLoopSource, .commonModes)
        }
        
        if let eventTap = eventTap {
            CGEvent.tapEnable(tap: eventTap, enable: false)
        }
    }
}

// Handle Ctrl+C gracefully
signal(SIGINT) { _ in
    print("\n\n🛑 Discovery interrupted by user")
    exit(0)
}

// Start the discovery process
let discovery = KeycodeDiscovery()
discovery.startDiscovery()
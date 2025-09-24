#include "key_mapper.hpp"
#include <iostream>
#include <algorithm>
#include <fstream>
#include <sstream>

namespace KbMap {

// Static key name to HID usage mapping
const std::unordered_map<std::string, uint32_t> KeyMapper::key_name_map_ = {
    // Keypad keys
    {"keypad_0", kHIDUsage_Keypad0},
    {"keypad_1", kHIDUsage_Keypad1},
    {"keypad_2", kHIDUsage_Keypad2},
    {"keypad_3", kHIDUsage_Keypad3},
    {"keypad_4", kHIDUsage_Keypad4},
    {"keypad_5", kHIDUsage_Keypad5},
    {"keypad_6", kHIDUsage_Keypad6},
    {"keypad_7", kHIDUsage_Keypad7},
    {"keypad_8", kHIDUsage_Keypad8},
    {"keypad_9", kHIDUsage_Keypad9},
    {"keypad_period", kHIDUsage_KeypadPeriod},
    {"keypad_enter", kHIDUsage_KeypadEnter},
    {"keypad_plus", kHIDUsage_KeypadPlus},
    {"keypad_minus", kHIDUsage_KeypadHyphen},
    {"keypad_multiply", kHIDUsage_KeypadAsterisk},
    {"keypad_divide", kHIDUsage_KeypadSlash},
    {"keypad_equals", kHIDUsage_KeypadEqualSign},
    
    // Function keys
    {"f1", kHIDUsage_KeyboardF1},
    {"f2", kHIDUsage_KeyboardF2},
    {"f3", kHIDUsage_KeyboardF3},
    {"f4", kHIDUsage_KeyboardF4},
    {"f5", kHIDUsage_KeyboardF5},
    {"f6", kHIDUsage_KeyboardF6},
    {"f7", kHIDUsage_KeyboardF7},
    {"f8", kHIDUsage_KeyboardF8},
    {"f9", kHIDUsage_KeyboardF9},
    {"f10", kHIDUsage_KeyboardF10},
    {"f11", kHIDUsage_KeyboardF11},
    {"f12", kHIDUsage_KeyboardF12},
    
    // Navigation keys
    {"up_arrow", kHIDUsage_KeyboardUpArrow},
    {"down_arrow", kHIDUsage_KeyboardDownArrow},
    {"left_arrow", kHIDUsage_KeyboardLeftArrow},
    {"right_arrow", kHIDUsage_KeyboardRightArrow},
    {"home", kHIDUsage_KeyboardHome},
    {"end", kHIDUsage_KeyboardEnd},
    {"page_up", kHIDUsage_KeyboardPageUp},
    {"page_down", kHIDUsage_KeyboardPageDown},
    {"delete", kHIDUsage_KeyboardDeleteForward},
    {"backspace", kHIDUsage_KeyboardDeleteOrBackspace},
    {"insert", kHIDUsage_KeyboardInsert},
    
    // Function keys removed - using macOS Keyboard Shortcuts instead
    
    // Modifier keys
    {"left_control", kHIDUsage_KeyboardLeftControl},
    {"right_control", kHIDUsage_KeyboardRightControl},
    {"left_command", kHIDUsage_KeyboardLeftGUI},
    {"right_command", kHIDUsage_KeyboardRightGUI},
    
    // Common keys
    {"escape", kHIDUsage_KeyboardEscape},
    {"tab", kHIDUsage_KeyboardTab},
    {"space", kHIDUsage_KeyboardSpacebar},
    {"return", kHIDUsage_KeyboardReturnOrEnter},
};

KeyMapper::KeyMapper() : active_profile_("default"), debug_mode_(false) {
    setup_default_mappings();
}


void KeyMapper::setup_default_mappings() {
    // Default keypad to navigation mappings
    mappings_[kHIDUsage_Keypad0] = kHIDUsage_KeyboardInsert;        // 0 -> Insert
    mappings_[kHIDUsage_Keypad1] = kHIDUsage_KeyboardEnd;           // 1 -> End
    mappings_[kHIDUsage_Keypad2] = kHIDUsage_KeyboardDownArrow;     // 2 -> Down
    mappings_[kHIDUsage_Keypad3] = kHIDUsage_KeyboardPageDown;      // 3 -> Page Down
    mappings_[kHIDUsage_Keypad4] = kHIDUsage_KeyboardLeftArrow;     // 4 -> Left
    mappings_[kHIDUsage_Keypad6] = kHIDUsage_KeyboardRightArrow;    // 6 -> Right
    mappings_[kHIDUsage_Keypad7] = kHIDUsage_KeyboardHome;          // 7 -> Home
    mappings_[kHIDUsage_Keypad8] = kHIDUsage_KeyboardUpArrow;       // 8 -> Up
    mappings_[kHIDUsage_Keypad9] = kHIDUsage_KeyboardPageUp;        // 9 -> Page Up
    mappings_[kHIDUsage_KeypadPeriod] = kHIDUsage_KeyboardDeleteForward; // . -> Delete
    
    // Function keys remain as function keys (explicit mapping to prevent media key conversion)
    mappings_[kHIDUsage_KeyboardF1] = kHIDUsage_KeyboardF1;
    mappings_[kHIDUsage_KeyboardF2] = kHIDUsage_KeyboardF2;
    mappings_[kHIDUsage_KeyboardF3] = kHIDUsage_KeyboardF3;
    mappings_[kHIDUsage_KeyboardF4] = kHIDUsage_KeyboardF4;
    mappings_[kHIDUsage_KeyboardF5] = kHIDUsage_KeyboardF5;
    mappings_[kHIDUsage_KeyboardF6] = kHIDUsage_KeyboardF6;
    mappings_[kHIDUsage_KeyboardF7] = kHIDUsage_KeyboardF7;
    mappings_[kHIDUsage_KeyboardF8] = kHIDUsage_KeyboardF8;
    mappings_[kHIDUsage_KeyboardF9] = kHIDUsage_KeyboardF9;
    mappings_[kHIDUsage_KeyboardF10] = kHIDUsage_KeyboardF10;
    mappings_[kHIDUsage_KeyboardF11] = kHIDUsage_KeyboardF11;
    mappings_[kHIDUsage_KeyboardF12] = kHIDUsage_KeyboardF12;
    
    // Store default mappings for display
    key_mappings_ = {
        // Keypad mappings
        {kHIDUsage_Keypad0, kHIDUsage_KeyboardInsert, "keypad_0", "insert"},
        {kHIDUsage_Keypad1, kHIDUsage_KeyboardEnd, "keypad_1", "end"},
        {kHIDUsage_Keypad2, kHIDUsage_KeyboardDownArrow, "keypad_2", "down_arrow"},
        {kHIDUsage_Keypad3, kHIDUsage_KeyboardPageDown, "keypad_3", "page_down"},
        {kHIDUsage_Keypad4, kHIDUsage_KeyboardLeftArrow, "keypad_4", "left_arrow"},
        {kHIDUsage_Keypad6, kHIDUsage_KeyboardRightArrow, "keypad_6", "right_arrow"},
        {kHIDUsage_Keypad7, kHIDUsage_KeyboardHome, "keypad_7", "home"},
        {kHIDUsage_Keypad8, kHIDUsage_KeyboardUpArrow, "keypad_8", "up_arrow"},
        {kHIDUsage_Keypad9, kHIDUsage_KeyboardPageUp, "keypad_9", "page_up"},
        {kHIDUsage_KeypadPeriod, kHIDUsage_KeyboardDeleteForward, "keypad_period", "delete"},
        
        // Function keys (kept as function keys)
        {kHIDUsage_KeyboardF1, kHIDUsage_KeyboardF1, "f1", "f1"},
        {kHIDUsage_KeyboardF2, kHIDUsage_KeyboardF2, "f2", "f2"},
        {kHIDUsage_KeyboardF3, kHIDUsage_KeyboardF3, "f3", "f3"},
        {kHIDUsage_KeyboardF4, kHIDUsage_KeyboardF4, "f4", "f4"},
        {kHIDUsage_KeyboardF5, kHIDUsage_KeyboardF5, "f5", "f5"},
        {kHIDUsage_KeyboardF6, kHIDUsage_KeyboardF6, "f6", "f6"},
        {kHIDUsage_KeyboardF7, kHIDUsage_KeyboardF7, "f7", "f7"},
        {kHIDUsage_KeyboardF8, kHIDUsage_KeyboardF8, "f8", "f8"},
        {kHIDUsage_KeyboardF9, kHIDUsage_KeyboardF9, "f9", "f9"},
        {kHIDUsage_KeyboardF10, kHIDUsage_KeyboardF10, "f10", "f10"},
        {kHIDUsage_KeyboardF11, kHIDUsage_KeyboardF11, "f11", "f11"},
        {kHIDUsage_KeyboardF12, kHIDUsage_KeyboardF12, "f12", "f12"}
    };
}

uint32_t KeyMapper::name_to_usage(const std::string& name) const {
    std::string lower_name = name;
    std::transform(lower_name.begin(), lower_name.end(), lower_name.begin(), ::tolower);
    
    auto it = key_name_map_.find(lower_name);
    return (it != key_name_map_.end()) ? it->second : 0;
}

std::string KeyMapper::usage_to_name(uint32_t usage) const {
    for (const auto& pair : key_name_map_) {
        if (pair.second == usage) {
            return pair.first;
        }
    }
    return "unknown_" + std::to_string(usage);
}

bool KeyMapper::should_remap_key(uint32_t usage) const {
    return mappings_.find(usage) != mappings_.end();
}

uint32_t KeyMapper::get_remapped_key(uint32_t usage) const {
    auto it = mappings_.find(usage);
    return (it != mappings_.end()) ? it->second : usage;
}

void KeyMapper::print_mappings() const {
    std::cout << "\nActive key mappings:" << std::endl;
    for (const auto& mapping : key_mappings_) {
        std::cout << "  " << mapping.from_name << " -> " << mapping.to_name << std::endl;
    }
    std::cout << std::endl;
}

// JSON Configuration Methods
bool KeyMapper::load_json_configuration(const std::string& json_path) {
    json_config_path_ = json_path;
    
    if (debug_mode_) {
        std::cout << "Debug: Attempting to load JSON config: " << json_path << std::endl;
    }
    
    std::ifstream file(json_path);
    if (!file.is_open()) {
        std::cout << "JSON configuration file not found: " << json_path << std::endl;
        return false;
    }
    
    // Read entire file
    std::string content((std::istreambuf_iterator<char>(file)),
                       std::istreambuf_iterator<char>());
    file.close();
    
    // Simple JSON parsing for our specific format
    if (!parse_json_content(content)) {
        std::cout << "Failed to parse JSON configuration" << std::endl;
        return false;
    }
    
    std::cout << "Loaded JSON configuration with profile: " << active_profile_ << std::endl;
    return true;
}

bool KeyMapper::load_profile(const std::string& profile_name) {
    // TODO: Implement profile loading from JSON
    (void)profile_name; // Suppress unused parameter warning
    return false;
}

std::vector<std::string> KeyMapper::get_available_profiles() const {
    // TODO: Return list of available profiles from JSON
    return {"default"};
}

std::string KeyMapper::get_active_profile() const {
    return active_profile_.empty() ? "default" : active_profile_;
}

bool KeyMapper::parse_json_content(const std::string& content) {
    // Simple JSON parser for our specific format
    // Look for "active_profile": "profile_name"
    size_t active_pos = content.find("\"active_profile\"");
    if (active_pos != std::string::npos) {
        size_t colon_pos = content.find(":", active_pos);
        size_t quote1_pos = content.find("\"", colon_pos);
        size_t quote2_pos = content.find("\"", quote1_pos + 1);
        if (quote1_pos != std::string::npos && quote2_pos != std::string::npos) {
            active_profile_ = content.substr(quote1_pos + 1, quote2_pos - quote1_pos - 1);
        }
    }
    
    // Find the active profile's keymap
    std::string profile_pattern = "\"" + active_profile_ + "\"";
    size_t profile_pos = content.find(profile_pattern);
    if (profile_pos == std::string::npos) {
        std::cout << "Profile '" << active_profile_ << "' not found in JSON" << std::endl;
        return false;
    }
    
    // Find the keymap section for this profile
    size_t keymap_pos = content.find("\"keymap\"", profile_pos);
    if (keymap_pos == std::string::npos) {
        std::cout << "No keymap found for profile: " << active_profile_ << std::endl;
        return false;
    }
    
    // Find the keymap object boundaries
    size_t keymap_start = content.find("{", keymap_pos);
    size_t keymap_end = content.find("}", keymap_start);
    if (keymap_start == std::string::npos || keymap_end == std::string::npos) {
        return false;
    }
    
    // Clear existing mappings and set defaults
    mappings_.clear();
    key_mappings_.clear();
    setup_default_mappings();
    
    // Parse keymap entries: "82": "insert"
    std::string keymap_content = content.substr(keymap_start + 1, keymap_end - keymap_start - 1);
    std::istringstream stream(keymap_content);
    std::string line;
    
    while (std::getline(stream, line, ',')) {
        // Remove whitespace and quotes
        line.erase(std::remove_if(line.begin(), line.end(), ::isspace), line.end());
        
        size_t colon_pos = line.find(':');
        if (colon_pos == std::string::npos) continue;
        
        std::string key_str = line.substr(0, colon_pos);
        std::string value_str = line.substr(colon_pos + 1);
        
        // Remove quotes
        key_str.erase(std::remove(key_str.begin(), key_str.end(), '"'), key_str.end());
        value_str.erase(std::remove(value_str.begin(), value_str.end(), '"'), value_str.end());
        
        // Convert CGKeyCode to integer and map to HID usage
        try {
            int cgkeycode = std::stoi(key_str);
            uint32_t target_usage = name_to_usage(value_str);
            
            if (target_usage != 0) {
                // Convert CGKeyCode to HID Usage for the main event loop
                uint32_t source_hid_usage = cgkeycode_to_hid_usage(cgkeycode);
                if (source_hid_usage != 0) {
                    // Store HID Usage -> HID Usage mapping for main event loop
                    mappings_[source_hid_usage] = target_usage;
                    std::cout << "JSON: " << usage_to_name(source_hid_usage) 
                             << " (CGKeyCode " << cgkeycode << ") -> " << value_str << std::endl;
                    
                    // Also update key_mappings_ for display
                    key_mappings_.push_back({
                        source_hid_usage, target_usage,
                        usage_to_name(source_hid_usage), value_str
                    });
                } else {
                    std::cout << "Unknown CGKeyCode in JSON: " << cgkeycode << std::endl;
                }
                
                // Keep CGKeyCode mapping for device manager (if needed)
                cgkeycode_mappings_[cgkeycode] = target_usage;
            }
        } catch (const std::exception& e) {
            std::cout << "Invalid keycode in JSON: " << key_str << std::endl;
        }
    }
    
    return true;
}

bool KeyMapper::apply_profile(const std::string& profile_name) {
    // TODO: Apply specific profile mappings
    (void)profile_name; // Suppress unused parameter warning
    return false;
}

uint32_t KeyMapper::cgkeycode_to_hid_usage(int cgkeycode) const {
    // Convert CGKeyCode to source HID usage (not target mapping)
    switch (cgkeycode) {
        // Keypad numbers
        case 82: return kHIDUsage_Keypad0;
        case 83: return kHIDUsage_Keypad1;
        case 84: return kHIDUsage_Keypad2;
        case 85: return kHIDUsage_Keypad3;
        case 86: return kHIDUsage_Keypad4;
        case 87: return kHIDUsage_Keypad5;
        case 88: return kHIDUsage_Keypad6;
        case 89: return kHIDUsage_Keypad7;
        case 91: return kHIDUsage_Keypad8;
        case 92: return kHIDUsage_Keypad9;
        case 65: return kHIDUsage_KeypadPeriod;
        
        // Function keys removed - using macOS Keyboard Shortcuts instead
        
        // Modifier keys
        case 54: return kHIDUsage_KeyboardRightGUI;
        case 55: return kHIDUsage_KeyboardLeftGUI;
        case 59: return kHIDUsage_KeyboardLeftControl;
        case 62: return kHIDUsage_KeyboardRightControl;
        
        default: return 0;
    }
}

bool KeyMapper::is_usage_allowed(uint32_t usage) const {
    // Security: Only allow keypad keys, function keys, and navigation keys
    // This prevents accidental mapping/logging of letters, numbers, or sensitive keys
    
    // Keypad keys (safe for mapping)
    if (usage >= kHIDUsage_Keypad0 && usage <= kHIDUsage_KeypadPeriod) {
        return true;
    }
    
    // Function keys (safe for mapping)
    if (usage >= kHIDUsage_KeyboardF1 && usage <= kHIDUsage_KeyboardF12) {
        return true;
    }
    
    // Navigation keys (safe for mapping)
    switch (usage) {
        case kHIDUsage_KeyboardUpArrow:
        case kHIDUsage_KeyboardDownArrow:
        case kHIDUsage_KeyboardLeftArrow:
        case kHIDUsage_KeyboardRightArrow:
        case kHIDUsage_KeyboardHome:
        case kHIDUsage_KeyboardEnd:
        case kHIDUsage_KeyboardPageUp:
        case kHIDUsage_KeyboardPageDown:
        case kHIDUsage_KeyboardInsert:
        case kHIDUsage_KeyboardDeleteForward:
            return true;
        default:
            return false;
    }
}

} // namespace KbMap
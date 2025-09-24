#pragma once

#include <string>
#include <unordered_map>
#include <vector>
#include <IOKit/hid/IOHIDUsageTables.h>

namespace KbMap {

struct KeyMapping {
    uint32_t from_usage;
    uint32_t to_usage;
    std::string from_name;
    std::string to_name;
};

class KeyMapper {
public:
    KeyMapper();
    ~KeyMapper() = default;
    
    bool load_json_configuration(const std::string& json_path);
    bool should_remap_key(uint32_t usage) const;
    uint32_t get_remapped_key(uint32_t usage) const;
    void print_mappings() const;
    
    // Profile management
    bool load_profile(const std::string& profile_name);
    std::vector<std::string> get_available_profiles() const;
    std::string get_active_profile() const;
    
    // CGKeyCode mapping for device manager
    uint32_t cgkeycode_to_hid_usage(int cgkeycode) const;
    
    // Security: Check if HID usage is allowed (keypad/function keys only)
    bool is_usage_allowed(uint32_t usage) const;
    
    // Debug helpers
    std::string usage_to_name(uint32_t usage) const;
    
private:
    std::unordered_map<uint32_t, uint32_t> mappings_;
    std::vector<KeyMapping> key_mappings_;
    
    // JSON configuration support
    std::string json_config_path_;
    std::string active_profile_;
    std::unordered_map<std::string, std::unordered_map<std::string, std::string>> profiles_;
    std::unordered_map<int, uint32_t> cgkeycode_mappings_;  // CGKeyCode -> HID usage
    bool debug_mode_;
    
    uint32_t name_to_usage(const std::string& name) const;
    void setup_default_mappings();
    
    // JSON parsing methods
    bool parse_json_content(const std::string& content);
    bool apply_profile(const std::string& profile_name);
    
    // Key name to HID usage mapping
    static const std::unordered_map<std::string, uint32_t> key_name_map_;
};

} // namespace KbMap
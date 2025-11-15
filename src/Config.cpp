#include "Config.h"
#include "Logger.h"

#include <fstream>

void AppConfig::createSaveDirectory()
{
    if(!fs::exists(save_path))
    {
        fs::create_directories(save_path);
        Logger::info("Create save directory {}", save_path);
    }
}

std::string JsonUtils::getString(const std::string& json_str, const std::string& key, bool from_data)
{
    try
    {
        json j = json::parse(json_str);
        json& target = (from_data && j.contains("data")) ? j["data"] : j;

        std::vector<std::string> keys;
        std::stringstream ss(key);
        std::string single_key;
        while(std::getline(ss, single_key, '.')) keys.push_back(single_key);

        json* current = &target;
        for(const auto& k : keys)
        {
            if(!current->contains(k)) return "";
            current = &(*current)[k];
        }

        return current->is_string() ? current->get<std::string>() : "";
    }
    catch(...)
    {
        return "";
    }
    
}

int JsonUtils::getInt(const std::string& json_str, const std::string& key, bool from_data)
{
    return get<int>(json_str, key, from_data, 0);
}

bool JsonUtils::hasError(const std::string& json_str)
{
    try
    {
        json j = json::parse(json_str);

        // 如果没有code字段，或者code字段不是整数，认为是错误
        if(!j.contains("code") || !j["code"].is_number_integer()) return true;
        
        // code为0表示成功，非0表示错误
        return j["code"].get<int>() != 0;
    }
    catch(const std::exception& e)
    {
        return true;
    }
}

void JsonUtils::debugPrint(const std::string& json_str, const std::string& context)
{
    try
    {
        json j = json::parse(json_str);
        Logger::debug("=== JSON Debug {} ===\n{}", context, j.dump(2));
    }
    catch(const std::exception& e)
    {
        Logger::debug("JSON parse error in {}: {}", context, e.what());
    }
}

void ConfigManager::saveConfig(const AppConfig& config)
{
    try
    {
        json j = config;

        std::ofstream file(CONFIG_FILE);
        if(!file.is_open()) throw std::runtime_error("Failed to open config file for writing");

        file << j.dump(2);
        file.close();

        Logger::info("Configuration saved to {}", CONFIG_FILE);
    }
    catch(const std::exception& e)
    {
        Logger::error("Failed to save configuration: {}", e.what());
    }
}

AppConfig ConfigManager::loadConfig()
{
    AppConfig config;

    try
    {
        if(!fs::exists(CONFIG_FILE))
        {
            Logger::info("Configuration file not found, using defaults");
            return config;
        }

        std::ifstream file(CONFIG_FILE);
        json j = json::parse(file);

        config = j.get<AppConfig>();

        Logger::info("Configuration loaded from {}", CONFIG_FILE);
    }
    catch(const std::exception& e)
    {
        Logger::error("Failed to load configuration: {}", e.what());
        Logger::info("Using default configuration");
    }
    
    return config;
}
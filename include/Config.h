#pragma once

#include <iostream>
#include <string>
#include <nlohmann/json.hpp>
#include <filesystem>

namespace fs = std::filesystem;
using Path = fs::path;
using json = nlohmann::json;

/// @brief 基本设置
class AppConfig
{
public:
    std::string greeting_msg = "主播开播啦，大家快来看呀！";
    bool auto_greeting = true;
    bool recording_enabled = false;
    std::string save_path = Path(__FILE__).parent_path().parent_path().string() + "/recordings";
    bool debug_mode = false;

    /// @brief 创建录屏视频文件夹
    void createSaveDirectory();

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(AppConfig,
                                   greeting_msg,
                                   auto_greeting,
                                   recording_enabled,
                                   debug_mode,
                                   save_path)
};

class JsonUtils
{
public:
    /// @brief 获取相应键的值
    /// @tparam T 值的类型,目前支持int/string
    /// @param json_str JSON字符串
    /// @param key 键值
    /// @param from_data 是否从data字段中找, true则从data字段下找, false则从root下找
    /// @param default_value 如果没有找到相应字段返回的默认值
    /// @return 获取的值
    template<typename T>
    static T get(const std::string& json_str, const std::string& key, bool from_data = true, T default_value = T{});

    /// @defgroup get wrapper
    /// @{
    static std::string getString(const std::string& json_str, const std::string& key, bool from_data = true); // get string wrapper
    static int getInt(const std::string& json_str, const std::string& key, bool from_data = true); // get int wrapper
    /// @}

    /// @brief 当前JSON字符串对应内容是否有错
    /// @param json_str JSON字符串
    /// @return true, 有问题; false没问题
    static bool hasError(const std::string& json_str);

    /// @brief 调试输出
    /// @param json_str JSON字符串
    /// @param context 内容
    static void debugPrint(const std::string& json_str, const std::string& context = "");
};
#include "Config.inl"

class ConfigManager
{
private:
    inline static const std::string CONFIG_FILE = Path(__FILE__).parent_path().parent_path().string() + "/config/app_config.json";

public:
    /// @brief 保存设置
    /// @param config AppConfig设置
    static void saveConfig(const AppConfig& config);

    /// @brief 加载配置
    /// @return AppConfig配置
    static AppConfig loadConfig();
};


#pragma once

#include <iostream>
#include <memory>
#include <mutex>
#include <chrono>

/// @brief 可以被std::string(t)定义string的类型
template<typename T>
concept StringConvertable = requires(T t)
{
    { std::string(t) } -> std::convertible_to<std::string>;
};

/// @brief 可以被 << 操作为输出流的类型
template<typename T>
concept OstreamInsertable = requires(std::ostream& os, const T& value)
{
    { os << value } -> std::same_as<std::ostream&>;
};

/// @brief 可以用std::to_string()转化为string的类型
template<typename T>
concept ToStringConvertable = requires(T t)
{
    { std::to_string(t) } -> std::same_as<std::string>;
};

/// @brief 可以被日志的类型
template<typename T>
concept LogEnabled = 
    std::is_same_v<std::decay_t<T>, std::string> ||
    StringConvertable<T> ||
    ToStringConvertable<T> ||
    OstreamInsertable<T>;

/// @brief 颜色命名空间
namespace Color
{
    const std::string RESET = "\033[0m";    //!< 重置
    const std::string RED = "\033[31m";     //!< 红色
    const std::string GREEN = "\033[32m";   //!< 绿色
    const std::string YELLOW = "\033[33m";  //!< 黄色
    const std::string BLUE = "\033[34m";    //!< 蓝色
    const std::string BOLD = "\033[1m";     //!< 粗体
}


/// @brief 日志等级
enum class LogLevel : int
{
    ERROR = 0,    //!< 错误
    WARNING = 1,  //!< 警告
    INFO = 2,     //!< 正常信息
    DEBUG = 3     //!< 调试信息
};

/// @brief 日志器
/// @note 使用单例模式
class Logger
{
private:
    inline static std::unique_ptr<Logger> logger_instance;
    inline static std::mutex logger_mutex;
    LogLevel log_level = LogLevel::INFO;

    Logger() = default;

    // 禁止拷贝
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

public:
    /// @brief 获取日志器实例
    /// @return 日志器实例引用
    static Logger& getInstance();

    /// @brief 设置日志等级
    /// @param level 日志等级
    void setLevel(LogLevel level);

    /// @brief 记录日志
    /// @tparam ...Args 
    /// @param level 当前日志等级
    /// @param format 当前日志格式
    /// @param ...args 格式中{}对应的内容
    /// @example Logger::log(LogLevel::INFO, "用户 {} 在房间 {} 里发送了弹幕: {}, "张三", 12345, "大家好")
    template<LogEnabled... Args>
    void log(LogLevel level, const std::string& format, Args... args);

    /// @brief error日志
    /// @tparam ...Args 
    /// @param format 当前日志格式
    /// @param ...args 格式中{}对应的内容
    template<LogEnabled... Args>
    static void error(const std::string& format, Args... args);

    /// @brief warn日志
    /// @tparam ...Args 
    /// @param format 当前日志格式
    /// @param ...args 格式中{}对应的内容
    template<LogEnabled... Args>
    static void warn(const std::string& format, Args... args);

    /// @brief info日志
    /// @tparam ...Args 
    /// @param format 当前日志格式
    /// @param ...args 格式中{}对应的内容
    template<LogEnabled... Args>
    static void info(const std::string& format, Args... args);


    /// @brief debug日志
    /// @tparam ...Args 
    /// @param format 当前日志格式
    /// @param ...args 格式中{}对应的内容
    template<LogEnabled... Args>
    static void debug(const std::string& format, Args... args);
};

// 包含实现文件
#include "Logger.inl"
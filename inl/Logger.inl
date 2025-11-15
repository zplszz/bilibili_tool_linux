// Logger.inl - Logger类的实现文件
// 这个文件被 Logger.h 包含，不是独立的编译单元

inline Logger& Logger::getInstance()
{
    std::lock_guard<std::mutex> lock(logger_mutex);
    if(!logger_instance) logger_instance = std::unique_ptr<Logger>(new Logger());
    return *logger_instance;
}

inline void Logger::setLevel(LogLevel level)
{
    log_level = level;
}

template<LogEnabled... Args>
inline void Logger::log(LogLevel level, const std::string& format, Args... args)
{
    if(level > log_level) return;  //只有级别高于或等于的日志才会输出

    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    auto tm = *std::localtime(&time_t);
    std::cout << "[" << std::put_time(&tm, "%Y-%m-%d %H:%M:%S") << "] ";

    // TODO: ERROR弄成红色, WARN弄成黄色, INFO弄成绿色, DEBUG弄成蓝色
    switch(level)
    {
        case LogLevel::ERROR: std::cout << Color::BOLD << Color::RED << "[ERROR]" << Color::RESET << " "; break;
        case LogLevel::WARNING: std::cout << Color::BOLD << Color::YELLOW << "[WARN]" << Color::RESET << " "; break;
        case LogLevel::INFO: std::cout << Color::BOLD << Color::GREEN << "[INFO]" << Color::RESET << " "; break;
        case LogLevel::DEBUG: std::cout << Color::BOLD << Color::BLUE << "[DEBUG]" << Color::RESET << " "; break;
        default: std::cerr << "[Unknown Level!] "; break;
    }

    size_t pos = 0;
    size_t arg_count = sizeof...(args);
    std::vector<std::string> arg_vec;

    [[maybe_unused]]auto convertToString = [](const auto& arg) -> std::string
    {
        if constexpr(std::is_same_v<std::decay_t<decltype(arg)>, std::string>) return std::string(arg);
        else if constexpr(StringConvertable<std::decay_t<decltype(arg)>>) return std::string(arg);
        else if constexpr(ToStringConvertable<std::decay_t<decltype(arg)>>) return std::to_string(arg);
        else if constexpr(OstreamInsertable<std::decay_t<decltype(arg)>>)
        {
            std::ostringstream oss;
            oss << arg;
            return oss.str();
        }
        else return "[Unsupported type] " + std::string(typeid(arg).name());
    };

    ((arg_vec.push_back(convertToString(args))), ...);

    size_t current_arg = 0;

    while(pos < format.length() && current_arg < arg_count)
    {
        size_t next_pos = format.find("{}", pos);
        if(next_pos == std::string::npos) break;

        std::cout << format.substr(pos, next_pos - pos);
        std::cout << arg_vec[current_arg++];
        pos = next_pos + 2;
    }
    std::cout << format.substr(pos) << std::endl;
}

template<LogEnabled... Args>
inline void Logger::error(const std::string& format, Args... args)
{
    getInstance().log(LogLevel::ERROR, format, args...);
}

template<LogEnabled... Args>
inline void Logger::warn(const std::string& format, Args... args)
{
    getInstance().log(LogLevel::WARNING, format, args...);
}

template<LogEnabled... Args>
inline void Logger::info(const std::string& format, Args... args)
{
    getInstance().log(LogLevel::INFO, format, args...);
}

template<LogEnabled... Args>
inline void Logger::debug(const std::string& format, Args... args)
{
    getInstance().log(LogLevel::DEBUG, format, args...);
}
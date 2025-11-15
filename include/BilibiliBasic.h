#pragma once

#include <iostream>
#include <string>
#include <vector>
#include <filesystem>

namespace fs = std::filesystem;
using Path = fs::path;

/// @brief 直播状态
enum class LiveStatus : int
{
    OFFLINE = 0,  //!< 未开播
    LIVE = 1,     //!< 直播中
    REPLAY = 2    //!< 录播中
};

/// @brief 直播间信息类
class LiveRoomInfo
{
public:
    int room_id = 0;
    LiveStatus live_status = LiveStatus::OFFLINE;
    std::string title;
    std::string anchor;
    int online = 0;
    std::string cover_url;

    /// @brief 默认构造函数
    LiveRoomInfo() = default;

    /// @brief 直播状态string
    /// @return 直播状态字符串
    std::string getStatusString() const;

    /// @brief 打印直播间信息
    void print() const;
};

/// @brief 用户信息类
class UserCredentials
{
public:
    std::string sessdata;  //!< 登录态Session Token, 核心认证凭证
    std::string bili_jct;  //!< CSRF防伪令牌, 需要写入操作的时候提交这个令牌
    std::string buvid3;    //!< 设备标识符Browser Unique VID
    long long uid = 0;     //!< 用户ID

    /// @brief 用户信息是否合法
    /// @return true, 合法; false, 不合法
    bool isValid() const;

    /// @brief 构建用户Cookie字符串
    /// @return 用户Cookie字符串
    std::string buildCookieString() const;

    /// @brief 转化为json格式字符
    /// @return json格式字符
    std::string toJson() const;

    /// @brief 从json转为用户信息
    /// @param json_str json字符
    /// @return 用户信息
    static UserCredentials fromJson(const std::string& json_str);
};

class CredentialsManager
{
private:
    inline static const std::string CREDENTIALS_DIR = Path(__FILE__).parent_path().parent_path().string() + "/config";
    inline static const std::string CREDENTIALS_PATH = CREDENTIALS_DIR + "/user_credentials.json";

public:
    /// @brief 检查用户配置是否存在
    /// @return true, 已存在; false, 不存在
    static bool credentialsFileExists();

    /// @brief 加载用户配置
    /// @return 用户配置
    static UserCredentials loadCredentials();

    /// @brief 保存用户配置
    /// @param cred 用户配置
    static void saveCredentials(const UserCredentials& cred);
};
#pragma once

#include "BilibiliBasic.h"
#include "Config.h"
#include "Network.h"

#include <iostream>
#include <string>

class BilibiliClient
{
private:
    UserCredentials user_credentials;
    AppConfig app_config;

public:
    /// @brief 设置AppConfig
    /// @param config AppConfig
    void setConfig(const AppConfig& config);

    /// @brief 设置用户参数
    /// @param cred UserCredentials
    void setCredentials(const UserCredentials& cred);

    /// @brief 获取用户参数
    /// @return 用户参数
    const UserCredentials& getCredentials() const;

    /// @brief 是否已经登陆
    /// @return true, 已经登陆; false, 未登录
    bool isLoggedIn() const;

    /// @brief 通过room_id获取直播间信息
    /// @param room_id 直播间号
    /// @return 直播间信息
    LiveRoomInfo getLiveRoomInfo(int room_id);

    /// @brief 发送弹幕
    /// @param room_id 直播间房号
    /// @param message 弹幕消息
    /// @return true, 发送成功; false, 发送失败
    bool sendDanmaku(int room_id, const std::string& message);
};

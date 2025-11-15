#include "BilibiliClient.h"
#include "Logger.h"

void BilibiliClient::setConfig(const AppConfig& config)
{
    app_config = config;
}

void BilibiliClient::setCredentials(const UserCredentials& cred)
{
    user_credentials = cred;
}

const UserCredentials& BilibiliClient::getCredentials() const
{
    return user_credentials;
}

bool BilibiliClient::isLoggedIn() const
{
    return user_credentials.isValid();
}

LiveRoomInfo BilibiliClient::getLiveRoomInfo(int room_id)
{
    try
    {
        // 获取房间基本信息
        std::string url = "https://api.live.bilibili.com/room/v1/Room/get_info?room_id=" + std::to_string(room_id);
        std::string response = HttpClient::httpGet(url);

        // 调试模式下打印原始响应
        if(app_config.debug_mode) Logger::debug("=== 直播间API响应 ===\n{}", response);

        if(JsonUtils::hasError(response)) throw std::runtime_error("API returned error");

        LiveRoomInfo info;
        info.room_id = room_id;
        info.live_status = static_cast<LiveStatus>(JsonUtils::getInt(response, "live_status"));
        info.title = JsonUtils::getString(response, "title");
        info.online = JsonUtils::getInt(response, "online");
        info.cover_url = JsonUtils::getString(response, "cover");

        Logger::debug("解析到的直播间信息 - 状态: {}, 标题: {}, 在线: {}", 
                      static_cast<int>(info.live_status), info.title, info.online);
        
        // 从直播间信息获取主播UID
        int anchor_uid = JsonUtils::getInt(response, "uid");
        Logger::debug("从直播间信息获取到的主播UID: {}", anchor_uid);

        // 获取主播名称(使用单独的用户信息API)
        try
        {
            std::string user_url = "https://api.live.bilibili.com/live_user/v1/UserInfo/get_anchor_in_room?roomid=" + std::to_string(room_id);
            std::string user_response = HttpClient::httpGet(user_url);

            Logger::debug("主播信息API响应: {}", user_response);

            if(!JsonUtils::hasError(user_response))
            {
                // 从data.info.uname获取主播名称
                std::string anchor_name = JsonUtils::getString(user_response, "info.uname");
                if(!anchor_name.empty())
                {
                    info.anchor = anchor_name;
                    Logger::debug("成功获取主播名称: {}", anchor_name);
                }
                else
                {
                    Logger::debug("未能从主播信息API中获取uname，尝试直接获取");
                    // 备用方法：尝试直接获取
                    anchor_name = JsonUtils::getString(user_response, "uname");
                    if(!anchor_name.empty())
                    {
                        info.anchor = anchor_name;
                        Logger::debug("使用备用方法获取主播名称: {}", anchor_name);
                    }
                    else Logger::debug("主播信息API中未找到uname字段");
                }
            }
            else Logger::debug("主播信息API返回错误: {}", user_response);
        }
        catch(const std::exception& e)
        {
            Logger::debug("Failed to get anchor info from primary API: {}", e.what());

            // 备用API获取主播信息
            try
            {
                std::string alt_url = "https://api.live.bilibili.com/xlive/web-room/v1/index/getInfoByRoom?room_id=" + std::to_string(room_id);
                std::string alt_response = HttpClient::httpGet(alt_url);

                Logger::debug("备用API响应: {}", alt_response);

                if(!JsonUtils::hasError(alt_response))
                {
                    std::string anchor_name = JsonUtils::getString(alt_response, "uname");
                    if(!anchor_name.empty())
                    {
                        info.anchor = anchor_name;
                        Logger::debug("使用备用API获取主播名称: {}", anchor_name);
                    }
                    else Logger::debug("备用API中未找到uname字段");
                }
                else Logger::debug("备用API返回错误: {}", alt_response);
            }
            catch(const std::exception& e2)
            {
                Logger::debug("Failed to get anchor info from backup API: {}", e2.what());
            }
            
            // 最终备用方案:从UID获取用户信息
            if(info.anchor.empty() && anchor_uid > 0)
            {
                try
                {
                    std::string uid_url = "https://api.bilibili.com/x/web-interface/card?mid=" + std::to_string(anchor_uid);
                    std::string uid_response = HttpClient::httpGet(uid_url);

                    Logger::debug("UID用户信息API响应: {}", uid_response);

                    if(!JsonUtils::hasError(uid_response))
                    {
                        // 从 data.card.name 获取用户名称
                        std::string user_name = JsonUtils::getString(uid_response, "card.name");
                        if(!user_name.empty())
                        {
                            info.anchor = user_name;
                            Logger::debug("通过UID获取用户名称成功: {}", user_name);
                        }
                        else
                        {
                            // 尝试其他可能路径
                            user_name = JsonUtils::getString(uid_response, "name");
                            if(!user_name.empty())
                            {
                                info.anchor = user_name;
                                Logger::debug("通过UID获取用户名称成功(直接): {}", user_name);
                            }
                        }
                    }
                    else Logger::debug("UID用户信息API返回错误: {}", uid_response);
                }
                catch(const std::exception& e3)
                {
                    Logger::debug("Failed to get user info by UID: {}", e3.what());
                }
            }
        }
        
        return info;
    }
    catch(const std::exception& e)
    {
        Logger::error("Failed to get live room info: {}", e.what());
        throw;
    }
}

bool BilibiliClient::sendDanmaku(int room_id, const std::string& message)
{
    if(!isLoggedIn())
    {
        Logger::error("Cannot send danmaku: not logged in");
        return false;
    }

    try
    {
        std::string url = "https://api.live.bilibili.com/msg/send";

        auto now = std::chrono::system_clock::now();
        auto timestamp = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();

        std::ostringstream post_data;
        post_data << "color=16777215&fontsize=25&mode=1&msg=" << message 
                     << "&rnd=" << timestamp << "&roomid=" << room_id 
                     << "&bubble=0&csrf=" << user_credentials.bili_jct 
                     << "&csrf_token=" << user_credentials.bili_jct;
        
        std::string response = HttpClient::httpPost(url, post_data.str(), user_credentials.buildCookieString());

        if(JsonUtils::hasError(response))
        {
            Logger::error("Failed to send danmaku: API error");
            return false;
        }

        Logger::info("Danmaku sent successfully: {}", message);
        return true;
    }
    catch(const std::exception& e)
    {
        Logger::error("Failed to send danmaku: {}", e.what());
        return false;
    }
}
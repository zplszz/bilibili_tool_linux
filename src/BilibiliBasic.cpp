#include "BilibiliBasic.h"
#include "Logger.h"
#include "Config.h"

#include <fstream>

/// @defgroup LiveRoomInfo
/// @{
std::string LiveRoomInfo::getStatusString() const
{
    switch(live_status)
    {
        case LiveStatus::LIVE: return (Color::BOLD + Color::GREEN + "直播中" + Color::RESET);
        case LiveStatus::REPLAY: return (Color::BOLD + Color::YELLOW + "轮播中" + Color::RESET);
        case LiveStatus::OFFLINE: return (Color::BOLD + Color::RED + "未开播" + Color::RESET);
        default: return "Unknown LiveStatus";
    }
}

void LiveRoomInfo::print() const
{
    std::cout << "\n==============================================\n";
    std::cout << "📺 直播间信息\n";
    std::cout << "==============================================\n";
    std::cout << "  房间号: " << room_id << "\n";
    std::cout << "  状态:   " << getStatusString() << "\n";
    std::cout << "  主播:   " << anchor << "\n";
    std::cout << "  标题:   " << title << "\n";
    std::cout << "  当前人气值(对小up不准): " << online << "  (b站没有给直播间人数的API...)\n";
    std::cout << "==============================================\n";
}
/// @}


/// @defgroup UserCredentials
/// @{
bool UserCredentials::isValid() const
{
    return !sessdata.empty() && !bili_jct.empty() && uid > 0;
}

std::string UserCredentials::buildCookieString() const
{
    return "SESSDATA=" + sessdata + "; bili_jct=" + bili_jct + 
               "; buvid3=" + buvid3 + "; DedeUserID=" + std::to_string(uid);
}

std::string UserCredentials::toJson() const
{
    json j;
    j["sessdata"] = sessdata;
    j["bili_jct"] = bili_jct;
    j["buvid3"] = buvid3;
    j["uid"] = uid;
    return j.dump(2);
}

UserCredentials UserCredentials::fromJson(const std::string& json_str)
{
    UserCredentials cred;
    try
    {
        json j = json::parse(json_str);

        if (j.contains("sessdata")) cred.sessdata = j["sessdata"].get<std::string>();
        if (j.contains("bili_jct")) cred.bili_jct = j["bili_jct"].get<std::string>();
        if (j.contains("buvid3")) cred.buvid3 = j["buvid3"].get<std::string>();
        if (j.contains("uid")) cred.uid = j["uid"].get<long long>();
    }
    catch(const std::exception& e)
    {
        Logger::error("Failed to parse credentials JSON: {}", e.what());
    }

    return cred;
}
/// @}

/// @defgroup CredentialsManager
/// @{
bool CredentialsManager::credentialsFileExists()
{
    return fs::exists(CREDENTIALS_PATH);
}

UserCredentials CredentialsManager::loadCredentials()
{
    UserCredentials cred;
    try
    {
        if(!credentialsFileExists())
        {
            Logger::debug("Credentials file not found: {}", CREDENTIALS_PATH);
            return cred;
        }

        std::ifstream file(CREDENTIALS_PATH);
        if(!file.is_open())
        {
            Logger::error("Failed to open credentials file: {}", CREDENTIALS_PATH);
            return cred;
        }

        // 读取file中所有内容
        std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        file.close();

        cred = UserCredentials::fromJson(content);

        if(cred.isValid()) Logger::info("成功从文件加载用户凭证，用户ID: {}", cred.uid);
        else Logger::warn("凭证文件存在但数据无效");
    }
    catch(const std::exception& e)
    {
        Logger::error("加载用户凭证文件失败: {}", e.what());
    }
    
    return cred;
}

void CredentialsManager::saveCredentials(const UserCredentials& cred)
{
    try
    {
        if(!cred.isValid())
        {
            Logger::error("无法保存无效的用户凭证");
            return;
        }

        // 创建config目录
        if(!fs::exists(CREDENTIALS_DIR))
        {
            fs::create_directories(CREDENTIALS_DIR);
            Logger::info("创建配置目录: {}", CREDENTIALS_DIR);
        }

        std::ofstream file(CREDENTIALS_PATH);
        if(!file.is_open()) throw std::runtime_error("无法打开文件进行写入");

        file << cred.toJson();
        file.close();

        Logger::info("用户凭证已保存到: {}", CREDENTIALS_PATH);
    }
    catch(const std::exception& e)
    {
        Logger::error("保存用户凭证失败: {}", e.what());
    }
}
/// @}
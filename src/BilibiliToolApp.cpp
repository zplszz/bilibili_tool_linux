#include "BilibiliToolApp.h"

#include <thread>
#include <limits>

void BilibiliToolApp::setupSignalHandlers()
{
    signal(SIGINT, [](int) {
        Logger::info("Received SIGINT, shutting down...");
        std::exit(0);
    });

    signal(SIGTERM, [](int) {
        Logger::info("Received SIGINT, shutting down...");
        std::exit(0);
    });
}

void BilibiliToolApp::printBanner()
{
    std::cout << "╔══════════════════════════════════════════════════╗\n";
    std::cout << "║              🎮 B站直播间工具 v2.0               ║\n";
    std::cout << "║               功能: 状态检测 + 弹幕发送          ║\n";
    std::cout << "║                 录播 + 自动问候                  ║\n";
    std::cout << "╚══════════════════════════════════════════════════╝\n";
}

void BilibiliToolApp::setupCredentials()
{
    std::cout << "\n=== B站账号凭证设置 ===\n";

    // 先检查是否有已经保存的凭证
    UserCredentials saved_cred = CredentialsManager::loadCredentials();

    if(saved_cred.isValid())
    {
        std::cout << "发现已保存的用户凭证:\n";
        std::cout << "用户ID: " << saved_cred.uid << "\n";
        std::cout << "是否使用已保存的凭证？(y/n): ";

        std::string choice;
        std::getline(std::cin, choice);

        if(choice == "y" || choice == "Y" || choice == "是")
        {
            user_credentials = saved_cred;
            client->setCredentials(user_credentials);
            std::cout << "✅ 已加载保存的凭证!\n";
            return;
        }
    }

    std::cout << "请按照以下步骤获取凭证:\n";
    std::cout << "1. 登录B站网页版 (https://www.bilibili.com)\n";
    std::cout << "2. 按F12(Fn + F12)打开开发者工具,如果不行的话试试Ctrl+Shift+I,还是不行的话就网页任意位置右键->Inspect(检查)也能找到\n";
    std::cout << "3. 进入 Application/存储 -> Cookies -> https://www.bilibili.com\n";
    std::cout << "4. 找到并复制以下值:\n\n";

    std::cout << "请输入 SESSDATA (登录凭证): ";
    std::getline(std::cin, user_credentials.sessdata);

    std::cout << "请输入 bili_jct (CSRF令牌): ";
    std::getline(std::cin, user_credentials.bili_jct);

    std::cout << "请输入 buvid3 (设备标识): ";
    std::getline(std::cin, user_credentials.buvid3);

    std::cout << "请输入 DedeUserID (用户ID): ";
    std::string uid_str;
    std::getline(std::cin, uid_str);

    try
    {
        user_credentials.uid = std::stoll(uid_str);
    }
    catch(const std::exception& e)
    {
        std::cout << "❌ 无效的用户ID，请输入数字!\n";
        return;
    }

    client->setCredentials(user_credentials);

    std::cout << "\n✅ 凭证设置完成!\n";
    std::cout << "用户ID: " << user_credentials.uid << "\n";

    std::cout << "是否将凭证保存到文件？(y/n): ";
    std::string save_choice;
    std::getline(std::cin, save_choice);

    if(save_choice == "y" || save_choice == "Y" || save_choice == "是") CredentialsManager::saveCredentials(user_credentials);
}

void BilibiliToolApp::interactiveSendDanmaku(int room_id)
{
    std::cout << "\n=== 发送弹幕 ===\n";
    std::cout << "请输入要发送的弹幕内容: ";

    std::string message;
    std::getline(std::cin, message);

    if(message.empty())
    {
        std::cout << "❌ 弹幕内容不能为空!\n";
        return;
    }

    if(message.length() > 100)
    {
        std::cout << "❌ 弹幕内容过长(最大100字符)!\n";
        return;
    }

    if(client->sendDanmaku(room_id, message)) std::cout << "✅ 弹幕发送成功!\n";
    else std::cout << "❌ 弹幕发送失败!\n";
}

std::string BilibiliToolApp::sanitizeName(const std::string& name)
{
    std::string result = name;
    std::replace_if(result.begin(), result.end(), 
                    [](char c) { return c == '/' || c == '\\' || c == ':' || c == '*' || c == '?' || c == '"' || c == '<' || c == '>' || c == '|'; }, '_');
    return result;
}

std::string BilibiliToolApp::generateRecordingName()
{
    std::string dir = app_config.save_path;

    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    auto tm = *std::localtime(&time_t);

    std::ostringstream filename;
    filename << dir << "/" << sanitizeName(current_room_info.anchor) << "_" << sanitizeName(current_room_info.title) << "_" << std::put_time(&tm, "%Y%m%d_%H%M%S") << ".ts";

    return filename.str();
}

void BilibiliToolApp::startMonitor()
{
    if(monitoring.load())
    {
        std::cout << "❌ 监控已经在运行中\n";
        return;
    }

    std::cout << "\n🎯 启动后台监控直播间 " << current_room_id << "\n";
    std::cout << "自动问候: " << (app_config.auto_greeting ? "✅ 开启" : "❌ 关闭") << "\n";
    std::cout << "自动录播: " << (app_config.recording_enabled ? "✅ 开启" : "❌ 关闭") << "\n";
    std::cout << "调试模式: " << (app_config.debug_mode ? "✅ 开启" : "❌ 关闭") << "\n";
    std::cout << "账号状态: " << (client->isLoggedIn() ? "✅ 已登录" : "❌ 未登录") << "\n";
    std::cout << "问候语: " << app_config.greeting_msg << "\n";
    std::cout << "✅ 后台监控已启动！可以在监控期间继续使用其他功能\n\n";

    // 重置监控状态缓存
    last_live_status = -1;
    check_count = 0;
    greeting_sent = false;
    auto_recording_started = false;
    monitoring = true;

    // 启动监控线程
    monitor_thread = std::make_unique<std::thread>(&BilibiliToolApp::monitorLoop, this);
}

void BilibiliToolApp::stopMonitor()
{
    if(!monitoring.load())
    {
        std::cout << "❌ 监控未在运行\n";
        return;
    }

    monitoring = false;  // 通知监控线程停止

    if(monitor_thread && monitor_thread->joinable())
    {
        monitor_thread->join();  // 等待监控线程结束
    }

    std::cout << "\n🛑 后台监控已停止\n";
}

void BilibiliToolApp::monitorLoop()
{
    while(monitoring.load())
    {
        std::unique_lock<std::mutex> lock(monitor_mutex, std::try_to_lock);
        if(!lock.owns_lock()) {
            // 如果拿不到锁（主线程正在访问），跳过本次循环
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            continue;
        }

        check_count++;

        try
        {
            current_room_info = client->getLiveRoomInfo(current_room_id);

            // 状态变化检测
            if(last_live_status != -1 && last_live_status != static_cast<int>(current_room_info.live_status))
            {
                // 状态变化 - 在输出中显示（可以从主线程调用getMonitorStatus获取）
                if(current_room_info.live_status == LiveStatus::LIVE)
                {
                    // 自动发送问候语
                    if(app_config.auto_greeting && !greeting_sent)
                    {
                        if(client->isLoggedIn())
                        {
                            if(client->sendDanmaku(current_room_id, app_config.greeting_msg))
                            {
                                greeting_sent = true;
                            }
                        }
                    }

                    // 自动开始录播
                    if(app_config.recording_enabled && !auto_recording_started)
                    {
                        std::string live_url = "https://live.bilibili.com/" + std::to_string(current_room_id);
                        recording_params.output_file = generateRecordingName();
                        recording_params.enable_progress = true;
                        if(recorder->recordAsync(live_url, recording_params) == ErrorCode::SUCCESS)
                        {
                            auto_recording_started = true;
                        }
                    }
                }
                else if(current_room_info.live_status == LiveStatus::OFFLINE)
                {
                    greeting_sent = false;
                    auto_recording_started = false;

                    // 自动停止录播
                    if(recorder->isRecording())
                    {
                        recorder->stop();
                    }
                }
            }

            last_live_status = static_cast<int>(current_room_info.live_status);
        }
        catch(const std::exception& e)
        {
            // 错误处理，但不输出到控制台（避免干扰主线程）
            // 可以在这里记录日志
        }

        // 等待30s
        for(int i = 0; i < 30 && monitoring.load(); ++i)
        {
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
    }
}

std::string BilibiliToolApp::getMonitorStatus() const
{
    // std::lock_guard<std::mutex> lock(const_cast<std::mutex&>(monitor_mutex));  // 获取监控数据锁
    
    std::ostringstream status;
    status << "直播间: " << current_room_id << " | ";
    status << "状态: " << current_room_info.getStatusString() << " | ";
    status << "检查次数: " << check_count << " | ";
    
    if(monitoring.load())
    {
        status << "监控: ✅ 运行中";
    }
    else
    {
        status << "监控: ⏹️ 已停止";
    }
    
    return status.str();
}

void BilibiliToolApp::showMainMenu()
{
    int choice;

    while(running)
    {
        std::cout << "\n=== B站直播间工具 ===\n";
        std::cout << "当前房间: " << current_room_id << " | 状态: " << current_room_info.getStatusString() << "\n";
        std::cout << "----------------------------------------\n";
        std::cout << "1. 刷新直播间状态\n";
        std::cout << "2. 发送弹幕\n";
        std::cout << "3. 设置账号凭证\n";
        std::cout << "4. 更换房间号\n";
        std::cout << "5. 持续监控模式\n";
        std::cout << "6. 录播设置\n";
        std::cout << "7. 调试模式设置\n";
        std::cout << "8. 退出程序\n";
        std::cout << "----------------------------------------\n";
        std::cout << "请选择操作 (1-8): ";

        std::string input;
        std::getline(std::cin, input);

        try
        {
            choice = std::stoi(input);
        }
        catch(const std::invalid_argument& e)
        {
            std::cout << "❌ 无效输入，请输入数字！\n";
            continue;
        }
        catch(const std::out_of_range& e)
        {
            std::cout << "❌ 输入的选项数字过大！\n";
            continue;
        }

        std::string room_input;
        switch(choice)
        {
            case 1:
                std::cout << "\n正在获取直播间状态...\n";
                try
                {
                    current_room_info = client->getLiveRoomInfo(current_room_id);
                    current_room_info.print();
                    liveroom_url = "https://live.bilibili.com/" + std::to_string(current_room_id);
                }
                catch(const std::exception& e)
                {
                    std::cout << "❌ 获取直播间状态失败: " << e.what() << "!\n";
                }
                break;
            
            case 2:
                if(current_room_info.live_status != LiveStatus::LIVE) std::cout << "❌ 直播间未开播，无法发送弹幕!\n";
                else if(!client->isLoggedIn())
                {
                    std::cout << "❌ 请先设置账号凭证!\n";
                    setupCredentials();
                }
                else interactiveSendDanmaku(current_room_id);
                break;

            case 3:
                setupCredentials();
                break;

            case 4:
                std::cout << "请输入新的房间号: ";
                std::getline(std::cin, room_input);

                try
                {
                    int new_room_id = std::stoi(room_input);
                    if(new_room_id > 0)
                    {
                        auto new_info = client->getLiveRoomInfo(new_room_id);
                        current_room_id = new_room_id;
                        current_room_info = new_info;
                        liveroom_url = "https://live.bilibili.com/" + std::to_string(current_room_id);
                        std::cout << "✅ 已切换到房间号: " << new_room_id << "\n";
                        new_info.print();
                    }
                    else std::cout << "❌ 房间号必须大于0！\n";
                }
                catch(const std::invalid_argument& e)
                {
                    std::cout << "❌ 无效的房间号，请输入数字！\n";
                }
                catch(const std::out_of_range& e)
                {
                    std::cout << "❌ 房间号过大！\n";
                }
                catch(const std::exception& e)
                {
                    std::cout << "❌ 获取房间信息失败: " << e.what() << "\n";
                }
                break;

            case 5:
                std::cout << "\n=== 持续监控模式 ===\n";
                std::cout << "当前后台监控状态: ";
                // 切换后台监控状态
                if(isMonitoring())
                {
                    std::cout << Color::GREEN << "监控中" << Color::RESET << std::endl;
                    std::cout << "当前监控状态: " << getMonitorStatus() << std::endl;
                    std::cout << "是否继续监控?[y/n]: ";
                    char choice;
                    std::cin >> choice;
                    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                    if(choice == 'n' || choice == 'N')
                    {
                        stopMonitor();
                        break;
                    }
                }
                else
                {
                    std::cout << Color::YELLOW << "暂未监控" << Color::RESET << std::endl;
                    std::cout << "是否开始监控?[y/n]: ";
                    char choice;
                    std::cin >> choice;
                    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                    if(choice == 'y' || choice == 'Y') startMonitor();
                }
                
                // 显示当前监控状态
                std::cout << "📡 " << getMonitorStatus() << "\n";
                
                // 等待一秒让用户看到状态
                std::this_thread::sleep_for(std::chrono::seconds(1));
                break;

            case 6:
                setupRecording();
                break;

            case 7:
                toggleDebugMode();
                break;

            case 8:
                std::cout << "👋 再见!感谢使用B站直播间工具\n";
                running = false;
                return;

            default:
                std::cout << "❌ 无效的选择，请输入1-8之间的数字!\n";
        }
    }
}

void BilibiliToolApp::setupRecording()
{
    auto qualityString = [](const Quality& quality) -> std::string
    {
        switch(quality)
        {
            case Quality::SD: return "SD(标清) ";
            case Quality::HD: return "HD(高清) ";
            case Quality::FHD: return "FHD(超高清) ";
            case Quality::BHD: return "BHD(蓝光) ";
            case Quality::ORIGINAL: return "ORIGINAL(原画) ";
            default: return "";
        }
    };

    auto recordingString = [](const RecordingState& state) -> std::string
    {
        switch (state)
        {
            case RecordingState::IDLE: return "未录制";
            case RecordingState::FINDING_STREAMS: return "正在寻找推流源";
            case RecordingState::CONNECTING: return "正在连接推流源";
            case RecordingState::RECORDING: return "正在录制中";
            case RecordingState::PAUSED: return "录制暂停中";
            case RecordingState::STOPPING: return "录制停止";
            case RecordingState::COMPLETED: return "录制完成";
            case RecordingState::FAILED: return "录制失败";
            default: return "UNKNOWN";
        }
    };

    int choice;
    while(1)
    {
        std::cout << "\n=== 当前录播设置 ===\n";
        std::cout << "当前录播状态: " << recordingString(recorder->getState()) << std::endl;
        std::cout << "录播时间限制(单位: s, 0表示没有限制): " << recording_params.duration_limit << std::endl;
        std::cout << "录播视频大小限制(单位: MB, 0表示没有限制): " << recording_params.max_file_size << std::endl;
        std::cout << "当前可用的录播画质: ";
        std::vector<Quality> available_qualities = recorder->getAvailableQualities(liveroom_url);
        for(const auto& q : available_qualities) std::cout << qualityString(q);
        std::cout << std::endl;
        std::cout << "当前默认录播画质: " << qualityString(recorder->getDefaultQuality()) << std::endl;
        std::cout << std::endl;

        std::cout << "\n=== 可选操作 ===\n";
        if(recorder->isRecording()) std::cout << "1. 结束当前录制" << std::endl;
        else std::cout << "1. 开始录制" << std::endl;
        std::cout << "2. 设置录播时间限制" << std::endl;
        std::cout << "3. 设置录播大小限制" << std::endl;
        std::cout << "4. 选择默认录播画质" << std::endl;
        std::cout << "5. 退出录播设置" << std::endl;
        std::cout << "选择操作(1-5): ";

        std::string input;
        std::getline(std::cin, input);

        try
        {
            choice = std::stoi(input);
        }
        catch (const std::invalid_argument& e)
        {
            std::cout << "❌ 无效输入，请输入数字！\n";
            continue;
        }
        catch (const std::out_of_range& e)
        {
            std::cout << "❌ 输入的选项数字过大！\n";
            continue;
        }

        switch(choice)
        {
            case 1:
                if(recorder->isRecording()) recorder->stop();
                else
                {
                    std::cout << "开始录制，URL: " << liveroom_url << std::endl;
                    
                    // 重置录制器状态（关键！确保stop_requested为false）
                    recorder->reset();
                    
                    // 设置输出文件路径
                    recording_params.output_file = generateRecordingName();
                    recording_params.enable_progress = true;
                    
                    std::cout << "输出文件: " << recording_params.output_file << std::endl;
                    std::cout << "时间限制: " << recording_params.duration_limit << "秒" << std::endl;
                    std::cout << "大小限制: " << recording_params.max_file_size << "MB" << std::endl;
                    
                    auto result = recorder->recordAsync(liveroom_url, recording_params);
                    
                    // 获取最终状态和信息
                    auto final_state = recorder->getState();
                    auto last_error = recorder->getLastError();
                    
                    if(result == ErrorCode::SUCCESS)
                    {
                        std::cout << "✅ 录制开始!" << std::endl;
                    }
                    else
                    {
                        std::cout << "❌ 录制开始错误 - ";
                        std::cout << "错误码: " << static_cast<int>(result) 
                                  << ", 最终状态: " << static_cast<int>(final_state);
                        if(!last_error.empty())
                            std::cout << ", 错误信息: " << last_error;
                        std::cout << std::endl;
                    }
                }
                break;

            case 2:
                std::cout << "\n输入录播时间限制(单位: s): ";
                std::cin >> recording_params.duration_limit;
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n'); // 清除输入缓冲区
                break;

            case 3:
                std::cout << "\n输入录播大小限制(单位: MB): ";
                std::cin >> recording_params.max_file_size;
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n'); // 清除输入缓冲区
                break;

            case 4:
                while(1)
                {
                    std::cout << "\n输入默认画质(0-4分别为: 标清、高清、超清、蓝光、原画): ";
                    int quality;
                    std::cin >> quality;
                    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n'); // 清除输入缓冲区
                    if(quality < 0 || quality > 4)
                    {
                        std::cout << "输入0-4之间的数!" << std::endl;
                        continue;
                    }
                    
                    recorder->setDefaultQuality(static_cast<Quality>(quality));
                    break;
                }
                break;
            
            case 5:
                return;

            default:
                std::cout << "选择1-5之间的操作!" << std::endl;
        }
    }
}

void BilibiliToolApp::toggleDebugMode()
{
    std::cout << "\n=== 调试模式设置 ===\n";
    std::cout << "当前调试模式: " << (app_config.debug_mode ? "✅ 开启" : "❌ 关闭") << "\n";
    std::cout << "是否切换调试模式？(1=开启, 0=关闭): ";

    std::string input;
    std::getline(std::cin, input);
    app_config.debug_mode = (input == "1");
    
    Logger::getInstance().setLevel(app_config.debug_mode ? LogLevel::DEBUG : LogLevel::INFO);
    
    ConfigManager::saveConfig(app_config);
    std::cout << "✅ 调试模式设置完成！\n";
}

BilibiliToolApp::BilibiliToolApp()
{
    setupSignalHandlers();

    // 初始化libcurl
    curl_global_init(CURL_GLOBAL_ALL);

    // 创建管理器
    recorder = std::make_unique<Recorder>();
    client = std::make_unique<BilibiliClient>();

    // 加载配置
    app_config = ConfigManager::loadConfig();
    app_config.createSaveDirectory();

    // 设置客户端配置
    client->setConfig(app_config);

    // 设置日志级别
    Logger::getInstance().setLevel(app_config.debug_mode ? LogLevel::DEBUG : LogLevel::INFO);
}

BilibiliToolApp::~BilibiliToolApp()
{
    // 停止正在进行的录播
    if(recorder->isRecording()) recorder->stop();

    // 清理libcurl
    curl_global_cleanup();
}

void BilibiliToolApp::run()
{
    printBanner();

    std::cout << "请输入直播间房间号: ";
    std::string input;
    std::getline(std::cin, input);

    try
    {
        current_room_id = std::stoi(input);
        if(current_room_id <= 0)
        {
            std::cout << "❌ 房间号必须大于0！\n";
            return;
        }
    }
    catch(const std::invalid_argument& e)
    {
        std::cout << "❌ 无效的房间号，请输入数字！\n";
        return;
    }
    catch(const std::out_of_range& e)
    {
        std::cout << "❌ 房间号过大！\n";
        return;
    }

    try
    {
        // 验证房间号并获取初始状态
        current_room_info = client->getLiveRoomInfo(current_room_id);
        current_room_info.print();
        liveroom_url = "https://live.bilibili.com/" + std::to_string(current_room_id);

        // 进入主菜单
        showMainMenu();
    }
    catch(const std::exception& e)
    {
        std::cout << "❌ 无效的房间号或网络连接错误: " << e.what() << "\n";
        std::cout << "请检查:\n";
        std::cout << "1. 房间号是否正确\n";
        std::cout << "2. 网络连接是否正常\n";
        std::cout << "3. 是否可以访问 https://live.bilibili.com\n";
    }
}

int main()
{
    try
    {
        BilibiliToolApp app;
        app.run();
    }
    catch(const std::exception& e)
    {
        std::cerr << "程序运行出错: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
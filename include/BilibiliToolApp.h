#pragma once

#include "BilibiliBasic.h"
#include "BilibiliClient.h"
#include "Config.h"
#include "Logger.h"
#include "Network.h"
#include "Recorder.h"

#include <atomic>
#include <thread>
#include <mutex>

/// @brief 应用程序主类
class BilibiliToolApp
{
private:
    AppConfig app_config;                    //!< 应用设置
    UserCredentials user_credentials;        //!< 用户信息
    std::unique_ptr<Recorder> recorder;      //!< 录屏工具
    RecordingParams recording_params;        //!< 录屏参数
    std::unique_ptr<BilibiliClient> client;  //!< 直播功能
    std::atomic<bool> running{true};         //!< 是否正在运行
    int current_room_id = 0;                 //!< 当前直播间房号
    LiveRoomInfo current_room_info;          //!< 当前直播间信息
    std::string liveroom_url;                //!< 当前直播间url
    
    // 后台监控相关
    std::unique_ptr<std::thread> monitor_thread;  //!< 监控后台线程
    std::atomic<bool> monitoring{false};          //!< 是否正在监控
    std::mutex monitor_mutex;                     //!< 监控数据互斥锁
    
    // 监控状态缓存
    int last_live_status = -1;          //!< 上次直播状态
    int check_count = 0;                //!< 检查次数
    bool greeting_sent = false;         //!< 问候语是否已发送
    bool auto_recording_started = false; //!< 自动录播是否已启动

    /// @brief 信号处理
    void setupSignalHandlers();

    /// @brief 打印标志
    void printBanner();

    /// @brief 设置用户信息
    void setupCredentials();

    /// @brief 发送弹幕
    /// @param room_id 直播间房号
    void interactiveSendDanmaku(int room_id);

    /// @brief 将名字转为_连接的形式
    /// @param name 名字
    /// @return 转化后名字
    std::string sanitizeName(const std::string& name);

    /// @brief 生成录播文件名称
    /// @return 录播文件名称
    std::string generateRecordingName();

    /// @brief 开始后台监控直播状态
    /// @note 非阻塞，在后台线程运行
    void startMonitor();

    /// @brief 停止后台监控
    void stopMonitor();

    /// @brief 检查是否正在监控
    /// @return true 正在监控，false 未监控
    bool isMonitoring() const { return monitoring.load(); }

    /// @brief 获取监控状态信息（线程安全）
    /// @return 包含直播间状态的字符串
    std::string getMonitorStatus() const;

    /// @brief 展示菜单
    void showMainMenu();

    /// @brief 实际执行监控的后台线程函数
    void monitorLoop();

    /// @brief 设置录播
    void setupRecording();

    /// @brief 转换为debug模式
    void toggleDebugMode();

public:
    /// @brief 构造函数
    BilibiliToolApp();

    /// @brief 析构函数
    ~BilibiliToolApp();

    /// @brief 运行
    void run();
};
#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <chrono>
#include <atomic>
#include <thread>

/// @brief 直播流的类型
enum class StreamType : int
{
    UNKNOWN = -1,   //!< 不知道
    HTTP_FLV = 0,  //!< HTTP FLV 流
    HTTP_TS = 1,   //!< HTTP TS流
    HLS = 2,       //!< HLS流
};

/// @brief 直播流的画质
enum class Quality : int
{
    UNKNOWN = -1,  //!< 不知道
    SD = 0,        //!< 标清
    HD = 1,        //!< 高清
    FHD = 2,       //!< 超清
    BHD = 3,       //!< 蓝光
    ORIGINAL = 4   //!< 原画
};

/// @brief 直播源信息
struct StreamInfo
{
    std::string name;     //!< 直播流类型的string(e.g. "httpstream", "hls")
    StreamType type;      //!< 直播流的类型
    std::string url;      //!< 直播流URL
    Quality quality;      //!< 直播流画质
    int bitrate;          //!< 比特率(单位bps)
    std::string format;   //!< 最终格式(e.g. "flv", "ts")
    bool is_alternative;  //!< 是否是一个可更换的直播流
};

/// @brief 录制的一些参数
struct RecordingParams
{
    std::string output_file;       //!< 输出文件的路径
    std::string stream_name;       //!< 特定的流名称(empty = auto)
    int64_t duration_limit = 0;    //!< 录播持续时间限制(单位: s, 0 = no limit)
    int max_file_size = 0;         //!< 文件大小限制(单位: MB, 0 = no limit)
    bool enable_split = false;     //!< 允许文件分割
    int split_duration = 3600;     //!< 分割的时间
    std::string format = "flv";    //!< 输出的格式

    bool enable_progress = false;  //!< 允许进度回调
    int progress_interval = 1;     //!< 进度回调时间间隔(s)

    int timeout = 20;              //!< 网络超时限制
    int retry_count = 3;           //!< 重试限制
};

/// @brief 进度信息
struct ProgressInfo
{
    int64_t bytes_written;      //!< 总计写入多少bytes
    int64_t duration_recorded;  //!< 当前间隔多少ms
    double speed;               //!< 录制速度(bytes/sec)
    int64_t file_size;          //!< 当前文件大小
};

/// @brief 错误码
enum class ErrorCode : int
{
    SUCCESS = 0,         //!< 没问题
    INVALID_URL = 1,     //!< 不合法的URL
    NO_STREAMS = 2,      //!< 没有推流
    NETWORK_ERROR = 3,   //!< 网络错误
    IO_ERROR = 4,        //!< I/O错误
    FFMPEG_ERROR = 5,    //!< ffmpeg错误
    TIMEOUT = 6,         //!< 超时
    USER_CANCELLED = 7,  //!< 用户自己取消
    UNKNOWN_ERROR = 99   //!< 未知错误
};

enum class RecordingState : int
{
    IDLE = 0,            //!< 没有录制
    FINDING_STREAMS = 1, //!< 正在寻找合适推流源
    CONNECTING = 2,      //!< 正在连接推流源
    RECORDING = 3,       //!< 正在录制
    PAUSED = 4,          //!< 录制暂停
    STOPPING = 5,        //!< 录制停止
    COMPLETED = 6,       //!< 录制完成
    FAILED = 7           //!< 录制失败
};

/// @defgroup Callback types
///@{
using ProgressCallback = std::function<void(const ProgressInfo&)>;         //!< 进度回调
using StateCallback = std::function<void(RecordingState)>;                 //!< 录制状态回调
using ErrorCallback = std::function<void(ErrorCode, const std::string&)>;  //!< 错误码回调
using FormatCallback = std::function<void(const std::string&)>;            //!< 格式回调
///@}

/// @brief RecorderImpl类——实现
class RecorderImpl
{
public:
    RecorderImpl(const std::string& user_agent = "BilibiliRecorder/1.0");
    ~RecorderImpl();
    std::vector<StreamInfo> getStreams(const std::string& url);
    ErrorCode recordSync(const std::string& url, const RecordingParams& params);
    ErrorCode recordAsync(const std::string& url, const RecordingParams& params);
    void setDefaultQuality(Quality quality);
    void stop();
    void reset();  // 重置录制器状态
    bool pause();
    bool resume();
    RecordingState getState() const;
    bool isRecording() const;
    bool waitForCompletion(int timeout_ms = 0);
    void setProgressCallback(ProgressCallback callback);
    void setStateCallback(StateCallback callback);
    void setErrorCallback(ErrorCallback callback);
    void setFormatCallback(FormatCallback callback);
    std::string getLastError() const;
    ProgressInfo getProgress() const;
    Quality getDefaultQuality() const;
private:
    struct BilibiliStreamUrl
    {
        std::string url;
        int quality;
        int bitrate;
    };

    std::string user_agent;
    std::atomic<RecordingState> state;
    std::atomic<bool> stop_requested;
    std::atomic<bool> pause_requested;
    bool used_async_thread = false;  // 标记是否使用了异步线程
    
    ProgressCallback progress_callback;
    StateCallback state_callback;
    ErrorCallback error_callback;
    FormatCallback format_callback;

    std::thread recording_thread;
    std::string last_error;
    ProgressInfo progress;
    Quality default_quality = Quality::UNKNOWN;

    std::string extractRoomID(const std::string& url);
    std::vector<BilibiliStreamUrl> getBilibiliStreams(const std::string& room_id);
    std::vector<BilibiliStreamUrl> getHLSStreams(const std::string& room_id);
    Quality qualityFromBilibiliQn(int qn);
    const StreamInfo* selectBestStream(const std::vector<StreamInfo>& streams);
    
    ErrorCode recordStreamSync(const StreamInfo& stream, const RecordingParams& params);
    ErrorCode recordStreamAsync(const StreamInfo& stream, const RecordingParams& params);
    ErrorCode recordStreamInternal(const StreamInfo& stream, const RecordingParams& params, bool async);
    ErrorCode doRecording(const StreamInfo& stream, const RecordingParams& params);

    static size_t writeCallback(char* ptr, size_t size, size_t num_mem_block, void* user_param);
    void updateState(RecordingState new_state);
};

/// @brief Recorder类——接口
class Recorder
{
public:
    /// @brief 构造函数
    /// @param user_agent (Optional)User-Agent字符信息
    explicit Recorder(const std::string& user_agent = "");

    /// @brief 析构函数
    ~Recorder();

    /// @brief 删除拷贝构造
    Recorder(const Recorder&) = delete;

    /// @brief 删除拷贝赋值
    Recorder& operator=(const Recorder&) = delete;

    /// @brief 移动构造
    Recorder(Recorder&&) noexcept;

    /// @brief 移动赋值
    Recorder& operator=(Recorder&&) noexcept;

    /// @brief 获取一个直播URL的可用推流源
    /// @param url bilibili直播间URL(e.g. "https://live.bilibili.com/12345")
    /// @return 可用推流源的vector
    /// @throw std::runtime_error 网络错误或解析错误
    std::vector<StreamInfo> getStreams(const std::string& url);

    /// @brief 同步录制(阻塞线程,直到录制完成或者报错)
    /// @param url 直播间URL
    /// @param params 录制参数
    /// @return 错误码
    /// @example
    /// @code
    /// Recorder recorder;
    /// RecordingParams params;
    /// params.output_file = "output.ts";
    /// params.duration_limit = 3600; // 1h
    /// auto result = recorder.recordSync("https://live.bilibili.com/12345", params);
    /// if(result == ErrorCode::SUCCESS) std::cout << "Record completed successfully!" << std::endl;
    /// @endcode
    ErrorCode recordSync(const std::string& url, const RecordingParams& params);

    /// @brief 异步录制(不阻塞线程)
    /// 在另一个线程中开始录制,并立即返回
    /// 使用setProgressCallback()来监控进程
    /// 使用stop()来结束录制
    /// @param url 直播间URL
    /// @param params 录制参数
    /// @return 错误码
    /// @example
    /// @code
    /// Recorder recorder;
    /// recorder.setProgressCallback([](const ProgressInfo& info)
    /// {
    ///     std::cout << "Recorded: " << info.bytes_written / 1024 / 1024 << " MB\n";
    /// });
    /// RecordingParams params;
    /// params.output_file = "output.ts";
    /// auto result = recorder.recordAsync("https://live.bilibili.com/12345", params);
    /// if(result == ErrorCode::SUCCESS)
    /// {
    ///     std::this_thread::sleep_for(std::chrono::hours(1));
    ///     recorder.stop();
    /// }
    /// @endcode
    ErrorCode recordAsync(const std::string& url, const RecordingParams& params);

    /// @brief 停止当前录制
    /// @note 可以被任意线程唤起
    void stop();

    /// @brief 暂停当前录制
    /// @return true为暂停成功; false为暂停失败
    bool pause();

    /// @brief 重新进行暂停的录制
    /// @return true为重启成功; false为重启失败
    bool resume();

    /// @brief 重置录制器状态
    /// @note 在每次录制开始前调用，确保状态干净
    void reset();

    /// @brief 获取当前录制状态
    /// @return 当前录制状态
    RecordingState getState() const;

    /// @brief 检查当前是否正在录制
    /// @return true为正在录制; false为未录制
    bool isRecording() const;

    /// @brief 等待录制结束
    /// @param timeout_ms 超时限制(ms), default = 0 = infinite
    /// @return true为录制完成, false为超时
    bool waitForCompletion(int timeout_ms = 0);

    /// @brief 设置进度回调函数
    /// @param callback 进度回调函数,显示进度信息
    /// @note 可以在任意时候被唤起(录制中也可以)
    void setProgressCallback(ProgressCallback callback);

    /// @brief 设置状态变化回调函数
    /// @param callback 在录制状态变化时被使用的回调函数
    void setStateCallback(StateCallback callback);

    /// @brief 设置错误回调
    /// @param callback 在出现错误时被唤起的回调函数
    void setErrorCallback(ErrorCallback callback);

    /// @brief 设置用于格式检测的回调函数
    /// @param callback 当检测到推流格式的时候被唤起的回调函数
    void setFormatCallback(FormatCallback callback);

    /// @brief 最后的错误信息
    /// @return 错误信息字符
    std::string getLastError() const;

    /// @brief 获取当前进程
    /// @return 当前进程信息
    /// @note 只有在录制的时候才能用
    ProgressInfo getProgress() const;

    /// @brief 获取直播间URL推流的画质
    /// @param url 直播间URL
    /// @return 可用画质的vector
    std::vector<Quality> getAvailableQualities(const std::string& url);

    /// @brief 设置默认画质
    /// @param quality 默认画质(并不代表一定是这个画质)
    void setDefaultQuality(Quality quality);

    /// @brief 获取当前默认画质
    /// @return 当前默认画质
    Quality getDefaultQuality() const;

private:
    std::unique_ptr<RecorderImpl> recorder_impl;
};

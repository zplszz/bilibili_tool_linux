#include "Recorder.h"
#include "Network.h"
#include "Config.h"
#include "Logger.h"

#include <curl/curl.h>
#include <nlohmann/json.hpp>
#include <iostream>
#include <thread>
#include <atomic>
#include <chrono>
#include <sstream>
#include <fstream>
#include <system_error>

extern "C"
{
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libavutil/avutil.h>
#include <libavutil/dict.h>
#include <libavutil/opt.h>
}

RecorderImpl::RecorderImpl(const std::string& user_agent) :
    user_agent(user_agent),
    state(RecordingState::IDLE),
    stop_requested(false),
    pause_requested(false),
    used_async_thread(false),  // 初始化标志
    default_quality(Quality::UNKNOWN)
{
    avformat_network_init();
}

RecorderImpl::~RecorderImpl()
{
    stop();
    avformat_network_deinit();
}

std::vector<StreamInfo> RecorderImpl::getStreams(const std::string& url)
{
    std::vector<StreamInfo> streams;

    try
    {
        std::string room_id = extractRoomID(url);
        if(room_id.empty()) throw std::runtime_error("Invalid Bilibili URL");

        // 从Bilibili API中获取推流URLs
        auto stream_urls = getBilibiliStreams(room_id);

        for(size_t i = 0; i < stream_urls.size(); ++i)
        {
            const auto& url_info = stream_urls[i];

            StreamInfo info;
            info.name = (i == 0) ? "httpstream" : "httpstream_alt" + std::to_string(i);
            info.type = StreamType::HTTP_FLV;
            info.url = url_info.url;
            info.quality = qualityFromBilibiliQn(url_info.quality);
            info.bitrate = url_info.bitrate;
            info.format = "flv";
            info.is_alternative = (i > 0);

            streams.push_back(info);
        }

        // 获取HLS推流
        auto hls_streams = getHLSStreams(room_id);
        for(size_t i = 0; i < hls_streams.size(); ++i)
        {
            const auto& url_info = hls_streams[i];

            StreamInfo info;
            info.name = (i == 0) ? "hls": "hls_alt" + std::to_string(i);
            info.type = StreamType::HLS;
            info.url = url_info.url;
            info.quality = qualityFromBilibiliQn(url_info.quality);
            info.bitrate = url_info.bitrate;
            info.format = "hls";
            info.is_alternative = (i > 0);

            streams.push_back(info);
        }

        // 将所有推流按照画质偏好排序(如果设置了)
        if(default_quality != Quality::UNKNOWN && !streams.empty())
        {
            std::sort(streams.begin(), streams.end(), [this](const StreamInfo& a, const StreamInfo& b){
                // 计算两个画质与偏好画质的差距
                int dist_a = std::abs(static_cast<int>(a.quality) - static_cast<int>(default_quality));
                int dist_b = std::abs(static_cast<int>(b.quality) - static_cast<int>(default_quality));

                // 如果差距相同,默认选择画质更高的
                if(dist_a == dist_b) return a.bitrate > b.bitrate;

                return dist_a < dist_b;
            });
        }
    }
    catch(const std::exception& e)
    {
        last_error = e.what();
        if(error_callback) error_callback(ErrorCode::NETWORK_ERROR, last_error);
        throw;
    }

    return streams;
}

ErrorCode RecorderImpl::recordSync(const std::string& url, const RecordingParams& params)
{
    try
    {
        auto streams = getStreams(url);
        if(streams.empty()) return ErrorCode::NO_STREAMS;

        // 选择最好的推流
        const StreamInfo* selected_stream = selectBestStream(streams);
        if(!selected_stream) return ErrorCode::NO_STREAMS;

        // 开始录制
        return recordStreamSync(*selected_stream, params);
    }
    catch(const std::exception& e)
    {
        last_error = e.what();
        if(error_callback) error_callback(ErrorCode::NETWORK_ERROR, last_error);
        return ErrorCode::UNKNOWN_ERROR;
    }
}

ErrorCode RecorderImpl::recordAsync(const std::string& url, const RecordingParams& params)
{
    try
    {
        auto streams = getStreams(url);
        if(streams.empty()) return ErrorCode::NO_STREAMS;

        // 选择最好的推流
        const StreamInfo* selected_stream = selectBestStream(streams);
        if(!selected_stream) return ErrorCode::NO_STREAMS;

        // 开始录制
        return recordStreamAsync(*selected_stream, params);
    }
    catch(const std::exception& e)
    {
        last_error = e.what();
        if(error_callback) error_callback(ErrorCode::NETWORK_ERROR, last_error);
        return ErrorCode::UNKNOWN_ERROR;
    }
}

void RecorderImpl::setDefaultQuality(Quality quality)
{
    default_quality = quality;
}

void RecorderImpl::stop()
{
    stop_requested = true;
    pause_requested = false; // 停止的时候覆盖暂停状态
    
    // 只有在使用了异步线程时才尝试join
    if(used_async_thread && recording_thread.joinable())
    {
        try
        {
            recording_thread.join();
        }
        catch(const std::system_error& e)
        {
            // 线程可能已经结束了，这不算错误
            Logger::debug("Thread join failed (likely already finished): {}", e.what());
        }
    }
    
    updateState(RecordingState::IDLE);
    used_async_thread = false;  // 重置标志
}

void RecorderImpl::reset()
{
    // 重置所有状态标志
    stop_requested = false;
    pause_requested = false;
    used_async_thread = false;
    last_error.clear();
    progress = ProgressInfo();  // 重置进度信息
    
    // 确保线程已清理
    if(recording_thread.joinable())
    {
        try
        {
            recording_thread.join();
        }
        catch(...) {}
    }
    
    updateState(RecordingState::IDLE);
    Logger::debug("Recorder state reset complete");
}

bool RecorderImpl::pause()
{
    if(state != RecordingState::RECORDING) return false;

    pause_requested = true;
    updateState(RecordingState::PAUSED);
    return false;
}

bool RecorderImpl::resume()
{
    if(state != RecordingState::PAUSED) return false;

    pause_requested = false;
    updateState(RecordingState::RECORDING);
    return false;
}

RecordingState RecorderImpl::getState() const
{
    return state;
}

bool RecorderImpl::isRecording() const
{
    return state == RecordingState::RECORDING || state == RecordingState::PAUSED;
}

bool RecorderImpl::waitForCompletion(int timeout_ms)
{
    if(!recording_thread.joinable()) return true;

    if(timeout_ms > 0)
    {
        auto start = std::chrono::steady_clock::now();
        while(recording_thread.joinable() && 
              std::chrono::steady_clock::now() - start < std::chrono::milliseconds(timeout_ms))
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        return !recording_thread.joinable();
    }
    else
    {
        recording_thread.join();
        return true;
    }
}

void RecorderImpl::setProgressCallback(ProgressCallback callback)
{
    progress_callback = callback;
}

void RecorderImpl::setStateCallback(StateCallback callback)
{
    state_callback = callback;
}

void RecorderImpl::setErrorCallback(ErrorCallback callback)
{
    error_callback = callback;
}

void RecorderImpl::setFormatCallback(FormatCallback callback)
{
    format_callback = callback;
}

std::string RecorderImpl::getLastError() const
{
    return last_error;
}

ProgressInfo RecorderImpl::getProgress() const
{
    return progress;
}

std::string RecorderImpl::extractRoomID(const std::string& url)
{
    // 从URL中获取房间号
    size_t pos = url.rfind('/');
    if(pos == std::string::npos) return "";

    std::string room_id = url.substr(pos + 1);

    // 移除请求参数
    pos = room_id.find('?');
    if(pos != std::string::npos) room_id = room_id.substr(0, pos);

    return room_id;
}

std::vector<RecorderImpl::BilibiliStreamUrl> RecorderImpl::getBilibiliStreams(const std::string& room_id)
{
    std::vector<BilibiliStreamUrl> streams;
    std::string api_url = "https://api.live.bilibili.com/room/v1/Room/playUrl";

    CurlHandle curl_handle;
    std::string response_data;

    // 构建请求字符
    std::string query = api_url + "?cid=" + room_id + "&platform=web&quality=4";

    curl_handle.setOption(CURLOPT_URL, query.c_str());
    curl_handle.setOption(CURLOPT_WRITEFUNCTION, writeCallback);
    curl_handle.setOption(CURLOPT_WRITEDATA, &response_data);
    curl_handle.setOption(CURLOPT_USERAGENT, user_agent.c_str());
    curl_handle.setOption(CURLOPT_TIMEOUT, 30L);
    curl_handle.setOption(CURLOPT_SSL_VERIFYPEER, 1L);

    CURLcode res = curl_handle.perform();
    if(res != CURLE_OK) throw std::runtime_error(std::string("CURL Request Failed: ") + curl_easy_strerror(res));

    // 解析JSON响应
    if(JsonUtils::hasError(response_data)) throw std::runtime_error("API return error code: " + std::to_string(JsonUtils::getInt(response_data, "code", false)));

    // 解读推流URLs
    json durl = JsonUtils::get<json>(response_data, "durl", true);
    for(const auto& item : durl)
    {
        BilibiliStreamUrl stream;
        stream.url = item["url"];
        stream.quality = 10000; // 默认画质
        stream.bitrate = 0;
        streams.push_back(stream);
    }

    return streams;
}

std::vector<RecorderImpl::BilibiliStreamUrl> RecorderImpl::getHLSStreams(const std::string& room_id)
{
    std::vector<BilibiliStreamUrl> streams;
    std::string api_url = "https://api.live.bilibili.com/xlive/web-room/v2/index/getRoomPlayInfo";

    CurlHandle curl_handle;
    std::string response_data;

    // 构建请求字符
    std::ostringstream query;
    query << api_url << "?room_id=" << room_id << "&no_playurl=0&mask=1&qn=0&platform=web"
          << "&protocol=0,1&format=0,1,2&codec=0,1,2&dolby=5&panorama=1";
    
    curl_handle.setOption(CURLOPT_URL, query.str().c_str());
    curl_handle.setOption(CURLOPT_WRITEFUNCTION, writeCallback);
    curl_handle.setOption(CURLOPT_WRITEDATA, &response_data);
    curl_handle.setOption(CURLOPT_USERAGENT, user_agent.c_str());
    curl_handle.setOption(CURLOPT_TIMEOUT, 30L);
    curl_handle.setOption(CURLOPT_SSL_VERIFYPEER, 1L);

    CURLcode res = curl_handle.perform();
    if(res != CURLE_OK) return streams; // 在HLS失败时候返回空而不返回错误

    try
    {
        if(JsonUtils::hasError(response_data)) return streams;

        json playurl_info = JsonUtils::get<json>(response_data, "playurl_info", true);
        if(!playurl_info.is_object()) return streams;

        json playurl = JsonUtils::get<json>(playurl_info, "playurl", true, json());
        if(!playurl.is_object()) return streams;
        
        json stream_array = JsonUtils::get<json>(playurl, "stream", true, json::array());
        if(!stream_array.is_array()) return streams;

        for(const auto& stream : stream_array)
        {
            if (!JsonUtils::getString(stream.dump(), "protocol_name", false).empty() &&
                JsonUtils::getString(stream.dump(), "protocol_name", false) == "http_hls")
            {
                json format_array = JsonUtils::get<json>(stream, "format", false, json::array());
                if(!format_array.is_array()) continue;
                
                for (const auto& format : format_array)
                {
                    std::string format_name = JsonUtils::getString(format.dump(), "format_name", false);
                    if (format_name == "ts" || format_name == "fmp4")
                    {
                        json codec_array = JsonUtils::get<json>(format, "codec", false, json::array());
                        if(!codec_array.is_array()) continue;
                        
                        for (const auto& codec : codec_array)
                        {
                            if (JsonUtils::getString(codec.dump(), "codec_name", false) == "avc")
                            {
                                std::string base_url = JsonUtils::getString(codec.dump(), "base_url", false);
                                json url_info_array = JsonUtils::get<json>(codec, "url_info", false, json::array());
                                if(!url_info_array.is_array()) continue;
                                
                                for (const auto& url_info : url_info_array)
                                {
                                    BilibiliStreamUrl stream;
                                    stream.url = JsonUtils::getString(url_info.dump(), "host", false) + 
                                                base_url + 
                                                JsonUtils::getString(url_info.dump(), "extra", false);
                                    stream.quality = JsonUtils::getInt(codec.dump(), "current_qn", false);
                                    stream.bitrate = JsonUtils::getInt(codec.dump(), "bitrate", false);
                                    streams.push_back(stream);
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    catch(...)
    {
        // 没有错误操作
    }

    return streams;
}

Quality RecorderImpl::qualityFromBilibiliQn(int qn)
{
    switch(qn)
    {
        case 20000: return Quality::BHD;
        case 10000: return Quality::FHD;
        case 400: return Quality::HD;
        case 250: return Quality::SD;
        default: return Quality::UNKNOWN;
    }
}

const StreamInfo* RecorderImpl::selectBestStream(const std::vector<StreamInfo>& streams)
{
    if(streams.empty()) return nullptr;

    // HTTP流 > HLS流
    for(const auto& stream : streams)
    {
        if(stream.type == StreamType::HTTP_FLV && !stream.is_alternative) return &stream;
    }

    for(const auto& stream : streams)
    {
        if(stream.type == StreamType::HLS && !stream.is_alternative) return &stream;
    }

    // 没招了就返回第一个
    return &streams[0];
}

ErrorCode RecorderImpl::recordStreamSync(const StreamInfo& stream, const RecordingParams& params)
{
    return recordStreamInternal(stream, params, false);
}

ErrorCode RecorderImpl::recordStreamAsync(const StreamInfo& stream, const RecordingParams& params)
{
    return recordStreamInternal(stream, params, true);
}

ErrorCode RecorderImpl::recordStreamInternal(const StreamInfo& stream, const RecordingParams& params, bool async)
{
    if(async)
    {
        used_async_thread = true;  // 标记使用了异步线程
        recording_thread = std::thread([this, stream, params]() {
            doRecording(stream, params);
        });
        return ErrorCode::SUCCESS;
    }
    else
    {
        used_async_thread = false;  // 标记未使用异步线程
        return doRecording(stream, params);
    }
}

ErrorCode RecorderImpl::doRecording(const StreamInfo& stream, const RecordingParams& params)
{
    // Logger::info("开始录制流程，流URL: {}", stream.url);
    // Logger::info("输出文件: {}", params.output_file);
    updateState(RecordingState::CONNECTING);

    AVFormatContext* input_fmt_ctx = nullptr;
    AVFormatContext* output_fmt_ctx = nullptr;
    int ret;

    AVDictionary* input_opts = nullptr;
    av_dict_set(&input_opts, "user_agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/91.0.4472.124 Safari/537.36", 0);
    av_dict_set(&input_opts, "headers", "Referer: https://live.bilibili.com/\r\nOrigin: https://live.bilibili.com", 0);
    
    // Logger::info("正在打开输入流: {}", stream.url);
    ret = avformat_open_input(&input_fmt_ctx, stream.url.c_str(), nullptr, &input_opts);
    av_dict_free(&input_opts);
    
    if(ret < 0)
    {
        char error_buffer[256];
        av_strerror(ret, error_buffer, sizeof(error_buffer));
        Logger::error("打开输入流失败: {} (错误码: {})", error_buffer, ret);
        last_error = std::string("Failed to open input: ") + error_buffer;
        updateState(RecordingState::FAILED);
        return ErrorCode::FFMPEG_ERROR;
    }
    // Logger::info("成功打开输入流");

    // 获取推流信息
    // Logger::info("正在获取推流信息（这可能需要几秒）...");
    ret = avformat_find_stream_info(input_fmt_ctx, nullptr);
    if(ret < 0)
    {
        char error_buffer[AV_ERROR_MAX_STRING_SIZE];
        av_strerror(ret, error_buffer, sizeof(error_buffer));
        Logger::error("获取推流信息失败: {} (错误码: {})", error_buffer, ret);
        
        avformat_close_input(&input_fmt_ctx);
        last_error = std::string("Failed to find stream info: ") + error_buffer;
        updateState(RecordingState::FAILED);
        return ErrorCode::FFMPEG_ERROR;
    }
    // Logger::info("成功获取推流信息，发现 {} 个流", input_fmt_ctx->nb_streams);

    // 创建输出
    ret = avformat_alloc_output_context2(&output_fmt_ctx, nullptr, params.format.c_str(), params.output_file.c_str());
    if(ret < 0)
    {
        avformat_close_input(&input_fmt_ctx);
        last_error = "Failed to create output context";
        updateState(RecordingState::FAILED);
        return ErrorCode::FFMPEG_ERROR;
    }
    // Logger::info("成功创建输出");

    // 打开输出文件
    ret = avio_open(&output_fmt_ctx->pb, params.output_file.c_str(), AVIO_FLAG_WRITE);
    if(ret < 0)
    {
        avformat_free_context(output_fmt_ctx);
        avformat_close_input(&input_fmt_ctx);
        last_error = "Failed to open output file";
        updateState(RecordingState::FAILED);
        return ErrorCode::IO_ERROR;
    }
    // Logger::info("成功打开输出文件");

    // 拷贝推流
    for(uint i = 0; i < input_fmt_ctx->nb_streams; i++)
    {
        AVStream* in_stream = input_fmt_ctx->streams[i];
        AVStream* out_stream = avformat_new_stream(output_fmt_ctx, nullptr);
        if(!out_stream)
        {
            avformat_free_context(output_fmt_ctx);
            avformat_close_input(&input_fmt_ctx);
            last_error = "Failed to create output stream";
            updateState(RecordingState::FAILED);
            return ErrorCode::FFMPEG_ERROR;
        }

        // 拷贝编码参数
        ret = avcodec_parameters_copy(out_stream->codecpar, in_stream->codecpar);
        if(ret < 0)
        {
            avformat_free_context(output_fmt_ctx);
            avformat_close_input(&input_fmt_ctx);
            last_error = "Failed to copy codec parameters";
            updateState(RecordingState::FAILED);
            return ErrorCode::FFMPEG_ERROR;
        }

        out_stream->time_base = in_stream->time_base;
    }
    // Logger::info("成功拷贝推流");

    // 写入header
    ret = avformat_write_header(output_fmt_ctx, nullptr);
    if(ret < 0)
    {
        avformat_free_context(output_fmt_ctx);
        avformat_close_input(&input_fmt_ctx);
        last_error = "Failed to write header";
        updateState(RecordingState::FAILED);
        return ErrorCode::FFMPEG_ERROR;
    }
    // Logger::info("成功写入header");

    updateState(RecordingState::RECORDING);

    // 录制循环
    AVPacket packet;
    auto start_time = std::chrono::steady_clock::now();
    auto paused_duration = std::chrono::milliseconds(0);
    progress.bytes_written = 0;

    while(!stop_requested)
    {
        // Logger::info("Into while");
        if(pause_requested)
        {
            auto pause_start = std::chrono::steady_clock::now();
            while(pause_requested && !stop_requested) std::this_thread::sleep_for(std::chrono::milliseconds(100));
            auto pause_end = std::chrono::steady_clock::now();
            paused_duration += std::chrono::duration_cast<std::chrono::milliseconds>(pause_end - pause_start);
            if(stop_requested) break;
            start_time += std::chrono::duration_cast<std::chrono::steady_clock::duration>(paused_duration); // 暂停的时候也需要更新start_time
        }
        ret = av_read_frame(input_fmt_ctx, &packet);
        if(ret < 0)
        {
            if(ret == AVERROR_EOF) break;

            char error_buffer[AV_ERROR_MAX_STRING_SIZE];
            av_strerror(ret, error_buffer, sizeof(error_buffer));
            last_error = std::string("Error reading frame: ") + error_buffer;
            break;
        }
        // Logger::info("读取frame");

        // 在解引用前更新进程(packet.size在解引用后会清0)
        progress.bytes_written += packet.size;
        progress.file_size = progress.bytes_written;

        // 写入packet
        ret = av_interleaved_write_frame(output_fmt_ctx, &packet);
        av_packet_unref(&packet);

        if(ret < 0)
        {
            char error_buffer[AV_ERROR_MAX_STRING_SIZE];
            av_strerror(ret, error_buffer, sizeof(error_buffer));
            last_error = std::string("Error writing frame: ") + error_buffer;
            break;
        }

        auto now = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - start_time).count();

        progress.duration_recorded = elapsed * 1000; // 转为ms
        // Logger::info("Bytes written: {}", progress.bytes_written);
        progress.speed = static_cast<double>(progress.bytes_written) / std::max(elapsed, 1L);

        // 检查时间限制
        if(params.duration_limit > 0 && elapsed >= params.duration_limit) break;

        // 检查内存限制
        if(params.max_file_size > 0 && progress.bytes_written > params.max_file_size * 1024 * 1024) break;

        // 调出进程回调
        if(progress_callback && elapsed % params.progress_interval == 0) progress_callback(progress);
    }
    // Logger::info("out of while");

    // 写入trailer
    av_write_trailer(output_fmt_ctx);

    // 清理资源
    avio_closep(&output_fmt_ctx->pb);
    avformat_free_context(output_fmt_ctx);
    avformat_close_input(&input_fmt_ctx);

    // 判断录制是否成功完成
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - start_time).count();
    
    // - 如果用户手动请求停止，标记为COMPLETED
    // - 如果达到时间限制，标记为COMPLETED（这是正常结束）
    // - 如果达到文件大小限制，标记为COMPLETED（这也是正常结束）
    // - 只有在真正出错时才标记为FAILED
    [[maybe_unused]]bool completed_normally = stop_requested || 
                             (params.duration_limit > 0 && elapsed >= params.duration_limit) ||
                             (params.max_file_size > 0 && progress.bytes_written >= params.max_file_size * 1024 * 1024);
    
    if(progress.bytes_written > 0) {
        updateState(RecordingState::COMPLETED);
        return ErrorCode::SUCCESS;
    } else {
        updateState(RecordingState::FAILED);
        return ErrorCode::FFMPEG_ERROR;
    }
}

size_t RecorderImpl::writeCallback(char* ptr, size_t size, size_t num_mem_block, void* user_param)
{
    std::string* data = static_cast<std::string*>(user_param);
    data->append(ptr, size * num_mem_block);
    return size * num_mem_block;
}

void RecorderImpl::updateState(RecordingState new_state)
{
    state = new_state;
    if(state_callback) state_callback(new_state);
}

Quality RecorderImpl::getDefaultQuality() const
{
    return default_quality;
}


Recorder::Recorder(const std::string& user_agent) : recorder_impl(std::make_unique<RecorderImpl>(user_agent)) {}

Recorder::~Recorder() = default;

Recorder::Recorder(Recorder&&) noexcept = default;

Recorder& Recorder::operator=(Recorder&&) noexcept = default;

std::vector<StreamInfo> Recorder::getStreams(const std::string& url)
{
    return recorder_impl->getStreams(url);
}

ErrorCode Recorder::recordSync(const std::string& url, const RecordingParams& params)
{
    return recorder_impl->recordSync(url, params);
}

ErrorCode Recorder::recordAsync(const std::string& url, const RecordingParams& params)
{
    return recorder_impl->recordAsync(url, params);
}

void Recorder::stop()
{
    recorder_impl->stop();
}

void Recorder::reset()
{
    recorder_impl->reset();
}

bool Recorder::pause()
{
    return recorder_impl->pause();
}

bool Recorder::resume()
{
    return recorder_impl->resume();
}

RecordingState Recorder::getState() const
{
    return recorder_impl->getState();
}

bool Recorder::isRecording() const
{
    return recorder_impl->isRecording();
}

bool Recorder::waitForCompletion(int timeout_ms)
{
    return recorder_impl->waitForCompletion(timeout_ms);
}

void Recorder::setProgressCallback(ProgressCallback callback)
{
    return recorder_impl->setProgressCallback(callback);
}

void Recorder::setStateCallback(StateCallback callback)
{
    return recorder_impl->setStateCallback(callback);
}

void Recorder::setErrorCallback(ErrorCallback callback)
{
    return recorder_impl->setErrorCallback(callback);
}

void Recorder::setFormatCallback(FormatCallback callback)
{
    return recorder_impl->setFormatCallback(callback);
}

std::string Recorder::getLastError() const
{
    return recorder_impl->getLastError();
}

ProgressInfo Recorder::getProgress() const
{
    return recorder_impl->getProgress();
}

std::vector<Quality> Recorder::getAvailableQualities(const std::string& url)
{
    auto streams = recorder_impl->getStreams(url);
    std::vector<Quality> qualities;

    for(const auto& stream : streams)
    {
        bool found = false;
        for(const auto& q : qualities)
        {
            if(q == stream.quality)
            {
                found = true;
                break;
            }
        }
        if(!found && stream.quality != Quality::UNKNOWN) qualities.push_back(stream.quality);
    }

    return qualities;
}

void Recorder::setDefaultQuality(Quality quality)
{
    recorder_impl->setDefaultQuality(quality);
}

Quality Recorder::getDefaultQuality() const
{
    return recorder_impl->getDefaultQuality();
}

ErrorCode recordURL(const std::string& url, const std::string& output_file, int64_t duration)
{
    Recorder recorder;
    RecordingParams params;
    params.output_file = output_file;
    params.duration_limit = duration;

    return recorder.recordSync(url, params);
}

std::vector<StreamInfo> listStreams(const std::string& url)
{
    Recorder recorder;
    return recorder.getStreams(url);
}


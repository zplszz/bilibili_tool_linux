#include "Network.h"

/// @defgroup CurlHandle
/// @{
CurlHandle::CurlHandle() : handle(curl_easy_init())
{
    if(!handle) throw std::runtime_error("Failed to init CURL");
}

CurlHandle::~CurlHandle()
{
    if(handle) curl_easy_cleanup(handle);
}

CurlHandle::CurlHandle(CurlHandle&& other) noexcept : handle(other.handle) 
{
    other.handle = nullptr;
}

CurlHandle& CurlHandle::operator=(CurlHandle&& other) noexcept
{
    if(this != &other)
    {
        if(!handle)
        {
            curl_easy_cleanup(handle);
            handle = nullptr;
        }
        handle = other.handle;
        other.handle = nullptr;
    }

    return *this;
}

CURL* CurlHandle::get() const
{
    return handle;
}

CURLcode CurlHandle::perform()
{
    return curl_easy_perform(handle);
}
/// @}

/// @defgroup HttpClient
/// @{
size_t HttpClient::writeMemoryCallback(void* contents, size_t size, size_t num_mem_block, void* user_param)
{
    size_t real_size = size * num_mem_block;
    auto* mem = static_cast<MemoryStruct*>(user_param);

    char* data = static_cast<char*>(contents);
    mem->data.append(data, real_size);

    return real_size;
}

std::string HttpClient::httpGet(const std::string& url, const std::string& cookies)
{
    CurlHandle curl;
    MemoryStruct chunk;

    // 设置基本选项
    curl.setOption(CURLOPT_URL, url.c_str());
    curl.setOption(CURLOPT_USERAGENT, "Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36");

    // 如果有Cookies,设置
    if(!cookies.empty()) curl.setOption(CURLOPT_COOKIE, cookies.c_str());

    // 设置数据接收回调
    curl.setOption(CURLOPT_WRITEFUNCTION, writeMemoryCallback);
    curl.setOption(CURLOPT_WRITEDATA, &chunk);

    // 设置超时
    curl.setOption(CURLOPT_TIMEOUT, 10L);

    // 不验证SSL证书
    curl.setOption(CURLOPT_SSL_VERIFYPEER, 0L);
    curl.setOption(CURLOPT_SSL_VERIFYHOST, 0L);

    // 执行请求
    CURLcode res = curl.perform();
    if(res != CURLE_OK) throw std::runtime_error("HTTP GET Failed: " + std::string(curl_easy_strerror(res)));

    // 返回接收的数据
    return chunk.data;
}

std::string HttpClient::httpPost(const std::string& url, const std::string& post_data, const std::string& cookies)
{
    CurlHandle curl;
    MemoryStruct chunk;

    // 设置HTTP头
    curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, "Content-Type: application/x-www-form-urlencoded");
    headers = curl_slist_append(headers, "User-Agent: Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36");
    headers = curl_slist_append(headers, "Referer: https://live.bilibili.com");

    // 设置基本选项
    curl.setOption(CURLOPT_URL, url.c_str());
    curl.setOption(CURLOPT_HTTPHEADER, headers);
    curl.setOption(CURLOPT_POSTFIELDS, post_data.c_str());

    if(!cookies.empty()) curl.setOption(CURLOPT_COOKIE, cookies.c_str());

    curl.setOption(CURLOPT_WRITEFUNCTION, writeMemoryCallback);
    curl.setOption(CURLOPT_WRITEDATA, &chunk);
    curl.setOption(CURLOPT_TIMEOUT, 10L);
    curl.setOption(CURLOPT_SSL_VERIFYPEER, 0L);
    curl.setOption(CURLOPT_SSL_VERIFYHOST, 0L);
    curl.setOption(CURLOPT_FOLLOWLOCATION, 1L);

    CURLcode res = curl.perform();

    // 清理HTTP头
    curl_slist_free_all(headers);

    if(res != CURLE_OK) throw std::runtime_error("HTTP POST Failed: " + std::string(curl_easy_strerror(res)));

    return chunk.data;
}
/// @}
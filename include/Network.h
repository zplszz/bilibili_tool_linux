#pragma once

#include <iostream>
#include <string>
#include <curl/curl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>

/// @brief CURL管理类
class CurlHandle
{
private:
    CURL* handle;

public:
    /// @brief 构造函数
    CurlHandle();

    /// @brief 析构函数
    ~CurlHandle();

    /// @defgroup 禁止拷贝
    /// @{
    CurlHandle(const CurlHandle&) = delete;
    CurlHandle& operator=(const CurlHandle&) = delete;
    /// @}

    /// @brief 移动赋值函数
    /// @param other CurlHandle右值
    CurlHandle(CurlHandle&& other) noexcept;

    /// @brief 移动赋值运算符
    /// @param other CurlHandle右值
    /// @return 将另一个CurlHandle移动为当前对象
    CurlHandle& operator=(CurlHandle&& other) noexcept;

    /// @brief 获取curl handle
    /// @return curl handle
    CURL* get() const;

    /// @brief 设置curl option
    /// @tparam T 任意可行类型
    /// @param option 对应的CURLoption
    /// @param value 需要设置的值
    template<typename T>
    void setOption(CURLoption option, T value);

    /// @brief 应用设置
    /// @return 应用的错误码，0为成功，其他为失败
    CURLcode perform();
};
#include "Network.inl"

class HttpClient
{
private:
    struct MemoryStruct
    {
        std::string data;
    };

    /// @brief 用于libcurl的回调函数
    /// @param contents 收到的数据块指针
    /// @param size 每个元素的大小
    /// @param num_mem_block 元素的数量
    /// @param user_param 自定义的数据指针
    /// @return 实际处理的数据大小
    static size_t writeMemoryCallback(void* contents, size_t size, size_t num_mem_block, void* user_param);

public:
    /// @brief 创建HTTP GET请求
    /// @param url 请求的URL
    /// @param cookies 需要设置的cookies
    /// @return 收到的数据
    static std::string httpGet(const std::string& url, const std::string& cookies = "");

    /// @brief 创建HTTP POST请求
    /// @param url 请求的URL
    /// @param post_data 发送的信息
    /// @param cookies 需要设置的cookies
    /// @return 收到的数据
    static std::string httpPost(const std::string& url, const std::string& post_data, const std::string& cookies = "");

};
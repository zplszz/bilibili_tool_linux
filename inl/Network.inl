template<typename T>
inline void CurlHandle::setOption(CURLoption option, T value)
{
    curl_easy_setopt(handle, option, value);
}
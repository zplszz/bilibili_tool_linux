template<typename T>
inline T JsonUtils::get(const std::string& json_str, const std::string& key, bool from_data, T default_value)
{
    try
    {
        json j = json::parse(json_str);
        json& target = (from_data && j.contains("data")) ? j["data"] : j;

        if(target.contains(key)) return target[key].get<T>();

        return default_value;
    }
    catch(const std::exception& e)
    {
        throw std::runtime_error("JSON parse error: " + std::string(e.what()));
    }
    
}
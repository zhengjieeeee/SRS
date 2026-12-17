template<typename T>
srs_error_t SrsSourceManager::fetch_or_create(const std::string& key, std::shared_ptr<T>& source)
{
    if constexpr (std::is_same_v<T, SrsLiveSource>) {
        return fetch_or_create(key, source, _rtmp_source);
    } else {
        return srs_error_new(NOT_FOUND, "unsupported source type, key:%s", key.c_str());
    }
}

template<typename T>
std::shared_ptr<T> SrsSourceManager::fetch(const std::string& key)
{
    if constexpr (std::is_same_v<T, SrsLiveSource>) {
        return fetch(key, _rtmp_source);
    } else {
        return std::shared_ptr<T>();
    }
}

template<typename T>
srs_error_t SrsSourceManager::fetch_or_create(const std::string& key, std::shared_ptr<T>& source, std::map<std::string, std::shared_ptr<T>>& pool)
{
    srs_error_t err = SRS_SUCCESS;

    auto it = pool.find(key);
    if (it != pool.end()) {
        source = it->second;
        return err;
    }

    source = std::shared_ptr<T>(new T());
    pool[key] = source;

    return err;
}

template<typename T>
std::shared_ptr<T> SrsSourceManager::fetch(const std::string& key, std::map<std::string, std::shared_ptr<T>>& pool)
{
    auto it = pool.find(key);
    if (it == pool.end()) {
        return std::shared_ptr<T>();
    }

    return it->second;
}

// =====================================================================
//  SINGLETON PATTERN  -  Shared system configuration
// =====================================================================
//  - The constructor is PRIVATE: no other code can create an instance.
//  - Copying and assignment are DELETED: the instance cannot be duplicated.
//    (Writing "SystemConfiguration other;" or copying it does not compile.)
//  - getInstance() is the global access point and always returns the same object.
//
//  Thread safety: the web server answers each browser request on its own
//  thread. Since C++11 a function-local static is initialised exactly once,
//  even when several threads call getInstance() at the same time
//  ("magic statics"), so the double-checked locking from the lecture is not
//  needed. Reading and writing the settings is protected by a mutex.
//
//  It is also a Subject (Observer.cpp), so parts of the app can react
//  when a setting changes.
// =====================================================================
#pragma once
#include <map>
#include <mutex>
#include <random>
#include <stdexcept>
#include <string>
#include "Core.cpp"
#include "Observer.cpp"

class SystemConfiguration : public Subject {
public:
    /** The one global access point. */
    static SystemConfiguration& getInstance() {
        static SystemConfiguration instance;   // created on the first call only
        return instance;
    }

    SystemConfiguration(const SystemConfiguration&) = delete;
    SystemConfiguration& operator=(const SystemConfiguration&) = delete;

    static const std::map<std::string, std::string>& defaults() {
        static const std::map<std::string, std::string> d = {
            {"appName", "SmartHome Hub"},
            {"defaultMode", "comfort"},
            {"currentMode", "comfort"},
            {"notificationsEnabled", "true"},
            {"toastDuration", "3500"},
            {"ecoTemperature", "26"},
            {"comfortTemperature", "22"},
            {"theme", "light"},
        };
        return d;
    }

    /** Reads the saved settings (called once at start-up). */
    void load(const std::string& path) {
        std::lock_guard<std::mutex> lock(mutex_);
        path_ = path;
        data_ = defaults();
        for (const auto& kv : storage::loadMap(path)) if (data_.count(kv.first)) data_[kv.first] = kv.second;
    }

    std::string get(const std::string& key) const {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = data_.find(key);
        if (it == data_.end()) throw std::runtime_error("Unknown setting: " + key);
        return it->second;
    }
    int getInt(const std::string& key) const { return util::toInt(get(key)); }
    bool getBool(const std::string& key) const { return get(key) == "true"; }
    std::map<std::string, std::string> getAll() const { std::lock_guard<std::mutex> lock(mutex_); return data_; }

    void set(const std::string& key, const std::string& value) {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (!defaults().count(key)) throw std::runtime_error("Unknown setting: " + key);
            if (data_[key] == value) return;
            data_[key] = value;
            if (!path_.empty()) storage::saveMap(path_, data_);
        }
        notify(Event::make("config", "", "", "", key, "Setting " + key + " changed to " + value));
    }

    void reset() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            data_ = defaults();
            if (!path_.empty()) storage::saveMap(path_, data_);
        }
        notify(Event::make("config", "", "", "", "", "Settings reset to defaults"));
    }

    const std::string& instanceId() const { return instanceId_; }
    long long createdAt() const { return createdAt_; }

private:
    SystemConfiguration() : data_(defaults()), createdAt_(util::nowMs()) {   // PRIVATE constructor
        std::mt19937 rng{std::random_device{}()};
        static const char* chars = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
        instanceId_ = "CFG-";
        for (int i = 0; i < 6; ++i) instanceId_ += chars[rng() % 32];
    }

    mutable std::mutex mutex_;
    std::map<std::string, std::string> data_;
    std::string path_;
    long long createdAt_;
    std::string instanceId_;
};

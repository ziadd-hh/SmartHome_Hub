// =====================================================================
//  DECORATOR PATTERN  -  Optional device features
// =====================================================================
//  Component           : SmartDevice                (Factory.cpp)
//  Concrete components : SmartLight, SmartFan, ...  (Factory.cpp)
//  Decorator           : DeviceDecorator  (IS-A SmartDevice and HAS-A SmartDevice)
//  Concrete decorators : EnergyMonitoringDecorator, SchedulingDecorator,
//                        VoiceControlDecorator, AutoBrightnessDecorator
//
//  A decorator OWNS the device it wraps (std::unique_ptr) and DELEGATES every
//  call to it, adding its own behaviour on the way. Decorators stack:
//       SmartLight  <-  EnergyMonitoring  <-  Scheduling  <-  VoiceControl
//  Without this pattern we would need a subclass for every combination.
// =====================================================================
#pragma once
#include <chrono>
#include <ctime>
#include <functional>
#include <memory>
#include <regex>
#include <stdexcept>
#include <string>
#include <vector>
#include "Core.cpp"
#include "Factory.cpp"

class DeviceDecorator : public SmartDevice {
public:
    explicit DeviceDecorator(std::unique_ptr<SmartDevice> inner)
        : SmartDevice(inner->id(), inner->name(), inner->room(), false), inner_(std::move(inner)) {}

    /** Unique key of the feature ("energy", "scheduling", ...). */
    virtual std::string featureKey() const = 0;

    /** Hands back the wrapped device (used to remove features). */
    std::unique_ptr<SmartDevice> releaseInner() { return std::move(inner_); }

    // ---------- delegation to the wrapped device ----------
    std::string id() const override { return inner_->id(); }
    std::string name() const override { return inner_->name(); }
    std::string room() const override { return inner_->room(); }
    std::string type() const override { return inner_->type(); }
    std::string label() const override { return inner_->label(); }
    std::string icon() const override { return inner_->icon(); }
    bool isOn() const override { return inner_->isOn(); }
    std::string statusLabel() const override { return inner_->statusLabel(); }
    bool supportsLocking() const override { return inner_->supportsLocking(); }
    double powerDraw() const override { return inner_->powerDraw(); }

    bool turnOn() override { return inner_->turnOn(); }
    bool turnOff() override { return inner_->turnOff(); }
    bool lock() override { return inner_->lock(); }
    bool unlock() override { return inner_->unlock(); }

    const std::vector<SettingDef>& controls() const override { return inner_->controls(); }
    bool hasSetting(const std::string& k) const override { return inner_->hasSetting(k); }
    std::string getSetting(const std::string& k) const override { return inner_->getSetting(k); }
    bool setSetting(const std::string& k, const std::string& v) override { return inner_->setSetting(k, v); }
    bool updateInfo(const std::string& n, const std::string& r) override { return inner_->updateInfo(n, r); }

    // Observer: observers always live on the real (innermost) device
    void attach(Observer* o) override { inner_->attach(o); }
    void detach(Observer* o) override { inner_->detach(o); }
    bool hasObserver(Observer* o) const override { return inner_->hasObserver(o); }
    void notify(const Event& e) override { inner_->notify(e); }

    // Strategy: keep passing the OUTERMOST object, so every feature takes part
    std::vector<std::string> accept(AutomationStrategy& s, SmartDevice& target) override {
        return inner_->accept(s, target);
    }

    // ---------- the chain of features ----------
    std::vector<Extra> extras() const override {
        std::vector<Extra> all = inner_->extras();
        for (const Extra& e : ownExtras()) all.push_back(e);
        return all;
    }
    std::vector<std::string> featureKeys() const override {
        std::vector<std::string> keys = inner_->featureKeys();
        keys.push_back(featureKey());
        return keys;
    }
    SmartDevice* findFeature(const std::string& key) override {
        return featureKey() == key ? this : inner_->findFeature(key);
    }
    void tick(SmartDevice& outer) override {
        onTick(outer);
        inner_->tick(outer);
    }
    std::vector<std::pair<std::string, std::string>> featureData() const override {
        auto data = inner_->featureData();
        data.push_back({featureKey(), serialize()});
        return data;
    }

    // ---------- hooks for the concrete decorators ----------
    virtual std::vector<Extra> ownExtras() const { return {}; }
    virtual void onTick(SmartDevice& outer) { (void)outer; }
    virtual std::string serialize() const { return ""; }
    virtual void restore(const std::string& data) { (void)data; }

protected:
    std::unique_ptr<SmartDevice> inner_;
};

// ---------------------------------------------------------------------  Energy Monitor

/** Measures energy use. Simulated clock: 1 real second = 1 simulated minute. */
class EnergyMonitoringDecorator : public DeviceDecorator {
    using Clock = std::chrono::steady_clock;
public:
    static constexpr double SIM_MINUTES_PER_SECOND = 1.0;

    explicit EnergyMonitoringDecorator(std::unique_ptr<SmartDevice> inner)
        : DeviceDecorator(std::move(inner)), last_(Clock::now()), running_(isOn()) {}

    std::string featureKey() const override { return "energy"; }

    // extra behaviour around the normal operations
    bool turnOn() override { accumulate(); bool r = DeviceDecorator::turnOn(); running_ = isOn(); return r; }
    bool turnOff() override { accumulate(); bool r = DeviceDecorator::turnOff(); running_ = isOn(); return r; }
    bool lock() override { accumulate(); bool r = DeviceDecorator::lock(); running_ = isOn(); return r; }
    bool unlock() override { accumulate(); bool r = DeviceDecorator::unlock(); running_ = isOn(); return r; }
    bool setSetting(const std::string& k, const std::string& v) override {
        accumulate();                              // count the time spent at the old power draw
        return DeviceDecorator::setSetting(k, v);
    }

    double energyKwh() const { accumulate(); return energyWh_ / 1000.0; }
    void reset() { accumulate(); energyWh_ = 0; }

    std::vector<Extra> ownExtras() const override {
        return {{"bolt", util::fixed(energyKwh(), 3) + " kWh · " + util::fixed(powerDraw(), 1) + " W"}};
    }
    std::string serialize() const override { accumulate(); return util::fixed(energyWh_, 4); }
    void restore(const std::string& data) override {
        try { energyWh_ = std::stod(data); } catch (...) { energyWh_ = 0; }
    }

private:
    void accumulate() const {
        auto now = Clock::now();
        if (running_) {
            double seconds = std::chrono::duration<double>(now - last_).count();
            energyWh_ += powerDraw() * (seconds * SIM_MINUTES_PER_SECOND / 60.0);
        }
        last_ = now;
        running_ = isOn();
    }

    mutable double energyWh_ = 0;
    mutable Clock::time_point last_;
    mutable bool running_;
};

// ---------------------------------------------------------------------  Schedules

/** Turns the device on/off at set times (daily, or once after N seconds). */
class SchedulingDecorator : public DeviceDecorator {
public:
    struct Entry {
        std::string id, action, time;   // time "HH:MM" for daily entries
        long long dueAt = 0;            // ms timestamp for one-time entries
    };

    explicit SchedulingDecorator(std::unique_ptr<SmartDevice> inner)
        : DeviceDecorator(std::move(inner)), lastCheck_(util::nowMs()) {}

    std::string featureKey() const override { return "scheduling"; }

    void addDaily(const std::string& action, const std::string& time) {
        if (!std::regex_match(time, std::regex("^([01]?\\d|2[0-3]):[0-5]\\d$")))
            throw std::runtime_error("Time must look like HH:MM");
        entries_.push_back({nextId(), checkAction(action), time, 0});
    }
    void addIn(const std::string& action, int seconds) {
        entries_.push_back({nextId(), checkAction(action), "", util::nowMs() + seconds * 1000LL});
    }
    void remove(const std::string& entryId) {
        entries_.erase(std::remove_if(entries_.begin(), entries_.end(),
                                      [&](const Entry& e) { return e.id == entryId; }), entries_.end());
    }
    const std::vector<Entry>& entries() const { return entries_; }

    void onTick(SmartDevice& outer) override {
        long long now = util::nowMs();
        std::vector<Entry> due;
        for (const Entry& e : entries_) {
            if (e.dueAt > 0) { if (now >= e.dueAt) due.push_back(e); }
            else {
                long long at = todayAt(e.time, now);
                if (lastCheck_ < at && now >= at) due.push_back(e);   // the time was crossed since the last check
            }
        }
        lastCheck_ = now;
        for (const Entry& e : due) {
            if (e.dueAt > 0) remove(e.id);
            // use `outer` (the outermost decorator) so features above this one also see the action
            if (e.action == "on") outer.turnOn(); else outer.turnOff();
        }
    }

    std::vector<Extra> ownExtras() const override {
        return {{"clock", std::to_string(entries_.size()) + (entries_.size() == 1 ? " schedule" : " schedules")}};
    }
    std::string serialize() const override {
        std::vector<std::string> parts;
        for (const Entry& e : entries_) if (e.dueAt == 0) parts.push_back(e.action + "@" + e.time);
        return util::join(parts, ",");
    }
    void restore(const std::string& data) override {
        if (data.empty()) return;
        for (const std::string& part : util::split(data, ',')) {
            auto at = part.find('@');
            if (at == std::string::npos) continue;
            try { addDaily(part.substr(0, at), part.substr(at + 1)); } catch (...) {}
        }
    }

private:
    static std::string nextId() { static int n = 0; return "s" + std::to_string(++n); }
    static std::string checkAction(const std::string& a) {
        if (a != "on" && a != "off") throw std::runtime_error("Action must be on or off");
        return a;
    }
    static long long todayAt(const std::string& hhmm, long long nowMs) {
        std::time_t t = (std::time_t)(nowMs / 1000);
        std::tm local{};
        localtime_s(&local, &t);
        size_t colon = hhmm.find(':');
        local.tm_hour = util::toInt(hhmm.substr(0, colon));
        local.tm_min = util::toInt(hhmm.substr(colon + 1));
        local.tm_sec = 0;
        return (long long)std::mktime(&local) * 1000LL;
    }

    std::vector<Entry> entries_;
    long long lastCheck_;
};

// ---------------------------------------------------------------------  Voice Control

/** Simulated voice assistant that understands a few English phrases. */
class VoiceControlDecorator : public DeviceDecorator {
public:
    struct Reply { bool ok; std::string message; };

    explicit VoiceControlDecorator(std::unique_ptr<SmartDevice> inner) : DeviceDecorator(std::move(inner)) {}

    std::string featureKey() const override { return "voice"; }

    /** `outer` is the outermost device, so every feature takes part. */
    Reply voiceCommand(const std::string& text, SmartDevice& outer) {
        const std::string t = util::lower(util::trim(text));
        std::smatch m;
        const bool hasNumber = std::regex_search(t, m, std::regex("(\\d+)"));
        const std::string number = hasNumber ? m[1].str() : "";
        auto says = [&](const char* pattern) { return std::regex_search(t, std::regex(pattern)); };
        try {
            if (says("\\bunlock")) { outer.unlock(); return {true, "Unlocked."}; }
            if (says("\\block")) { outer.lock(); return {true, "Locked."}; }
            if (hasNumber && says("brightness|dim")) { outer.setSetting("brightness", number); return {true, "Brightness set to " + number + "%."}; }
            if (hasNumber && says("speed")) { outer.setSetting("speed", number); return {true, "Speed set to " + number + "."}; }
            if (hasNumber && says("temperature|degrees")) { outer.setSetting("temperature", number); return {true, "Temperature set to " + number + "°C."}; }
            if (says("turn off|switch off|\\boff\\b")) { outer.turnOff(); return {true, "Turned off."}; }
            if (says("turn on|switch on|\\bon\\b")) { outer.turnOn(); return {true, "Turned on."}; }
        } catch (const std::exception& e) {
            return {false, e.what()};
        }
        return {false, "Sorry, I did not understand \"" + text + "\"."};
    }

    std::vector<Extra> ownExtras() const override { return {{"mic", "Voice ready"}}; }
};

// ---------------------------------------------------------------------  Auto Brightness

/** Sets the brightness from the simulated room light level (lights only). */
class AutoBrightnessDecorator : public DeviceDecorator {
public:
    explicit AutoBrightnessDecorator(std::unique_ptr<SmartDevice> inner) : DeviceDecorator(std::move(inner)) {}

    std::string featureKey() const override { return "autobrightness"; }

    int ambient() const { return ambient_; }
    void setAmbient(int level) {
        ambient_ = std::max(0, std::min(100, level));
        adjust();
    }

    /** The darker the room, the brighter the lamp. */
    void adjust() {
        if (isOn()) DeviceDecorator::setSetting("brightness", std::to_string(std::max(10, 100 - ambient_)));
    }

    bool turnOn() override {
        bool r = DeviceDecorator::turnOn();
        adjust();
        return r;
    }

    std::vector<Extra> ownExtras() const override { return {{"sunDim", "Auto · room light " + std::to_string(ambient_) + "%"}}; }
    std::string serialize() const override { return std::to_string(ambient_); }
    void restore(const std::string& data) override { ambient_ = util::toInt(data, 30); }

private:
    int ambient_ = 30;
};

// ---------------------------------------------------------------------  Catalog

/**
 * The list of available features. It wraps a device with the right decorator
 * from a key, so the API and the loader need no switch statement.
 */
class FeatureCatalog {
public:
    struct Info {
        std::string key, label, icon, description;
        std::function<bool(SmartDevice&)> supports;
        std::function<std::unique_ptr<SmartDevice>(std::unique_ptr<SmartDevice>)> wrap;
    };

    void add(Info info) { entries_.push_back(std::move(info)); }
    const std::vector<Info>& all() const { return entries_; }

    const Info& get(const std::string& key) const {
        for (const Info& e : entries_) if (e.key == key) return e;
        throw std::runtime_error("Unknown feature \"" + key + "\"");
    }

    bool canAdd(SmartDevice& device, const std::string& key) const {
        const Info& e = get(key);
        return e.supports(device) && !device.hasFeature(key);
    }

    /** Throws if the feature cannot be added to this device. */
    void check(SmartDevice& device, const std::string& key) const {
        const Info& e = get(key);
        if (!e.supports(device)) throw std::runtime_error(e.label + " is not available for a " + device.label());
        if (device.hasFeature(key)) throw std::runtime_error(e.label + " is already installed");
    }

    /** Wraps the device with the decorator for `key`. */
    std::unique_ptr<SmartDevice> decorate(std::unique_ptr<SmartDevice> device, const std::string& key) const {
        check(*device, key);
        return get(key).wrap(std::move(device));
    }

    /** Removes every decorator and returns the original device. */
    static std::unique_ptr<SmartDevice> removeAll(std::unique_ptr<SmartDevice> device) {
        while (auto* d = dynamic_cast<DeviceDecorator*>(device.get())) device = d->releaseInner();
        return device;
    }

    /** Re-applies saved features (innermost first) after loading a device. */
    std::unique_ptr<SmartDevice> rebuild(std::unique_ptr<SmartDevice> device,
                                         const std::vector<std::pair<std::string, std::string>>& saved) const {
        for (const auto& s : saved) {
            try {
                check(*device, s.first);
                device = get(s.first).wrap(std::move(device));
                static_cast<DeviceDecorator*>(device.get())->restore(s.second);
            } catch (...) { /* skip a feature that cannot be restored */ }
        }
        return device;
    }

    static FeatureCatalog withDefaults() {
        FeatureCatalog c;
        c.add({"energy", "Energy Monitor", "bolt", "See how much energy the device uses.",
               [](SmartDevice&) { return true; },
               [](std::unique_ptr<SmartDevice> d) -> std::unique_ptr<SmartDevice> { return std::make_unique<EnergyMonitoringDecorator>(std::move(d)); }});
        c.add({"scheduling", "Schedules", "clock", "Turn on or off automatically at set times.",
               [](SmartDevice&) { return true; },
               [](std::unique_ptr<SmartDevice> d) -> std::unique_ptr<SmartDevice> { return std::make_unique<SchedulingDecorator>(std::move(d)); }});
        c.add({"voice", "Voice Control", "mic", "Control it by saying things like \"turn on\".",
               [](SmartDevice&) { return true; },
               [](std::unique_ptr<SmartDevice> d) -> std::unique_ptr<SmartDevice> { return std::make_unique<VoiceControlDecorator>(std::move(d)); }});
        c.add({"autobrightness", "Auto Brightness", "sunDim", "Brightness follows the light in the room.",
               [](SmartDevice& d) { return d.hasSetting("brightness"); },
               [](std::unique_ptr<SmartDevice> d) -> std::unique_ptr<SmartDevice> { return std::make_unique<AutoBrightnessDecorator>(std::move(d)); }});
        return c;
    }

private:
    std::vector<Info> entries_;
};

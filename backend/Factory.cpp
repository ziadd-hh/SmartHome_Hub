// =====================================================================
//  FACTORY METHOD PATTERN  -  Smart device creation
// =====================================================================
//  Product           : SmartDevice
//  Concrete products : SmartLight, AirConditioner, SmartFan, SmartDoorLock
//  Creator           : DeviceCreator  (declares the factory method createDevice())
//  Concrete creators : LightCreator, AirConditionerCreator, FanCreator, DoorLockCreator
//
//  createDevice() is the FACTORY METHOD: pure virtual in DeviceCreator and
//  overridden by each concrete creator, which decides the product class.
//  Clients call create() (a template method around the factory method) and
//  only ever receive a std::unique_ptr<SmartDevice>; they never write
//  "new SmartLight".
//
//  SmartDevice is also used by the other patterns:
//    Observer -> it is a Subject      Decorator -> it is the Component
//    Command  -> it is the Receiver   Strategy  -> it accepts a strategy
// =====================================================================
#pragma once
#include <map>
#include <memory>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>
#include "Core.cpp"
#include "Observer.cpp"

class AutomationStrategy;   // defined in Strategy.cpp (double dispatch, see accept())

/** Describes one adjustable setting of a device (slider or list). */
struct SettingDef {
    std::string key, label, kind, unit;   // kind: "range" or "select"
    int min = 0, max = 0, step = 1, bigStep = 1;
    std::vector<std::string> options;
    std::string defaultValue;
};

/** An extra line of information that a feature (decorator) adds to a device. */
struct Extra { std::string icon, text; };

// =====================================================================  PRODUCT

class SmartDevice : public Subject {
public:
    SmartDevice(const std::string& id, const std::string& name, const std::string& room, bool isOn)
        : id_(id.empty() ? generateId() : id), name_(name.empty() ? "Unnamed device" : name),
          room_(room.empty() ? "Living Room" : room), isOn_(isOn) {}
    virtual ~SmartDevice() = default;

    static std::string generateId() {
        static std::mt19937 rng{std::random_device{}()};
        static const char* hex = "0123456789abcdef";
        std::string id = "dev-";
        for (int i = 0; i < 10; ++i) id += hex[rng() % 16];
        return id;
    }

    // ---------- identity ----------
    virtual std::string id() const { return id_; }
    virtual std::string name() const { return name_; }
    virtual std::string room() const { return room_; }
    virtual std::string type() const = 0;
    virtual std::string label() const = 0;
    virtual std::string icon() const = 0;

    // ---------- state ----------
    virtual bool isOn() const { return isOn_; }
    virtual std::string statusLabel() const { return isOn() ? "ON" : "OFF"; }
    virtual bool supportsLocking() const { return false; }
    virtual double powerDraw() const { return 0; }        // watts

    virtual bool turnOn() { return setPower(true); }
    virtual bool turnOff() { return setPower(false); }
    virtual bool lock() { throw std::runtime_error(label() + " cannot be locked"); }
    virtual bool unlock() { throw std::runtime_error(label() + " cannot be unlocked"); }

    // ---------- settings ----------
    virtual const std::vector<SettingDef>& controls() const {
        static const std::vector<SettingDef> none;
        return none;
    }
    virtual bool hasSetting(const std::string& key) const { return settings_.count(key) > 0; }
    virtual std::string getSetting(const std::string& key) const {
        auto it = settings_.find(key);
        return it == settings_.end() ? "" : it->second;
    }
    virtual bool setSetting(const std::string& key, const std::string& value) {
        const SettingDef* def = findDef(key);
        if (!def) throw std::runtime_error(label() + " has no setting \"" + key + "\"");
        std::string v = sanitize(*def, value);
        if (settings_[key] == v) return false;
        settings_[key] = v;
        emit(key, name_ + ": " + def->label + " set to " + v + def->unit);
        return true;
    }
    virtual bool updateInfo(const std::string& name, const std::string& room) {
        std::string n = util::trim(name), r = util::trim(room);
        bool changed = false;
        if (!n.empty() && n != name_) { name_ = n; changed = true; }
        if (!r.empty() && r != room_) { room_ = r; changed = true; }
        if (changed) emit("info", name_ + " updated (" + room_ + ")");
        return changed;
    }

    // ---------- Strategy: double dispatch (bodies in Strategy.cpp) ----------
    /** `target` is the outermost object (a decorator when the device has features). */
    virtual std::vector<std::string> accept(AutomationStrategy& strategy, SmartDevice& target) = 0;

    // ---------- Decorator support: a plain device has no features ----------
    virtual std::vector<Extra> extras() const { return {}; }
    virtual std::vector<std::string> featureKeys() const { return {}; }
    virtual SmartDevice* findFeature(const std::string&) { return nullptr; }
    bool hasFeature(const std::string& key) { return findFeature(key) != nullptr; }
    virtual void tick(SmartDevice& outer) { (void)outer; }
    virtual std::vector<std::pair<std::string, std::string>> featureData() const { return {}; }

protected:
    /** Called by concrete constructors (controls() is virtual, so not from this constructor). */
    void initSettings(const std::map<std::string, std::string>& given) {
        for (const SettingDef& def : controls()) settings_[def.key] = def.defaultValue;
        for (const auto& kv : given) {
            const SettingDef* def = findDef(kv.first);
            if (!def) continue;
            try { settings_[kv.first] = sanitize(*def, kv.second); } catch (...) { /* keep the default */ }
        }
    }

    const SettingDef* findDef(const std::string& key) const {
        for (const SettingDef& def : controls()) if (def.key == key) return &def;
        return nullptr;
    }

    std::string sanitize(const SettingDef& def, const std::string& value) const {
        if (def.kind == "range") {
            if (!util::isNumber(value)) throw std::runtime_error("Invalid value for " + def.label);
            int n = std::max(def.min, std::min(def.max, util::toInt(value)));
            return std::to_string(n);
        }
        if (std::find(def.options.begin(), def.options.end(), value) == def.options.end())
            throw std::runtime_error("Invalid option \"" + value + "\" for " + def.label);
        return value;
    }

    bool setPower(bool on) {
        if (isOn_ == on) return false;
        isOn_ = on;
        emit("power", powerMessage(on));
        return true;
    }

    virtual std::string powerMessage(bool on) const {
        return name_ + " (" + room_ + ") turned " + (on ? "ON" : "OFF");
    }

    /** Observer: tell every registered observer that this device changed. */
    void emit(const std::string& property, const std::string& message) {
        notify(Event::make("state", id_, name_, room_, property, message));
    }

    std::string id_, name_, room_;
    bool isOn_;
    std::map<std::string, std::string> settings_;
};

// =====================================================================  CONCRETE PRODUCTS

class SmartLight : public SmartDevice {
public:
    SmartLight(const std::string& id, const std::string& name, const std::string& room, bool on,
               const std::map<std::string, std::string>& settings)
        : SmartDevice(id, name, room, on) { initSettings(settings); }

    static const std::vector<SettingDef>& schema() {
        static const std::vector<SettingDef> s = {
            {"brightness", "Brightness", "range", "%", 1, 100, 1, 10, {}, "80"},
            {"color", "Color", "select", "", 0, 0, 1, 1, {"warm white", "cool white", "red", "green", "blue", "purple"}, "warm white"},
        };
        return s;
    }

    std::string type() const override { return "light"; }
    std::string label() const override { return "Smart Light"; }
    std::string icon() const override { return "light"; }
    const std::vector<SettingDef>& controls() const override { return schema(); }
    double powerDraw() const override { return isOn_ ? 12.0 * util::toInt(settings_.at("brightness")) / 100.0 : 0; }
    std::vector<std::string> accept(AutomationStrategy& s, SmartDevice& target) override;
};

class AirConditioner : public SmartDevice {
public:
    AirConditioner(const std::string& id, const std::string& name, const std::string& room, bool on,
                   const std::map<std::string, std::string>& settings)
        : SmartDevice(id, name, room, on) { initSettings(settings); }

    static const std::vector<SettingDef>& schema() {
        static const std::vector<SettingDef> s = {
            {"temperature", "Temperature", "range", "°C", 16, 30, 1, 1, {}, "24"},
            {"mode", "Mode", "select", "", 0, 0, 1, 1, {"cooling", "heating", "fan"}, "cooling"},
        };
        return s;
    }

    std::string type() const override { return "ac"; }
    std::string label() const override { return "Air Conditioner"; }
    std::string icon() const override { return "ac"; }
    const std::vector<SettingDef>& controls() const override { return schema(); }
    double powerDraw() const override {
        if (!isOn_) return 0;
        return settings_.at("mode") == "fan" ? 150 : 1200;
    }
    std::vector<std::string> accept(AutomationStrategy& s, SmartDevice& target) override;
};

class SmartFan : public SmartDevice {
public:
    SmartFan(const std::string& id, const std::string& name, const std::string& room, bool on,
             const std::map<std::string, std::string>& settings)
        : SmartDevice(id, name, room, on) { initSettings(settings); }

    static const std::vector<SettingDef>& schema() {
        static const std::vector<SettingDef> s = {
            {"speed", "Speed", "range", "", 1, 5, 1, 1, {}, "2"},
        };
        return s;
    }

    std::string type() const override { return "fan"; }
    std::string label() const override { return "Smart Fan"; }
    std::string icon() const override { return "fan"; }
    const std::vector<SettingDef>& controls() const override { return schema(); }
    double powerDraw() const override { return isOn_ ? 15.0 + 10.0 * util::toInt(settings_.at("speed")) : 0; }
    std::vector<std::string> accept(AutomationStrategy& s, SmartDevice& target) override;
};

/** For a door lock, "ON" means LOCKED. */
class SmartDoorLock : public SmartDevice {
public:
    SmartDoorLock(const std::string& id, const std::string& name, const std::string& room, bool on,
                  const std::map<std::string, std::string>& settings)
        : SmartDevice(id, name, room, on) { initSettings(settings); }

    static const std::vector<SettingDef>& schema() {
        static const std::vector<SettingDef> none;
        return none;
    }

    std::string type() const override { return "lock"; }
    std::string label() const override { return "Smart Door Lock"; }
    std::string icon() const override { return "lock"; }
    std::string statusLabel() const override { return isOn() ? "LOCKED" : "UNLOCKED"; }
    bool supportsLocking() const override { return true; }
    double powerDraw() const override { return 2; }
    bool lock() override { return setPower(true); }
    bool unlock() override { return setPower(false); }
    std::vector<std::string> accept(AutomationStrategy& s, SmartDevice& target) override;

protected:
    std::string powerMessage(bool on) const override {
        return name_ + " (" + room_ + ") " + (on ? "locked" : "unlocked");
    }
};

// =====================================================================  CREATOR

/** Everything needed to build a device. */
struct DeviceConfig {
    std::string id, name, room;
    bool isOn = false;
    std::map<std::string, std::string> settings;
};

class DeviceCreator {
public:
    virtual ~DeviceCreator() = default;

    // information about the product this creator makes (shown in "Add device")
    virtual std::string type() const = 0;
    virtual std::string label() const = 0;
    virtual std::string icon() const = 0;
    virtual std::string description() const = 0;
    virtual const std::vector<SettingDef>& schema() const = 0;

    /** Template method: the shared steps around the factory method. */
    std::unique_ptr<SmartDevice> create(DeviceConfig config) {
        config.name = util::trim(config.name);
        config.room = util::trim(config.room);
        if (config.name.empty()) config.name = label() + " " + std::to_string(createdCount_ + 1);
        if (config.room.empty()) config.room = "Living Room";
        std::unique_ptr<SmartDevice> device = createDevice(config);   // <- the factory method
        ++createdCount_;
        return device;
    }

    int createdCount() const { return createdCount_; }

protected:
    /** THE FACTORY METHOD: each concrete creator decides which product to build. */
    virtual std::unique_ptr<SmartDevice> createDevice(const DeviceConfig& config) const = 0;

private:
    int createdCount_ = 0;
};

// =====================================================================  CONCRETE CREATORS

class LightCreator : public DeviceCreator {
public:
    std::string type() const override { return "light"; }
    std::string label() const override { return "Smart Light"; }
    std::string icon() const override { return "light"; }
    std::string description() const override { return "Dimmable light with colors"; }
    const std::vector<SettingDef>& schema() const override { return SmartLight::schema(); }
protected:
    std::unique_ptr<SmartDevice> createDevice(const DeviceConfig& c) const override {
        return std::make_unique<SmartLight>(c.id, c.name, c.room, c.isOn, c.settings);
    }
};

class AirConditionerCreator : public DeviceCreator {
public:
    std::string type() const override { return "ac"; }
    std::string label() const override { return "Air Conditioner"; }
    std::string icon() const override { return "ac"; }
    std::string description() const override { return "Cooling, heating and fan modes"; }
    const std::vector<SettingDef>& schema() const override { return AirConditioner::schema(); }
protected:
    std::unique_ptr<SmartDevice> createDevice(const DeviceConfig& c) const override {
        return std::make_unique<AirConditioner>(c.id, c.name, c.room, c.isOn, c.settings);
    }
};

class FanCreator : public DeviceCreator {
public:
    std::string type() const override { return "fan"; }
    std::string label() const override { return "Smart Fan"; }
    std::string icon() const override { return "fan"; }
    std::string description() const override { return "Five speed levels"; }
    const std::vector<SettingDef>& schema() const override { return SmartFan::schema(); }
protected:
    std::unique_ptr<SmartDevice> createDevice(const DeviceConfig& c) const override {
        return std::make_unique<SmartFan>(c.id, c.name, c.room, c.isOn, c.settings);
    }
};

class DoorLockCreator : public DeviceCreator {
public:
    std::string type() const override { return "lock"; }
    std::string label() const override { return "Smart Door Lock"; }
    std::string icon() const override { return "lock"; }
    std::string description() const override { return "Lock and unlock remotely"; }
    const std::vector<SettingDef>& schema() const override { return SmartDoorLock::schema(); }
protected:
    std::unique_ptr<SmartDevice> createDevice(const DeviceConfig& c) const override {
        return std::make_unique<SmartDoorLock>(c.id, c.name, c.room, c.isOn, c.settings);
    }
};

/**
 * Holds one concrete creator per device type so the app can find the right
 * creator from a type name ("light", "fan", ...). A new device type needs a
 * new product + creator and one add() call; no existing class changes.
 */
class DeviceCreatorRegistry {
public:
    void add(std::unique_ptr<DeviceCreator> creator) { creators_.push_back(std::move(creator)); }

    DeviceCreator& get(const std::string& type) const {
        for (const auto& c : creators_) if (c->type() == type) return *c;
        throw std::runtime_error("Unknown device type \"" + type + "\"");
    }

    const std::vector<std::unique_ptr<DeviceCreator>>& all() const { return creators_; }

    static DeviceCreatorRegistry withDefaults() {
        DeviceCreatorRegistry r;
        r.add(std::make_unique<LightCreator>());
        r.add(std::make_unique<AirConditionerCreator>());
        r.add(std::make_unique<FanCreator>());
        r.add(std::make_unique<DoorLockCreator>());
        return r;
    }

private:
    std::vector<std::unique_ptr<DeviceCreator>> creators_;
};

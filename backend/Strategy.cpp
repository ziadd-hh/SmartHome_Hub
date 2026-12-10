// =====================================================================
//  STRATEGY PATTERN  -  Smart automation modes
// =====================================================================
//  Strategy            : AutomationStrategy (abstract)
//  Concrete strategies : EcoStrategy, ComfortStrategy, AwayStrategy
//  Context             : SmartHomeController (holds the selected strategy)
//
//  The controller never checks which mode is selected; it only calls
//  execute() on whatever strategy it holds. A new mode = a new class.
//
//  Each device calls back the hook for its own kind (double dispatch):
//      device.accept(strategy)  ->  strategy.applyToLight(device)
//  so the strategies contain no "if (type == ...)" chains either.
// =====================================================================
#pragma once
#include <functional>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>
#include "Factory.cpp"
#include "Singleton.cpp"

class AutomationStrategy {
public:
    virtual ~AutomationStrategy() = default;

    virtual std::string key() const = 0;
    virtual std::string name() const = 0;
    virtual std::string icon() const = 0;
    virtual std::string description() const = 0;

    /** Applies the strategy to every device and returns what changed. */
    std::vector<std::string> execute(const std::vector<SmartDevice*>& devices) {
        std::vector<std::string> actions;
        for (SmartDevice* device : devices) {
            try {
                for (const std::string& a : device->accept(*this, *device)) actions.push_back(a);
            } catch (const std::exception& e) {
                actions.push_back(device->name() + ": " + e.what());
            }
        }
        return actions;
    }

    // Hooks: a concrete strategy overrides the ones it cares about.
    virtual std::vector<std::string> applyToLight(SmartDevice&) { return {}; }
    virtual std::vector<std::string> applyToAirConditioner(SmartDevice&) { return {}; }
    virtual std::vector<std::string> applyToFan(SmartDevice&) { return {}; }
    virtual std::vector<std::string> applyToDoorLock(SmartDevice&) { return {}; }

protected:
    // helpers shared by the strategies; each returns a description or nothing
    static void power(std::vector<std::string>& out, SmartDevice& d, bool on) {
        if (on ? d.turnOn() : d.turnOff()) out.push_back(d.name() + ": turned " + (on ? "ON" : "OFF"));
    }
    static void set(std::vector<std::string>& out, SmartDevice& d, const std::string& key, const std::string& value) {
        if (d.setSetting(key, value)) out.push_back(d.name() + ": " + key + " → " + value);
    }
    static void lockDoor(std::vector<std::string>& out, SmartDevice& d) {
        if (d.lock()) out.push_back(d.name() + ": locked");
    }
};

// ---------------------------------------------------------------------  double dispatch
// Each concrete device calls the strategy hook for its own kind.
inline std::vector<std::string> SmartLight::accept(AutomationStrategy& s, SmartDevice& target) { return s.applyToLight(target); }
inline std::vector<std::string> AirConditioner::accept(AutomationStrategy& s, SmartDevice& target) { return s.applyToAirConditioner(target); }
inline std::vector<std::string> SmartFan::accept(AutomationStrategy& s, SmartDevice& target) { return s.applyToFan(target); }
inline std::vector<std::string> SmartDoorLock::accept(AutomationStrategy& s, SmartDevice& target) { return s.applyToDoorLock(target); }

// ---------------------------------------------------------------------  concrete strategies

/** Saves energy: dims lights, switches fans off, energy-saving AC temperature, locks doors. */
class EcoStrategy : public AutomationStrategy {
public:
    std::string key() const override { return "eco"; }
    std::string name() const override { return "Eco"; }
    std::string icon() const override { return "leaf"; }
    std::string description() const override { return "Dims the lights, switches fans off and sets the AC to save energy."; }

    std::vector<std::string> applyToLight(SmartDevice& light) override {
        std::vector<std::string> out;
        if (light.isOn()) set(out, light, "brightness", "30");
        return out;
    }
    std::vector<std::string> applyToAirConditioner(SmartDevice& ac) override {
        std::vector<std::string> out;
        set(out, ac, "mode", "cooling");
        set(out, ac, "temperature", SystemConfiguration::getInstance().get("ecoTemperature"));
        return out;
    }
    std::vector<std::string> applyToFan(SmartDevice& fan) override {
        std::vector<std::string> out;
        power(out, fan, false);
        return out;
    }
    std::vector<std::string> applyToDoorLock(SmartDevice& lock) override {
        std::vector<std::string> out;
        lockDoor(out, lock);
        return out;
    }
};

/** Comfort: warm bright light, AC on at the comfort temperature, gentle fan. */
class ComfortStrategy : public AutomationStrategy {
public:
    std::string key() const override { return "comfort"; }
    std::string name() const override { return "Comfort"; }
    std::string icon() const override { return "sofa"; }
    std::string description() const override { return "Warm light, a cool room and a gentle breeze."; }

    std::vector<std::string> applyToLight(SmartDevice& light) override {
        std::vector<std::string> out;
        if (!light.isOn()) return out;
        set(out, light, "brightness", "80");
        set(out, light, "color", "warm white");
        return out;
    }
    std::vector<std::string> applyToAirConditioner(SmartDevice& ac) override {
        std::vector<std::string> out;
        power(out, ac, true);
        set(out, ac, "mode", "cooling");
        set(out, ac, "temperature", SystemConfiguration::getInstance().get("comfortTemperature"));
        return out;
    }
    std::vector<std::string> applyToFan(SmartDevice& fan) override {
        std::vector<std::string> out;
        power(out, fan, true);
        set(out, fan, "speed", "2");
        return out;
    }
};

/** Away: everything off and every door locked (security stays on). */
class AwayStrategy : public AutomationStrategy {
public:
    std::string key() const override { return "away"; }
    std::string name() const override { return "Away"; }
    std::string icon() const override { return "away"; }
    std::string description() const override { return "Everything off and every door locked while you are out."; }

    std::vector<std::string> applyToLight(SmartDevice& d) override { std::vector<std::string> o; power(o, d, false); return o; }
    std::vector<std::string> applyToAirConditioner(SmartDevice& d) override { std::vector<std::string> o; power(o, d, false); return o; }
    std::vector<std::string> applyToFan(SmartDevice& d) override { std::vector<std::string> o; power(o, d, false); return o; }
    std::vector<std::string> applyToDoorLock(SmartDevice& d) override { std::vector<std::string> o; lockDoor(o, d); return o; }
};

// ---------------------------------------------------------------------  context

/** Holds the selected strategy and runs it on the devices. */
class SmartHomeController {
public:
    /** `devices` gives the current device list (keeps the controller independent of the collection). */
    explicit SmartHomeController(std::function<std::vector<SmartDevice*>()> devices) : devices_(std::move(devices)) {}

    void registerStrategy(std::unique_ptr<AutomationStrategy> s) { strategies_.push_back(std::move(s)); }

    const std::vector<std::unique_ptr<AutomationStrategy>>& strategies() const { return strategies_; }

    void setStrategy(const std::string& key) {
        for (const auto& s : strategies_) if (s->key() == key) { current_ = s.get(); return; }
        throw std::runtime_error("Unknown mode \"" + key + "\"");
    }

    AutomationStrategy* current() const { return current_; }

    /** No "if (mode == ...)" here: the controller simply delegates. */
    const std::vector<std::string>& executeStrategy() {
        if (!current_) throw std::runtime_error("No mode selected");
        lastActions_ = current_->execute(devices_());
        ++runs_;
        return lastActions_;
    }

    const std::vector<std::string>& selectAndRun(const std::string& key) {
        setStrategy(key);
        return executeStrategy();
    }

    const std::vector<std::string>& lastActions() const { return lastActions_; }
    int runs() const { return runs_; }

private:
    std::function<std::vector<SmartDevice*>()> devices_;
    std::vector<std::unique_ptr<AutomationStrategy>> strategies_;
    AutomationStrategy* current_ = nullptr;
    std::vector<std::string> lastActions_;
    int runs_ = 0;
};

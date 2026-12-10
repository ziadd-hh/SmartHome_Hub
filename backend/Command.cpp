// =====================================================================
//  COMMAND PATTERN  -  Remote control and undo
// =====================================================================
//  Command           : abstract class with execute() and undo()
//  Concrete commands : TurnOnCommand, TurnOffCommand, LockDoorCommand,
//                      UnlockDoorCommand, SetSettingCommand (+ SetBrightness,
//                      SetFanSpeed, SetTemperature), MacroCommand, NoCommand
//  Receiver          : SmartDevice (does the real work)
//  Invoker           : RemoteControl (runs commands, keeps undo / redo history)
//  Client            : the API (App.cpp) creates commands via CommandFactory
//
//  A command stores only the device ID and looks the device up when it runs,
//  so it keeps working after the device gets new features or is reloaded.
// =====================================================================
#pragma once
#include <deque>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>
#include "Factory.cpp"

/** Finds a device by id (returns nullptr if it no longer exists). */
using DeviceLookup = std::function<SmartDevice*(const std::string&)>;

class Command {
public:
    virtual ~Command() = default;
    virtual void execute() = 0;
    virtual void undo() = 0;
    virtual std::string description() const = 0;
    virtual bool undoable() const { return true; }
};

/** Base for commands that act on one device (the receiver). */
class DeviceCommand : public Command {
public:
    DeviceCommand(DeviceLookup lookup, std::string deviceId) : lookup_(std::move(lookup)), deviceId_(std::move(deviceId)) {}

protected:
    SmartDevice& device() const {
        SmartDevice* d = lookup_(deviceId_);
        if (!d) throw std::runtime_error("That device no longer exists");
        cachedName_ = d->name();
        return *d;
    }
    std::string deviceName() const {
        SmartDevice* d = lookup_(deviceId_);
        if (d) return d->name();
        return cachedName_.empty() ? "a removed device" : cachedName_;
    }

    DeviceLookup lookup_;
    std::string deviceId_;
    mutable std::string cachedName_;
};

class TurnOnCommand : public DeviceCommand {
public:
    using DeviceCommand::DeviceCommand;
    void execute() override { SmartDevice& d = device(); wasOn_ = d.isOn(); d.turnOn(); }
    void undo() override { if (!wasOn_) device().turnOff(); }
    std::string description() const override { return "Turn on " + deviceName(); }
private:
    bool wasOn_ = false;
};

class TurnOffCommand : public DeviceCommand {
public:
    using DeviceCommand::DeviceCommand;
    void execute() override { SmartDevice& d = device(); wasOn_ = d.isOn(); d.turnOff(); }
    void undo() override { if (wasOn_) device().turnOn(); }
    std::string description() const override { return "Turn off " + deviceName(); }
private:
    bool wasOn_ = false;
};

class LockDoorCommand : public DeviceCommand {
public:
    using DeviceCommand::DeviceCommand;
    void execute() override { SmartDevice& d = device(); wasLocked_ = d.isOn(); d.lock(); }
    void undo() override { if (!wasLocked_) device().unlock(); }
    std::string description() const override { return "Lock " + deviceName(); }
private:
    bool wasLocked_ = false;
};

class UnlockDoorCommand : public DeviceCommand {
public:
    using DeviceCommand::DeviceCommand;
    void execute() override { SmartDevice& d = device(); wasLocked_ = d.isOn(); d.unlock(); }
    void undo() override { if (wasLocked_) device().lock(); }
    std::string description() const override { return "Unlock " + deviceName(); }
private:
    bool wasLocked_ = false;
};

/** Changes one setting and remembers the previous value for undo. */
class SetSettingCommand : public DeviceCommand {
public:
    SetSettingCommand(DeviceLookup lookup, std::string id, std::string key, std::string value)
        : DeviceCommand(std::move(lookup), std::move(id)), key_(std::move(key)), value_(std::move(value)) {}
    void execute() override {
        SmartDevice& d = device();
        previous_ = d.getSetting(key_);
        d.setSetting(key_, value_);
        value_ = d.getSetting(key_);     // the value actually applied (after limits)
    }
    void undo() override { device().setSetting(key_, previous_); }
    std::string description() const override { return "Set " + key_ + " of " + deviceName() + " to " + value_; }
protected:
    std::string key_, value_, previous_;
};

class SetBrightnessCommand : public SetSettingCommand {
public:
    SetBrightnessCommand(DeviceLookup l, std::string id, std::string v) : SetSettingCommand(std::move(l), std::move(id), "brightness", std::move(v)) {}
    std::string description() const override { return "Brightness of " + deviceName() + " to " + value_ + "%"; }
};

class SetFanSpeedCommand : public SetSettingCommand {
public:
    SetFanSpeedCommand(DeviceLookup l, std::string id, std::string v) : SetSettingCommand(std::move(l), std::move(id), "speed", std::move(v)) {}
    std::string description() const override { return "Speed of " + deviceName() + " to " + value_; }
};

class SetTemperatureCommand : public SetSettingCommand {
public:
    SetTemperatureCommand(DeviceLookup l, std::string id, std::string v) : SetSettingCommand(std::move(l), std::move(id), "temperature", std::move(v)) {}
    std::string description() const override { return "Temperature of " + deviceName() + " to " + value_ + "°C"; }
};

/** Runs several commands as one; undo reverses them in the opposite order. */
class MacroCommand : public Command {
public:
    MacroCommand(std::string label, std::vector<std::unique_ptr<Command>> commands)
        : label_(std::move(label)), commands_(std::move(commands)) {}
    void execute() override {
        done_ = 0;
        try {
            for (auto& c : commands_) { c->execute(); ++done_; }
        } catch (...) {
            undo();          // roll back the part that already ran
            throw;
        }
    }
    void undo() override {
        for (size_t i = done_; i-- > 0;) commands_[i]->undo();
        done_ = 0;
    }
    std::string description() const override { return label_ + " (" + std::to_string(commands_.size()) + " actions)"; }
private:
    std::string label_;
    std::vector<std::unique_ptr<Command>> commands_;
    size_t done_ = 0;
};

/** Null Object: a command that does nothing (an empty remote button). */
class NoCommand : public Command {
public:
    void execute() override {}
    void undo() override {}
    bool undoable() const override { return false; }
    std::string description() const override { return "No command"; }
};

// ---------------------------------------------------------------------  invoker

/** Invoker: knows only the Command interface, never the devices. */
class RemoteControl {
public:
    struct Result { bool ok; std::string message; };
    struct HistoryEntry { long long id; std::string description; bool undone; };

    Result press(std::unique_ptr<Command> command) {
        try { command->execute(); }
        catch (const std::exception& e) { return {false, e.what()}; }
        history_.push_front({++seq_, command->description(), false});
        while (history_.size() > 30) history_.pop_back();
        std::string msg = command->description();
        if (command->undoable()) {
            undo_.push_back({std::move(command), seq_});
            if (undo_.size() > LIMIT) undo_.pop_front();
            redo_.clear();
        }
        return {true, msg};
    }

    Result undo() {
        if (undo_.empty()) return {false, "Nothing to undo"};
        Item item = std::move(undo_.back());
        undo_.pop_back();
        try { item.command->undo(); }
        catch (const std::exception& e) { return {false, e.what()}; }
        mark(item.historyId, true);
        std::string msg = "Undid: " + item.command->description();
        redo_.push_back(std::move(item));
        return {true, msg};
    }

    Result redo() {
        if (redo_.empty()) return {false, "Nothing to redo"};
        Item item = std::move(redo_.back());
        redo_.pop_back();
        try { item.command->execute(); }
        catch (const std::exception& e) { return {false, e.what()}; }
        mark(item.historyId, false);
        std::string msg = "Redid: " + item.command->description();
        undo_.push_back(std::move(item));
        return {true, msg};
    }

    bool canUndo() const { return !undo_.empty(); }
    bool canRedo() const { return !redo_.empty(); }
    std::string nextUndo() const { return undo_.empty() ? "" : undo_.back().command->description(); }
    const std::deque<HistoryEntry>& history() const { return history_; }

private:
    struct Item { std::unique_ptr<Command> command; long long historyId; };
    static constexpr size_t LIMIT = 30;

    void mark(long long id, bool undone) {
        for (auto& h : history_) if (h.id == id) h.undone = undone;
    }

    std::deque<Item> undo_, redo_;
    std::deque<HistoryEntry> history_;
    long long seq_ = 0;
};

// ---------------------------------------------------------------------  client helper

/** Picks the right concrete command for a request coming from the interface. */
class CommandFactory {
public:
    static std::unique_ptr<Command> power(const DeviceLookup& lookup, SmartDevice& device, bool on) {
        if (device.supportsLocking()) {
            if (on) return std::make_unique<LockDoorCommand>(lookup, device.id());
            return std::make_unique<UnlockDoorCommand>(lookup, device.id());
        }
        if (on) return std::make_unique<TurnOnCommand>(lookup, device.id());
        return std::make_unique<TurnOffCommand>(lookup, device.id());
    }

    static std::unique_ptr<Command> setting(const DeviceLookup& lookup, const std::string& id,
                                            const std::string& key, const std::string& value) {
        if (key == "brightness") return std::make_unique<SetBrightnessCommand>(lookup, id, value);
        if (key == "speed") return std::make_unique<SetFanSpeedCommand>(lookup, id, value);
        if (key == "temperature") return std::make_unique<SetTemperatureCommand>(lookup, id, value);
        return std::make_unique<SetSettingCommand>(lookup, id, key, value);
    }
};

// =====================================================================
//  App.cpp  -  the smart home itself
//    DeviceManager : the collection of devices (a Subject, saves/loads)
//    App           : creates every object and connects the patterns
//    App::handle() : the web API used by the browser
// =====================================================================
#pragma once
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>
#include "Core.cpp"
#include "Observer.cpp"
#include "Singleton.cpp"
#include "Factory.cpp"
#include "Decorator.cpp"
#include "Strategy.cpp"
#include "Command.cpp"

// =====================================================================  DeviceManager

/**
 * Owns every device. It is a Subject (announces added / removed / upgraded
 * devices). registerObserver() attaches an observer to the manager AND to
 * every device, now and in the future.
 */
class DeviceManager : public Subject {
public:
    explicit DeviceManager(std::string filePath)
        : path_(std::move(filePath)), persist_([this] { save(); }) {}

    SmartDevice* get(const std::string& id) const {
        for (const auto& d : devices_) if (d->id() == id) return d.get();
        return nullptr;
    }

    std::vector<SmartDevice*> all() const {
        std::vector<SmartDevice*> out;
        for (const auto& d : devices_) out.push_back(d.get());
        return out;
    }

    size_t count() const { return devices_.size(); }
    int countOn() const { int n = 0; for (const auto& d : devices_) if (d->isOn()) ++n; return n; }
    std::vector<std::string> rooms() const {
        std::set<std::string> r;
        for (const auto& d : devices_) r.insert(d->room());
        return {r.begin(), r.end()};
    }

    SmartDevice& add(std::unique_ptr<SmartDevice> device, bool silent = false) {
        SmartDevice& ref = *device;
        ref.attach(&persist_);
        for (Observer* o : registered_) ref.attach(o);
        devices_.push_back(std::move(device));
        save();
        if (!silent) notify(Event::make("added", ref.id(), ref.name(), ref.room(), "", ref.name() + " added to " + ref.room()));
        return ref;
    }

    bool remove(const std::string& id) {
        auto it = std::find_if(devices_.begin(), devices_.end(), [&](const auto& d) { return d->id() == id; });
        if (it == devices_.end()) return false;
        std::unique_ptr<SmartDevice> device = std::move(*it);
        devices_.erase(it);
        device->detach(&persist_);
        for (Observer* o : registered_) device->detach(o);
        save();
        notify(Event::make("removed", id, device->name(), device->room(), "", device->name() + " removed"));
        return true;
    }

    /**
     * Replaces a device by a new version of itself (decorated or unwrapped).
     * `change` takes ownership of the device and returns the new object.
     * Observers stay attached because they live on the innermost device.
     */
    void transform(const std::string& id,
                   const std::function<std::unique_ptr<SmartDevice>(std::unique_ptr<SmartDevice>)>& change,
                   const std::string& message) {
        for (auto& slot : devices_) {
            if (slot->id() != id) continue;
            slot = change(std::move(slot));
            save();
            notify(Event::make("updated", id, slot->name(), slot->room(), "features", message));
            return;
        }
        throw std::runtime_error("Unknown device");
    }

    void registerObserver(Observer* o) {
        if (isRegistered(o)) return;
        registered_.push_back(o);
        attach(o);
        for (const auto& d : devices_) d->attach(o);
    }
    void unregisterObserver(Observer* o) {
        registered_.erase(std::remove(registered_.begin(), registered_.end(), o), registered_.end());
        detach(o);
        for (const auto& d : devices_) d->detach(o);
    }
    bool isRegistered(Observer* o) const {
        return std::find(registered_.begin(), registered_.end(), o) != registered_.end();
    }

    /** Called a few times per second: lets features such as schedules run. */
    void tick() { for (const auto& d : devices_) d->tick(*d); }

    // One device per line: type, id, name, room, on, settings, features (tab separated, URL-encoded)
    void save() const {
        if (loading_ || path_.empty()) return;
        std::vector<std::string> lines;
        for (const auto& d : devices_) {
            std::vector<std::string> settings, features;
            for (const SettingDef& def : d->controls())
                settings.push_back(util::urlEncode(def.key) + "=" + util::urlEncode(d->getSetting(def.key)));
            for (const auto& f : d->featureData())
                features.push_back(util::urlEncode(f.first) + "=" + util::urlEncode(f.second));
            std::vector<std::string> fields = {d->type(), d->id(), d->name(), d->room(), d->isOn() ? "1" : "0",
                                               util::join(settings, "&"), util::join(features, "&")};
            for (auto& f : fields) f = util::urlEncode(f);
            lines.push_back(util::join(fields, "\t"));
        }
        storage::writeLines(path_, lines);
    }

    /** Rebuilds the saved devices. Returns false when there is no save file yet. */
    bool load(DeviceCreatorRegistry& creators, const FeatureCatalog& features) {
        if (!storage::exists(path_)) return false;
        loading_ = true;
        for (const std::string& line : storage::readLines(path_)) {
            try {
                std::vector<std::string> f = util::split(line, '\t');
                if (f.size() < 7) continue;
                for (auto& x : f) x = util::urlDecode(x);
                DeviceConfig cfg;
                cfg.id = f[1]; cfg.name = f[2]; cfg.room = f[3]; cfg.isOn = f[4] == "1";
                for (const auto& p : pairs(f[5])) cfg.settings[p.first] = p.second;
                std::unique_ptr<SmartDevice> device = creators.get(f[0]).create(cfg);   // Factory Method
                device = features.rebuild(std::move(device), pairs(f[6]));            // Decorator
                add(std::move(device), true);
            } catch (...) { /* skip a broken line */ }
        }
        loading_ = false;
        return true;
    }

    void clear() {
        std::vector<std::string> ids;
        for (const auto& d : devices_) ids.push_back(d->id());
        for (const auto& id : ids) remove(id);
    }

private:
    static std::vector<std::pair<std::string, std::string>> pairs(const std::string& s) {
        std::vector<std::pair<std::string, std::string>> out;
        if (s.empty()) return out;
        for (const std::string& part : util::split(s, '&')) {
            auto eq = part.find('=');
            if (eq != std::string::npos) out.push_back({util::urlDecode(part.substr(0, eq)), util::urlDecode(part.substr(eq + 1))});
        }
        return out;
    }

    std::string path_;
    std::vector<std::unique_ptr<SmartDevice>> devices_;
    std::vector<Observer*> registered_;
    StorageObserver persist_;     // Observer: saves after every device change
    bool loading_ = false;
};

// =====================================================================  web request / response

struct HttpRequest {
    std::string method, path;
    std::map<std::string, std::string> params;    // query string + form body
    std::string param(const std::string& k) const { auto it = params.find(k); return it == params.end() ? "" : it->second; }
};

struct HttpResponse {
    int status = 200;
    std::string contentType = "application/json; charset=utf-8";
    std::string body;
};

// =====================================================================  App

class App {
public:
    explicit App(const std::string& dataDir)
        : dataDir_(dataDir),
          devices(dataDir + "/devices.txt"),
          activity(dataDir + "/activity.txt"),
          notifications([] { return SystemConfiguration::getInstance().getBool("notificationsEnabled"); }),
          controller([this] { return devices.all(); }),
          homeObserver([this] { rebuildHome(); }),
          notificationObserver(notifications),
          activityObserver(activity) {
        SystemConfiguration& config = SystemConfiguration::getInstance();   // Singleton
        config.load(dataDir + "/config.txt");

        // Strategy: register the modes with the controller (context)
        controller.registerStrategy(std::make_unique<EcoStrategy>());
        controller.registerStrategy(std::make_unique<ComfortStrategy>());
        controller.registerStrategy(std::make_unique<AwayStrategy>());
        try { controller.setStrategy(config.get("currentMode")); } catch (...) { controller.setStrategy("comfort"); }

        // Devices: load the saved home, or create the sample home with the factory
        if (!devices.load(creators, features)) seedSample();

        // Observer: register the observers with the devices
        panels = {&homeObserver, &notificationObserver, &activityObserver, &monitorObserver};
        for (Observer* o : panels) devices.registerObserver(o);
        rebuildHome();
    }

    // ---------- the objects of the smart home ----------
    DeviceCreatorRegistry creators = DeviceCreatorRegistry::withDefaults();   // Factory Method
    FeatureCatalog features = FeatureCatalog::withDefaults();                 // Decorator
    DeviceManager devices;
    ActivityLog activity;
    NotificationCenter notifications;
    RemoteControl remote;                                                     // Command (invoker)
    SmartHomeController controller;                                           // Strategy (context)
    DashboardObserver homeObserver;                                           // Observer ...
    NotificationObserver notificationObserver;
    ActivityObserver activityObserver;
    MonitoringObserver monitorObserver;
    std::vector<Observer*> panels;
    std::mutex mutex;            // one request at a time touches the home

    DeviceLookup lookup() { return [this](const std::string& id) { return devices.get(id); }; }

    void seedSample() {
        auto make = [this](const std::string& type, const std::string& name, const std::string& room, bool on,
                           std::map<std::string, std::string> settings) {
            devices.add(creators.get(type).create({"", name, room, on, std::move(settings)}), true);   // Factory Method
        };
        make("light", "Living Room Light", "Living Room", true, {{"brightness", "80"}});
        make("light", "Bedroom Lamp", "Bedroom", false, {{"brightness", "60"}});
        make("ac", "Bedroom AC", "Bedroom", false, {{"temperature", "24"}});
        make("fan", "Kitchen Fan", "Kitchen", true, {{"speed", "3"}});
        make("lock", "Front Door", "Entrance", true, {});
    }

    void tick() { devices.tick(); }

    // =================================================================  JSON views

    std::string deviceJson(SmartDevice& d) {
        std::vector<std::string> controls, extras, available;
        for (const SettingDef& c : d.controls()) {
            controls.push_back(util::JObj().str("key", c.key).str("label", c.label).str("kind", c.kind).str("unit", c.unit)
                                   .num("min", c.min).num("max", c.max).num("step", c.step).num("bigStep", c.bigStep)
                                   .raw("options", util::jsonStrings(c.options)).str("value", d.getSetting(c.key)).str());
        }
        for (const Extra& e : d.extras()) extras.push_back(util::JObj().str("icon", e.icon).str("text", e.text).str());
        for (const auto& f : features.all()) if (features.canAdd(d, f.key)) available.push_back(f.key);

        util::JObj o;
        o.str("id", d.id()).str("type", d.type()).str("label", d.label()).str("icon", d.icon())
         .str("name", d.name()).str("room", d.room()).boolean("isOn", d.isOn()).str("status", d.statusLabel())
         .boolean("locking", d.supportsLocking()).dbl("power", d.powerDraw(), 1)
         .raw("controls", util::jsonArray(controls)).raw("extras", util::jsonArray(extras))
         .raw("features", util::jsonStrings(d.featureKeys())).raw("available", util::jsonStrings(available));

        if (auto* e = dynamic_cast<EnergyMonitoringDecorator*>(d.findFeature("energy"))) o.dbl("energyKwh", e->energyKwh(), 4);
        if (auto* a = dynamic_cast<AutoBrightnessDecorator*>(d.findFeature("autobrightness"))) o.num("ambient", a->ambient());
        if (auto* s = dynamic_cast<SchedulingDecorator*>(d.findFeature("scheduling"))) {
            std::vector<std::string> list;
            long long now = util::nowMs();
            for (const auto& e : s->entries())
                list.push_back(util::JObj().str("id", e.id).str("action", e.action).str("time", e.time)
                                   .num("inSeconds", e.dueAt ? std::max(0LL, (e.dueAt - now + 999) / 1000) : 0).str());
            o.raw("schedules", util::jsonArray(list));
        }
        return o.str();
    }

    /** Snapshot shown on the home screen. Only the DashboardObserver refreshes it. */
    void rebuildHome() {
        std::vector<std::string> list;
        for (SmartDevice* d : devices.all()) list.push_back(deviceJson(*d));
        int on = devices.countOn(), total = (int)devices.count();
        homeSnapshot_ = util::JObj().num("version", ++homeVersion_).raw("devices", util::jsonArray(list))
                            .raw("stats", util::JObj().num("total", total).num("on", on).num("off", total - on)
                                              .num("rooms", (long long)devices.rooms().size()).str())
                            .str();
    }

    std::string stateJson() {
        SystemConfiguration& config = SystemConfiguration::getInstance();
        util::JObj cfg;
        for (const auto& kv : config.getAll()) cfg.str(kv.first, kv.second);

        std::vector<std::string> modes, devs, types, feats, history, act, notes, monitor, panelList;
        for (const auto& s : controller.strategies())
            modes.push_back(util::JObj().str("key", s->key()).str("name", s->name()).str("icon", s->icon()).str("description", s->description()).str());
        for (SmartDevice* d : devices.all()) devs.push_back(deviceJson(*d));
        for (const auto& c : creators.all()) {
            std::vector<std::string> schema;
            for (const SettingDef& s : c->schema())
                schema.push_back(util::JObj().str("key", s.key).str("label", s.label).str("kind", s.kind).str("unit", s.unit)
                                     .num("min", s.min).num("max", s.max).raw("options", util::jsonStrings(s.options))
                                     .str("default", s.defaultValue).str());
            types.push_back(util::JObj().str("type", c->type()).str("label", c->label()).str("icon", c->icon())
                                .str("description", c->description()).raw("schema", util::jsonArray(schema)).str());
        }
        for (const auto& f : features.all())
            feats.push_back(util::JObj().str("key", f.key).str("label", f.label).str("icon", f.icon).str("description", f.description).str());
        for (const auto& h : remote.history())
            history.push_back(util::JObj().num("id", h.id).str("description", h.description).boolean("undone", h.undone).str());
        int n = 0;
        for (const auto& a : activity.entries()) {
            if (++n > 30) break;
            act.push_back(util::JObj().num("id", a.id).num("time", a.time).str("kind", a.kind).str("property", a.property).str("message", a.message).str());
        }
        for (const auto& note : notifications.notes())
            notes.push_back(util::JObj().num("id", note.id).num("time", note.time).str("message", note.message).str("type", note.type).str());
        for (const auto& e : monitorObserver.feed())
            monitor.push_back(util::JObj().num("id", e.id).num("time", e.timestamp).str("kind", e.kind).str("property", e.property).str("message", e.message).str());
        const char* keys[] = {"home", "alerts", "history", "monitor"};
        for (size_t i = 0; i < panels.size(); ++i)
            panelList.push_back(util::JObj().num("index", (long long)i).str("key", keys[i])
                                    .boolean("connected", devices.isRegistered(panels[i])).num("received", panels[i]->receivedCount()).str());

        int on = devices.countOn(), total = (int)devices.count();
        return util::JObj()
            .raw("config", cfg.str())
            .str("configId", config.instanceId())
            .str("mode", controller.current() ? controller.current()->key() : "")
            .raw("modes", util::jsonArray(modes))
            .raw("lastActions", util::jsonStrings(controller.lastActions()))
            .num("modeRuns", controller.runs())
            .raw("devices", util::jsonArray(devs))
            .raw("rooms", util::jsonStrings(devices.rooms()))
            .raw("stats", util::JObj().num("total", total).num("on", on).num("off", total - on).num("rooms", (long long)devices.rooms().size()).str())
            .raw("home", homeSnapshot_)
            .raw("types", util::jsonArray(types))
            .raw("features", util::jsonArray(feats))
            .raw("undo", util::JObj().boolean("canUndo", remote.canUndo()).boolean("canRedo", remote.canRedo()).str("next", remote.nextUndo()).str())
            .raw("history", util::jsonArray(history))
            .raw("activity", util::jsonArray(act))
            .raw("notifications", util::jsonArray(notes))
            .raw("monitor", util::jsonArray(monitor))
            .raw("panels", util::jsonArray(panelList))
            .str();
    }

    // =================================================================  the web API

    HttpResponse handle(const HttpRequest& req) {
        std::lock_guard<std::mutex> lock(mutex);
        try {
            if (req.method == "GET" && req.path == "/api/state") return {200, "application/json; charset=utf-8", stateJson()};
            if (req.method != "POST") return error(404, "Not found");
            std::string extra;
            std::string message = route(req, extra);
            util::JObj o;
            o.boolean("ok", true).str("message", message);
            if (!extra.empty()) o.raw("data", extra);
            o.raw("state", stateJson());
            return {200, "application/json; charset=utf-8", o.str()};
        } catch (const std::exception& e) {
            return error(400, e.what());
        }
    }

private:
    static HttpResponse error(int status, const std::string& message) {
        return {status, "application/json; charset=utf-8", util::JObj().boolean("ok", false).str("error", message).str()};
    }

    SmartDevice& need(const std::string& id) {
        SmartDevice* d = devices.get(id);
        if (!d) throw std::runtime_error("Device not found");
        return *d;
    }

    template <typename T>
    T& feature(SmartDevice& d, const std::string& key) {
        auto* f = dynamic_cast<T*>(d.findFeature(key));
        if (!f) throw std::runtime_error(features.get(key).label + " is not installed on " + d.name());
        return *f;
    }

    static std::string ok(const RemoteControl::Result& r) {
        if (!r.ok) throw std::runtime_error(r.message);
        return r.message;
    }

    /** Runs one POST action. Returns the message shown to the user. */
    std::string route(const HttpRequest& r, std::string& extra) {
        const std::string& p = r.path;
        SystemConfiguration& config = SystemConfiguration::getInstance();

        // ---------- devices (Factory Method) ----------
        if (p == "/api/devices/add") {
            DeviceConfig cfg;
            cfg.name = r.param("name");
            cfg.room = r.param("room");
            cfg.isOn = r.param("on") == "1";
            for (const auto& kv : r.params) if (kv.first.rfind("s_", 0) == 0) cfg.settings[kv.first.substr(2)] = kv.second;
            DeviceCreator& creator = creators.get(r.param("type"));          // pick the concrete creator
            SmartDevice& d = devices.add(creator.create(cfg));               // the factory method builds the product
            extra = util::quote(d.id());
            return d.name() + " added";
        }
        if (p == "/api/devices/update") {
            SmartDevice& d = need(r.param("id"));
            d.updateInfo(r.param("name"), r.param("room"));
            devices.save();
            return d.name() + " saved";
        }
        if (p == "/api/devices/remove") {
            std::string name = need(r.param("id")).name();
            devices.remove(r.param("id"));
            return name + " removed";
        }

        // ---------- commands (Command) ----------
        if (p == "/api/command") {
            SmartDevice& d = need(r.param("id"));
            if (r.param("action") == "power") return ok(remote.press(CommandFactory::power(lookup(), d, r.param("on") == "1")));
            if (r.param("action") == "setting") return ok(remote.press(CommandFactory::setting(lookup(), d.id(), r.param("key"), r.param("value"))));
            throw std::runtime_error("Unknown action");
        }
        if (p == "/api/undo") return ok(remote.undo());
        if (p == "/api/redo") return ok(remote.redo());
        if (p == "/api/scene/goodnight") {
            std::vector<std::unique_ptr<Command>> steps;
            for (SmartDevice* d : devices.all()) {
                if (d->supportsLocking()) steps.push_back(std::make_unique<LockDoorCommand>(lookup(), d->id()));
                else if (d->hasSetting("brightness")) steps.push_back(std::make_unique<TurnOffCommand>(lookup(), d->id()));
            }
            if (steps.empty()) throw std::runtime_error("No lights or door locks for the Good Night scene");
            return ok(remote.press(std::make_unique<MacroCommand>("Good Night", std::move(steps))));
        }

        // ---------- modes (Strategy) ----------
        if (p == "/api/mode") {
            controller.selectAndRun(r.param("key"));
            config.set("currentMode", controller.current()->key());
            return controller.current()->name() + " mode on";
        }

        // ---------- features (Decorator) ----------
        if (p == "/api/features/add") {
            SmartDevice& d = need(r.param("id"));
            const std::string key = r.param("key");
            features.check(d, key);                                           // validate before taking ownership
            devices.transform(d.id(), [&](std::unique_ptr<SmartDevice> dev) { return features.decorate(std::move(dev), key); },
                              d.name() + ": " + features.get(key).label + " installed");
            return features.get(key).label + " installed";
        }
        if (p == "/api/features/reset") {
            SmartDevice& d = need(r.param("id"));
            std::string name = d.name();
            devices.transform(d.id(), [](std::unique_ptr<SmartDevice> dev) { return FeatureCatalog::removeAll(std::move(dev)); },
                              name + ": features removed");
            return "Features removed from " + name;
        }
        if (p == "/api/features/energy-reset") {
            SmartDevice& d = need(r.param("id"));
            feature<EnergyMonitoringDecorator>(d, "energy").reset();
            devices.save();
            return "Energy counter reset";
        }
        if (p == "/api/features/schedule-add") {
            SmartDevice& d = need(r.param("id"));
            auto& s = feature<SchedulingDecorator>(d, "scheduling");
            if (!r.param("seconds").empty()) s.addIn(r.param("action"), std::max(1, util::toInt(r.param("seconds"), 10)));
            else s.addDaily(r.param("action"), r.param("time"));
            devices.save();
            return "Schedule added";
        }
        if (p == "/api/features/schedule-remove") {
            SmartDevice& d = need(r.param("id"));
            feature<SchedulingDecorator>(d, "scheduling").remove(r.param("entry"));
            devices.save();
            return "Schedule removed";
        }
        if (p == "/api/features/voice") {
            SmartDevice& d = need(r.param("id"));
            auto reply = feature<VoiceControlDecorator>(d, "voice").voiceCommand(r.param("text"), d);
            extra = util::JObj().boolean("ok", reply.ok).str("reply", reply.message).str();
            return reply.message;
        }
        if (p == "/api/features/ambient") {
            SmartDevice& d = need(r.param("id"));
            feature<AutoBrightnessDecorator>(d, "autobrightness").setAmbient(util::toInt(r.param("level"), 30));
            devices.save();
            return "Room light set to " + r.param("level") + "%";
        }

        // ---------- live panels (Observer) ----------
        if (p == "/api/panels") {
            size_t i = (size_t)util::toInt(r.param("index"), -1);
            if (i >= panels.size()) throw std::runtime_error("Unknown panel");
            if (r.param("on") == "1") { devices.registerObserver(panels[i]); if (panels[i] == &homeObserver) rebuildHome(); }
            else devices.unregisterObserver(panels[i]);
            return r.param("on") == "1" ? "Panel connected" : "Panel disconnected";
        }
        if (p == "/api/activity/clear") { activity.clear(); return "History cleared"; }

        // ---------- settings (Singleton) ----------
        if (p == "/api/config") {
            const std::string key = r.param("key");
            std::string value = r.param("value");
            if (key == "ecoTemperature" || key == "comfortTemperature") value = std::to_string(std::max(16, std::min(30, util::toInt(value, 24))));
            else if (key == "toastDuration") value = std::to_string(std::max(1000, std::min(15000, util::toInt(value, 3500))));
            else if (key == "notificationsEnabled") value = value == "true" ? "true" : "false";
            else if (key == "theme") value = value == "dark" ? "dark" : "light";
            else if (key == "defaultMode") value = (value == "eco" || value == "away") ? value : "comfort";
            else if (key == "appName") { value = util::trim(value).substr(0, 30); if (value.empty()) value = "SmartHome Hub"; }
            else throw std::runtime_error("This setting cannot be changed here");
            config.set(key, value);
            return "Saved";
        }
        if (p == "/api/config/reset") {
            config.reset();
            controller.setStrategy(config.get("defaultMode"));
            config.set("currentMode", config.get("defaultMode"));
            return "Settings reset";
        }
        if (p == "/api/system/check") {
            // Every part of the app asks for the configuration; all must get the same object.
            const char* parts[] = {"Home screen", "Notifications", "Modes", "Settings"};
            const void* first = &SystemConfiguration::getInstance();
            std::vector<std::string> rows;
            bool allSame = true;
            for (const char* part : parts) {
                SystemConfiguration& c = SystemConfiguration::getInstance();
                char address[32];
                std::snprintf(address, sizeof address, "%p", (const void*)&c);
                bool same = (const void*)&c == first;
                allSame = allSame && same;
                rows.push_back(util::JObj().str("part", part).str("id", c.instanceId()).str("address", address).boolean("same", same).str());
            }
            extra = util::JObj().raw("parts", util::jsonArray(rows)).boolean("allSame", allSame).str();
            return allSame ? "All parts share one configuration" : "Configuration mismatch";
        }

        // ---------- data ----------
        if (p == "/api/data/sample") {
            devices.clear();
            seedSample();
            controller.setStrategy(config.get("defaultMode"));
            config.set("currentMode", config.get("defaultMode"));
            rebuildHome();
            return "Sample home restored";
        }
        if (p == "/api/data/clear") { devices.clear(); return "All devices deleted"; }

        throw std::runtime_error("Unknown request " + p);
    }

    std::string dataDir_;
    std::string homeSnapshot_;
    long long homeVersion_ = 0;
};

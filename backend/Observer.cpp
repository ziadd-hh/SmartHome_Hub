// =====================================================================
//  OBSERVER PATTERN  -  Live monitoring and notifications
// =====================================================================
//  Subject  : keeps a list of observers; attach(), detach(), notify()
//  Observer : abstract class with update(event)
//
//  Concrete subjects : SmartDevice (Factory.cpp), DeviceManager (App.cpp),
//                      SystemConfiguration (Singleton.cpp)
//  Concrete observers: DashboardObserver, NotificationObserver,
//                      ActivityObserver, MonitoringObserver, StorageObserver
//
//  A subject never knows what its observers do with an event, so devices
//  are not coupled to the home screen, the alerts or the history.
// =====================================================================
#pragma once
#include <deque>
#include <functional>
#include <string>
#include <vector>
#include "Core.cpp"

/** The message a subject sends to its observers. */
struct Event {
    long long id = 0;
    std::string kind = "state";     // state | added | removed | updated | config
    std::string deviceId, deviceName, room, property, message;
    long long timestamp = 0;

    static Event make(const std::string& kind, const std::string& deviceId, const std::string& deviceName,
                      const std::string& room, const std::string& property, const std::string& message) {
        Event e;
        e.id = nextId();
        e.kind = kind; e.deviceId = deviceId; e.deviceName = deviceName; e.room = room;
        e.property = property; e.message = message; e.timestamp = util::nowMs();
        return e;
    }

private:
    static long long nextId() { static long long counter = 0; return ++counter; }
};

// ------------------------------------------------------------------ abstract roles

/** Observer: update() counts the event and hands it to the concrete handle(). */
class Observer {
public:
    explicit Observer(std::string name) : name_(std::move(name)) {}
    virtual ~Observer() = default;

    void update(const Event& event) {
        ++received_;
        handle(event);
    }

    const std::string& name() const { return name_; }
    int receivedCount() const { return received_; }

protected:
    virtual void handle(const Event& event) = 0;

private:
    std::string name_;
    int received_ = 0;
};

/** Subject: registration, removal and notification of observers. */
class Subject {
public:
    virtual ~Subject() = default;

    virtual void attach(Observer* observer) {
        if (observer && !hasObserver(observer)) observers_.push_back(observer);
    }

    virtual void detach(Observer* observer) {
        observers_.erase(std::remove(observers_.begin(), observers_.end(), observer), observers_.end());
    }

    virtual bool hasObserver(Observer* observer) const {
        return std::find(observers_.begin(), observers_.end(), observer) != observers_.end();
    }

    virtual void notify(const Event& event) {
        std::vector<Observer*> copy = observers_;   // an observer may detach while being notified
        for (Observer* o : copy) o->update(event);
    }

protected:
    std::vector<Observer*> observers_;
};

// ------------------------------------------------------------------ what the observers feed

/** Recent activity, saved to a file. Filled by ActivityObserver. */
class ActivityLog {
public:
    struct Entry { long long id, time; std::string kind, property, message; };

    explicit ActivityLog(std::string path) : path_(std::move(path)) {
        for (const std::string& line : storage::readLines(path_)) {
            auto f = util::split(line, '\t');
            if (f.size() < 5) continue;
            Entry e{std::stoll(f[0]), std::stoll(f[1]), util::urlDecode(f[2]), util::urlDecode(f[3]), util::urlDecode(f[4])};
            entries_.push_back(e);
            seq_ = std::max(seq_, e.id);
        }
    }

    void record(const Event& e) {
        entries_.push_front({++seq_, e.timestamp, e.kind, e.property, e.message});
        while (entries_.size() > 50) entries_.pop_back();
        save();
    }

    void clear() { entries_.clear(); save(); }
    const std::deque<Entry>& entries() const { return entries_; }

private:
    void save() const {
        std::vector<std::string> lines;
        for (const Entry& e : entries_)
            lines.push_back(std::to_string(e.id) + "\t" + std::to_string(e.time) + "\t" + util::urlEncode(e.kind) + "\t" +
                            util::urlEncode(e.property) + "\t" + util::urlEncode(e.message));
        storage::writeLines(path_, lines);
    }

    std::string path_;
    std::deque<Entry> entries_;
    long long seq_ = 0;
};

/** Notification messages shown as pop-ups in the browser. Filled by NotificationObserver. */
class NotificationCenter {
public:
    struct Note { long long id, time; std::string message, type; };

    /** `enabled` asks the user preference (from the shared configuration). */
    explicit NotificationCenter(std::function<bool()> enabled) : enabled_(std::move(enabled)) {}

    void push(const std::string& message, const std::string& type) {
        if (!enabled_()) return;
        notes_.push_front({++seq_, util::nowMs(), message, type});
        while (notes_.size() > 20) notes_.pop_back();
    }

    const std::deque<Note>& notes() const { return notes_; }

private:
    std::function<bool()> enabled_;
    std::deque<Note> notes_;
    long long seq_ = 0;
};

// ------------------------------------------------------------------ concrete observers

/** Refreshes the home screen (the callback rebuilds the home snapshot). */
class DashboardObserver : public Observer {
public:
    explicit DashboardObserver(std::function<void()> refresh) : Observer("DashboardObserver"), refresh_(std::move(refresh)) {}
protected:
    void handle(const Event&) override { refresh_(); }
private:
    std::function<void()> refresh_;
};

/** Turns events into pop-up notifications. */
class NotificationObserver : public Observer {
public:
    explicit NotificationObserver(NotificationCenter& center) : Observer("NotificationObserver"), center_(center) {}
protected:
    void handle(const Event& e) override { center_.push(e.message, e.kind == "removed" ? "warn" : "info"); }
private:
    NotificationCenter& center_;
};

/** Writes events to the activity history. */
class ActivityObserver : public Observer {
public:
    explicit ActivityObserver(ActivityLog& log) : Observer("ActivityObserver"), log_(log) {}
protected:
    void handle(const Event& e) override { log_.record(e); }
private:
    ActivityLog& log_;
};

/** Keeps a short live feed for the monitor panel. */
class MonitoringObserver : public Observer {
public:
    MonitoringObserver() : Observer("MonitoringObserver") {}
    const std::deque<Event>& feed() const { return feed_; }
protected:
    void handle(const Event& e) override {
        feed_.push_front(e);
        while (feed_.size() > 15) feed_.pop_back();
    }
private:
    std::deque<Event> feed_;
};

/** Saves data after every change (used internally by the DeviceManager). */
class StorageObserver : public Observer {
public:
    explicit StorageObserver(std::function<void()> save) : Observer("StorageObserver"), save_(std::move(save)) {}
protected:
    void handle(const Event&) override { save_(); }
private:
    std::function<void()> save_;
};

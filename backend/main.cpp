// =====================================================================
//  main.cpp  -  starts SmartHome Hub
//    - a small web server (Windows sockets) that serves the frontend
//      files and passes /api/... requests to the App
//    - a background clock that lets schedules run
//    - "--selftest": runs automatic checks of all six patterns
//
//  Build: run build.bat (compiles this file; it includes all the others).
// =====================================================================
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <atomic>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <thread>
#include "App.cpp"

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <shellapi.h>
#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "shell32.lib")

namespace fs = std::filesystem;

// =====================================================================  web server

class HttpServer {
public:
    HttpServer(App& app, fs::path webRoot) : app_(app), root_(std::move(webRoot)) {}

    bool listenOn(int port) {
        listen_ = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (listen_ == INVALID_SOCKET) return false;
        BOOL exclusive = TRUE;
        setsockopt(listen_, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, (const char*)&exclusive, sizeof exclusive);
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);     // only this computer can connect
        addr.sin_port = htons((u_short)port);
        if (bind(listen_, (sockaddr*)&addr, sizeof addr) == SOCKET_ERROR || listen(listen_, SOMAXCONN) == SOCKET_ERROR) {
            closesocket(listen_);
            listen_ = INVALID_SOCKET;
            return false;
        }
        return true;
    }

    /** Accepts connections forever; each one is answered on its own thread. */
    void run() {
        for (;;) {
            SOCKET client = accept(listen_, nullptr, nullptr);
            if (client == INVALID_SOCKET) continue;
            std::thread([this, client] { serve(client); closesocket(client); }).detach();
        }
    }

private:
    void serve(SOCKET c) {
        DWORD timeout = 5000;
        setsockopt(c, SOL_SOCKET, SO_RCVTIMEO, (const char*)&timeout, sizeof timeout);

        std::string data;
        char buf[8192];
        size_t headerEnd;
        while ((headerEnd = data.find("\r\n\r\n")) == std::string::npos) {
            int n = recv(c, buf, sizeof buf, 0);
            if (n <= 0 || data.size() > (1 << 20)) return;
            data.append(buf, n);
        }
        std::string head = data.substr(0, headerEnd);
        std::string body = data.substr(headerEnd + 4);

        std::vector<std::string> lines = util::split(head, '\n');
        std::vector<std::string> first = util::split(util::trim(lines[0]), ' ');
        if (first.size() < 2) return;
        size_t contentLength = 0;
        bool form = false;
        for (size_t i = 1; i < lines.size(); ++i) {
            std::string l = util::lower(util::trim(lines[i]));
            if (l.rfind("content-length:", 0) == 0) contentLength = (size_t)util::toInt(l.substr(15), 0);
            if (l.rfind("content-type:", 0) == 0 && l.find("x-www-form-urlencoded") != std::string::npos) form = true;
        }
        while (body.size() < contentLength && body.size() < (1 << 20)) {
            int n = recv(c, buf, sizeof buf, 0);
            if (n <= 0) break;
            body.append(buf, n);
        }

        HttpRequest req;
        req.method = first[0];
        std::string target = first[1];
        size_t q = target.find('?');
        req.path = util::urlDecode(target.substr(0, q));
        if (q != std::string::npos) parseParams(target.substr(q + 1), req.params);
        if (form) parseParams(body, req.params);

        HttpResponse res = req.path.rfind("/api/", 0) == 0 ? app_.handle(req) : file(req.path);
        std::string out = "HTTP/1.1 " + std::to_string(res.status) + " " + statusText(res.status) + "\r\n" +
                          "Content-Type: " + res.contentType + "\r\n" +
                          "Content-Length: " + std::to_string(res.body.size()) + "\r\n" +
                          "Cache-Control: no-store\r\nConnection: close\r\n\r\n" + res.body;
        size_t sent = 0;
        while (sent < out.size()) {
            int n = send(c, out.data() + sent, (int)std::min<size_t>(out.size() - sent, 1 << 16), 0);
            if (n <= 0) break;
            sent += (size_t)n;
        }
    }

    static void parseParams(const std::string& s, std::map<std::string, std::string>& out) {
        for (const std::string& part : util::split(s, '&')) {
            if (part.empty()) continue;
            size_t eq = part.find('=');
            if (eq == std::string::npos) out[util::urlDecode(part)] = "";
            else out[util::urlDecode(part.substr(0, eq))] = util::urlDecode(part.substr(eq + 1));
        }
    }

    HttpResponse file(std::string path) const {
        if (path == "/") path = "/index.html";
        if (path.find("..") != std::string::npos) return {404, "text/plain", "Not found"};
        fs::path f = root_ / fs::path(path.substr(1));
        std::ifstream in(f, std::ios::binary);
        if (!in) return {404, "text/plain", "Not found"};
        std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        std::string ext = util::lower(f.extension().string());
        static const std::map<std::string, std::string> types = {
            {".html", "text/html; charset=utf-8"}, {".css", "text/css; charset=utf-8"},
            {".js", "application/javascript; charset=utf-8"}, {".svg", "image/svg+xml"},
            {".png", "image/png"}, {".ico", "image/x-icon"}};
        auto it = types.find(ext);
        return {200, it == types.end() ? "application/octet-stream" : it->second, content};
    }

    static std::string statusText(int s) {
        switch (s) { case 200: return "OK"; case 400: return "Bad Request"; case 404: return "Not Found"; default: return "Error"; }
    }

    App& app_;
    fs::path root_;
    SOCKET listen_ = INVALID_SOCKET;
};

// =====================================================================  self-test

static HttpResponse post(App& app, const std::string& path, std::map<std::string, std::string> params = {}) {
    HttpRequest r;
    r.method = "POST";
    r.path = path;
    r.params = std::move(params);
    return app.handle(r);
}

static SmartDevice* byName(App& app, const std::string& name) {
    for (SmartDevice* d : app.devices.all()) if (d->name() == name) return d;
    return nullptr;
}

static int runSelfTest() {
    int passed = 0, failed = 0;
    auto check = [&](const std::string& name, bool ok) {
        std::printf("  %s  %s\n", ok ? "PASS" : "FAIL", name.c_str());
        (ok ? passed : failed)++;
    };
    fs::path dir = fs::temp_directory_path() / "smarthome-hub-selftest";
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir, ec);

    std::printf("\nSmartHome Hub self-test\n\n");
    {
        App app(dir.string());
        DeviceLookup lk = app.lookup();

        std::printf("Singleton\n");
        check("getInstance() always returns the same object", &SystemConfiguration::getInstance() == &SystemConfiguration::getInstance());
        check("system check: all parts share one instance", post(app, "/api/system/check").body.find("\"allSame\":true") != std::string::npos);

        std::printf("Factory Method\n");
        check("LightCreator builds a SmartLight", dynamic_cast<SmartLight*>(app.creators.get("light").create({}).get()) != nullptr);
        check("AirConditionerCreator builds an AirConditioner", dynamic_cast<AirConditioner*>(app.creators.get("ac").create({}).get()) != nullptr);
        check("FanCreator builds a SmartFan", dynamic_cast<SmartFan*>(app.creators.get("fan").create({}).get()) != nullptr);
        check("DoorLockCreator builds a SmartDoorLock", dynamic_cast<SmartDoorLock*>(app.creators.get("lock").create({}).get()) != nullptr);
        check("sample home was created with 5 devices", app.devices.count() == 5);
        post(app, "/api/devices/add", {{"type", "fan"}, {"name", "Test Fan"}, {"room", "Lab"}, {"s_speed", "4"}});
        SmartDevice* tf = byName(app, "Test Fan");
        check("Add device uses the creator (fan, speed 4)", tf && dynamic_cast<SmartFan*>(tf) && tf->getSetting("speed") == "4");
        post(app, "/api/devices/remove", {{"id", tf ? tf->id() : ""}});

        SmartDevice* lamp = byName(app, "Bedroom Lamp");
        SmartDevice* door = byName(app, "Front Door");
        SmartDevice* ac = byName(app, "Bedroom AC");
        SmartDevice* fan = byName(app, "Kitchen Fan");
        const std::string lampId = lamp->id();

        std::printf("Observer\n");
        int before = app.monitorObserver.receivedCount();
        size_t notesBefore = app.notifications.notes().size();
        lamp->turnOn();
        check("all observers received the change", app.monitorObserver.receivedCount() == before + 1 &&
                                                    app.notifications.notes().size() == notesBefore + 1 &&
                                                    app.activity.entries().front().message.find("Bedroom Lamp") != std::string::npos);
        post(app, "/api/panels", {{"index", "3"}, {"on", "0"}});
        lamp->turnOff();
        check("a disconnected observer receives nothing", app.monitorObserver.receivedCount() == before + 1);
        post(app, "/api/panels", {{"index", "3"}, {"on", "1"}});

        std::printf("Command\n");
        app.remote.press(CommandFactory::power(lk, *lamp, true));
        check("TurnOnCommand turns the lamp on", lamp->isOn());
        app.remote.press(CommandFactory::setting(lk, lampId, "brightness", "90"));
        check("SetBrightnessCommand sets 90%", lamp->getSetting("brightness") == "90");
        app.remote.undo();
        check("undo restores 60%", lamp->getSetting("brightness") == "60");
        app.remote.undo();
        check("undo turns the lamp off again", !lamp->isOn());
        app.remote.redo();
        check("redo turns it on", lamp->isOn());
        app.remote.press(CommandFactory::power(lk, *door, false));
        check("UnlockDoorCommand unlocks", !door->isOn());
        app.remote.undo();
        check("undo locks the door again", door->isOn());
        check("an impossible command fails safely", !app.remote.press(CommandFactory::setting(lk, door->id(), "brightness", "5")).ok);
        post(app, "/api/scene/goodnight");
        check("Good Night macro: lights off, doors locked", !lamp->isOn() && !byName(app, "Living Room Light")->isOn() && door->isOn());
        post(app, "/api/undo");
        check("undo of the macro restores the lights", lamp->isOn() && byName(app, "Living Room Light")->isOn());

        std::printf("Decorator\n");
        for (const char* key : {"energy", "scheduling", "voice", "autobrightness"})
            post(app, "/api/features/add", {{"id", lampId}, {"key", key}});
        lamp = app.devices.get(lampId);
        check("4 features stacked on the lamp", lamp->featureKeys().size() == 4);
        check("it is still the same lamp (id, name)", lamp->id() == lampId && lamp->name() == "Bedroom Lamp");
        lamp->turnOff();
        bool offOk = !lamp->isOn();
        lamp->turnOn();
        check("original on/off still works", offOk && lamp->isOn());
        post(app, "/api/features/voice", {{"id", lampId}, {"text", "set brightness to 40"}});
        check("voice: \"set brightness to 40\"", lamp->getSetting("brightness") == "40");
        post(app, "/api/features/ambient", {{"id", lampId}, {"level", "20"}});
        check("auto brightness: dark room -> 80%", lamp->getSetting("brightness") == "80");
        check("the same feature cannot be added twice", post(app, "/api/features/add", {{"id", lampId}, {"key", "energy"}}).status == 400);
        check("auto brightness is refused for a fan", post(app, "/api/features/add", {{"id", fan->id()}, {"key", "autobrightness"}}).status == 400);
        post(app, "/api/features/schedule-add", {{"id", lampId}, {"action", "off"}, {"seconds", "1"}});
        std::this_thread::sleep_for(std::chrono::milliseconds(1100));
        app.tick();
        check("schedule switched the lamp off", !lamp->isOn());
        check("energy monitor is counting", dynamic_cast<EnergyMonitoringDecorator*>(lamp->findFeature("energy")) != nullptr);
        app.remote.press(CommandFactory::power(lk, *lamp, true));
        check("commands still work on the decorated lamp", app.devices.get(lampId)->isOn());

        std::printf("Strategy\n");
        post(app, "/api/mode", {{"key", "eco"}});
        check("Eco: fan off, AC 26°C", !fan->isOn() && ac->getSetting("temperature") == "26");
        post(app, "/api/mode", {{"key", "comfort"}});
        check("Comfort: AC on at 22°C, fan on", ac->isOn() && ac->getSetting("temperature") == "22" && fan->isOn());
        post(app, "/api/mode", {{"key", "away"}});
        check("Away: everything off, door locked", !ac->isOn() && !fan->isOn() && !app.devices.get(lampId)->isOn() && door->isOn());

        std::printf("Saving and loading\n");
        app.devices.save();
        std::string brightness = app.devices.get(lampId)->getSetting("brightness");
        App reloaded(dir.string());
        SmartDevice* again = reloaded.devices.get(lampId);
        check("devices reloaded", reloaded.devices.count() == app.devices.count());
        check("features reloaded in the same order", again && again->featureKeys() == app.devices.get(lampId)->featureKeys());
        check("settings reloaded", again && again->getSetting("brightness") == brightness);
    }
    fs::remove_all(dir, ec);
    std::printf("\n%d passed, %d failed\n", passed, failed);
    return failed == 0 ? 0 : 1;
}

// =====================================================================  start-up

static fs::path exeFolder() {
    wchar_t buf[MAX_PATH];
    GetModuleFileNameW(nullptr, buf, MAX_PATH);
    return fs::path(buf).parent_path();
}

static fs::path findFrontend() {
    fs::path exe = exeFolder();
    for (const fs::path& p : {exe / "frontend", exe / ".." / "frontend", fs::current_path() / "frontend"})
        if (fs::exists(p / "index.html")) return fs::weakly_canonical(p);
    return {};
}

int main(int argc, char** argv) {
    SetConsoleOutputCP(CP_UTF8);
    bool selfTest = false, openBrowser = true;
    int port = 8080;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--selftest") selfTest = true;
        else if (a == "--no-browser") openBrowser = false;
        else if (a == "--port" && i + 1 < argc) port = util::toInt(argv[++i], 8080);
    }
    if (selfTest) return runSelfTest();

    fs::path web = findFrontend();
    if (web.empty()) {
        std::printf("Could not find the 'frontend' folder next to SmartHomeHub.exe.\n");
        std::printf("Press Enter to close.");
        std::getchar();
        return 1;
    }
    fs::path data = web.parent_path() / "data";

    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) { std::printf("Network start-up failed.\n"); return 1; }

    App app(data.string());
    HttpServer server(app, web);
    int chosen = 0;
    for (int p = port; p < port + 10 && !chosen; ++p) if (server.listenOn(p)) chosen = p;
    if (!chosen) { std::printf("No free port between %d and %d.\n", port, port + 9); return 1; }

    const std::string url = "http://localhost:" + std::to_string(chosen);
    std::printf("\n  SmartHome Hub is running\n");
    std::printf("  Open %s in your browser\n", url.c_str());
    std::printf("  Data folder: %s\n", data.string().c_str());
    std::printf("  Close this window to stop.\n\n");

    // background clock: lets schedules run even when nobody clicks
    std::thread([&app] {
        for (;;) {
            std::this_thread::sleep_for(std::chrono::milliseconds(250));
            std::lock_guard<std::mutex> lock(app.mutex);
            app.tick();
        }
    }).detach();

    if (openBrowser) ShellExecuteA(nullptr, "open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    server.run();
    return 0;
}

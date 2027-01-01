// Checks the Discord Rich Presence model and client against a fake Discord IPC server.
//
//     g++ -std=c++20 -O2 -Wall -Wextra -Werror -pthread src/discord/model.cpp
//         src/discord/client.cpp src/discord/transport_unix.cpp tests/discord_test.cpp
//         -o /tmp/discord_test && /tmp/discord_test
//     prints: discord_test: ok

#include "../src/discord/client.hpp"
#include "../src/discord/model.hpp"

#include <atomic>
#include <cerrno>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#include <poll.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

using namespace std::chrono_literals;

namespace {

std::atomic<int> g_failed{0};

void check(bool ok, char const* what) {
    if (!ok) {
        std::printf("discord_test: FAILED - %s\n", what);
        g_failed.fetch_add(1);
    }
}

std::size_t codePoints(std::string_view text) {
    std::size_t count = 0;
    for (unsigned char c : text) {
        if ((c & 0xC0u) != 0x80u) ++count;
    }
    return count;
}

// ---------------------------------------------------------------- model

void testModel() {
    using namespace aa::discord;

    check(std::string(kApplicationId) == "1588361429059248231", "the AltFlow application id is set");
    check(handshakePayload() == R"({"v":1,"client_id":"1588361429059248231"})", "the handshake payload is exact");

    check(modeName("ship") == "Ship", "ship mode name");
    check(modeName("ufo") == "UFO", "ufo mode name");
    check(modeName("wave") == "Wave", "wave mode name");
    check(modeName("swing") == "Swing", "swing mode name");
    check(modeName("unknown") == "Cube", "an unknown mode falls back to Cube");

    check(sanitizeText("  Hello\n\t world  ", 128) == "Hello world", "whitespace collapses and trims");
    check(sanitizeText("a\x01" "b", 20) == "ab", "control characters are dropped");
    check(sanitizeText("ok\xFF\xFEyes", 20) == "okyes", "invalid UTF-8 is dropped");
    check(sanitizeText("\xC0\xAF", 20).empty(), "an overlong UTF-8 sequence is dropped");
    check(sanitizeText("anything", 0).empty(), "maxChars 0 gives an empty string");
    check(sanitizeText("abc def", 3) == "abc", "clipping adds no trailing space");
    check(sanitizeText("abc def", 4) == "abc", "no room for space and one more character stops cleanly");

    std::string const emoji = "\xF0\x9F\x98\x80"; // U+1F600, 4 bytes, 1 code point
    std::string many;
    for (int i = 0; i < 200; ++i) many += emoji;
    std::string clipped = sanitizeText(many, 128);
    check(codePoints(clipped) == 128, "clipping counts Unicode code points, not bytes");
    check(clipped.size() == 128 * 4, "clipping never splits a UTF-8 sequence");
    check(sanitizeText("caf\xC3\xA9", 10) == "caf\xC3\xA9", "valid UTF-8 passes through");

    check(jsonEscape("a\"b\\c\n\r\t") == "a\\\"b\\\\c\\n\\r\\t", "JSON quotes, backslashes and whitespace are escaped");
    check(jsonEscape(std::string(1, '\x01')) == "\\u0001", "control characters become JSON unicode escapes");
    check(jsonEscape(std::string(1, '\xFF')) == "\xEF\xBF\xBD", "invalid UTF-8 becomes U+FFFD in JSON");
    check(jsonEscape("caf\xC3\xA9") == "caf\xC3\xA9", "valid UTF-8 passes through JSON escaping");

    // Menu: "Playing AltFlow".
    Activity menu = buildActivity(GameState{}, 1700000000);
    check(menu.name == "AltFlow", "the activity name is AltFlow");
    check(menu.details == "Playing AltFlow", "the menu details say Playing AltFlow");
    check(menu.state == "Main menu", "the menu state says Main menu");
    check(menu.largeImage == "altflow_logo", "the large image uses the AltFlow logo asset");
    check(menu.smallImage == "altflow_icon", "the small image uses the AltFlow icon asset");
    check(menu.largeText == "AltFlow - spam assist for Geometry Dash", "the large image hover text is set");
    check(menu.smallText == "Spam assist for Geometry Dash", "the menu small hover text is set");
    check(menu.largeUrl == "https://altflowgd.netlify.app/", "the large image links to the website");
    check(menu.button1Label == "Get AltFlow" && menu.button1Url == "https://altflowgd.netlify.app/",
          "button one is Get AltFlow");
    check(menu.button2Label == "Join the Discord" && menu.button2Url == "https://discord.gg/GBq4D7sWv",
          "button two is Join the Discord");
    check(menu.startUnix == 1700000000, "the elapsed timer start is kept");

    // In a level, assist idle and active.
    GameState level;
    level.inLevel = true;
    level.levelName = "  Stereo\nMadness  ";
    Activity idle = buildActivity(level, 1700000000);
    check(idle.details == "Playing Geometry Dash with AltFlow", "in-level details mention Geometry Dash and AltFlow");
    check(idle.state == "Stereo Madness", "the level name is cleaned and shown as the state");
    check(idle.smallText == "Assist ready", "idle in-level small hover text");

    level.assistActive = true;
    level.modeKey = "wave";
    level.waveControl = true;
    Activity wave = buildActivity(level, 1700000000);
    check(wave.smallText == "Assist active: Wave (Controllable wave)", "active controllable wave hover text");

    level.modeKey = "ship";
    Activity ship = buildActivity(level, 1700000000);
    check(ship.smallText == "Assist active: Ship", "Controllable wave is not shown for other modes");

    // Empty or one-character level name: Discord wants at least two characters in state.
    GameState unnamed;
    unnamed.inLevel = true;
    unnamed.levelName = "   ";
    check(buildActivity(unnamed, 5).state == "In a level", "an empty level name falls back to In a level");
    unnamed.levelName = "X";
    check(buildActivity(unnamed, 5).state == "In a level", "a one-character level name falls back to In a level");
    unnamed.levelName = "\xC3\xA9"; // one code point, two UTF-8 bytes
    check(buildActivity(unnamed, 5).state == "In a level", "a one-code-point level name falls back too");
    unnamed.levelName = "Ab";
    check(buildActivity(unnamed, 5).state == "Ab", "a two-character level name is kept");
    GameState panelShort;
    panelShort.panelOpen = true;
    panelShort.inLevel = true;
    panelShort.levelName = "X";
    check(buildActivity(panelShort, 5).state == "In a level", "the panel in a level also uses the fallback");

    // Panel open.
    GameState panel;
    panel.panelOpen = true;
    Activity menuPanel = buildActivity(panel, 1700000000);
    check(menuPanel.details == "Using AltFlow settings", "panel details say Using AltFlow settings");
    check(menuPanel.state == "Main menu", "panel in the menu shows Main menu");
    check(menuPanel.smallText == "AltFlow control panel", "panel small hover text");

    panel.inLevel = true;
    panel.levelName = "Dash";
    Activity levelPanel = buildActivity(panel, 1700000000);
    check(levelPanel.details == "Using AltFlow settings", "panel in a level keeps the settings details");
    check(levelPanel.state == "Dash", "panel in a level shows the level name");

    // A very long level name is clipped to the Discord limit.
    GameState longName;
    longName.inLevel = true;
    longName.levelName = std::string(300, 'x');
    Activity clippedName = buildActivity(longName, 1700000000);
    check(clippedName.state.size() == 128, "a long level name is clipped to 128 characters");
    check(menu.details.size() <= 128 && menu.state.size() <= 128, "details and state respect the Discord limits");
    check(menu.button1Label.size() <= 32 && menu.button2Label.size() <= 32, "button labels respect the 32 character limit");
    check(menu.button1Url.size() <= 512 && menu.button2Url.size() <= 512, "button urls respect the 512 character limit");

    // SET_ACTIVITY payload.
    std::string cmd = setActivityCommand(menu, 4242, "n-1");
    check(cmd.find("\"cmd\":\"SET_ACTIVITY\"") != std::string::npos, "the command is SET_ACTIVITY");
    check(cmd.find("\"pid\":4242") != std::string::npos, "the command carries the process id");
    check(cmd.find("\"nonce\":\"n-1\"") != std::string::npos, "the command carries the nonce");
    check(cmd.find("\"name\":\"AltFlow\"") != std::string::npos, "the activity has the custom name AltFlow");
    check(cmd.find("\"type\":0") != std::string::npos, "the activity type is Playing (0)");
    check(cmd.find("\"details\":\"Playing AltFlow\"") != std::string::npos, "the payload has the details");
    check(cmd.find("\"state\":\"Main menu\"") != std::string::npos, "the payload has the state");
    check(cmd.find("\"timestamps\":{\"start\":1700000000}") != std::string::npos, "the payload has the elapsed timer start");
    check(cmd.find("\"large_image\":\"altflow_logo\"") != std::string::npos, "the payload has the large image asset key");
    check(cmd.find("\"large_text\":\"AltFlow - spam assist for Geometry Dash\"") != std::string::npos, "the payload has the large hover text");
    check(cmd.find("\"large_url\":\"https://altflowgd.netlify.app/\"") != std::string::npos, "the payload has the large image URL");
    check(cmd.find("\"small_image\":\"altflow_icon\"") != std::string::npos, "the payload has the small image asset key");
    check(cmd.find("\"small_text\":\"Spam assist for Geometry Dash\"") != std::string::npos, "the payload has the small hover text");
    check(cmd.find("\"label\":\"Get AltFlow\"") != std::string::npos, "the payload has the Get AltFlow button");
    check(cmd.find("\"url\":\"https://altflowgd.netlify.app/\"") != std::string::npos, "the first button opens the website");
    check(cmd.find("\"label\":\"Join the Discord\"") != std::string::npos, "the payload has the Join the Discord button");
    check(cmd.find("\"url\":\"https://discord.gg/GBq4D7sWv\"") != std::string::npos, "the second button opens the Discord invite");
    check(cmd.find("\"buttons\":[") != std::string::npos, "the buttons are an array");
    check(cmd.front() == '{' && cmd.back() == '}', "the SET_ACTIVITY payload is one JSON object");
    std::size_t opens = 0, closes = 0;
    for (char c : cmd) {
        if (c == '{') ++opens;
        if (c == '}') ++closes;
    }
    check(opens == closes, "the SET_ACTIVITY payload braces balance");

    Activity noTimer = menu;
    noTimer.startUnix = 0;
    check(setActivityCommand(noTimer, 1, "n").find("\"timestamps\"") == std::string::npos,
          "a zero start time omits the timer");

    Activity escaped;
    escaped.name = "AltFlow";
    escaped.details = "He said \"hi\"\n\x01";
    escaped.state = "back\\slash";
    std::string escapedCmd = setActivityCommand(escaped, 1, "n");
    check(escapedCmd.find("\"details\":\"He said \\\"hi\\\"\\n\\u0001\"") != std::string::npos,
          "activity text is JSON escaped");
    check(escapedCmd.find("\"state\":\"back\\\\slash\"") != std::string::npos, "backslashes are JSON escaped");

    check(clearActivityCommand(4242, "c-1") ==
              R"({"cmd":"SET_ACTIVITY","args":{"pid":4242,"activity":null},"nonce":"c-1"})",
          "the clear command sets activity to null");
}

// ---------------------------------------------------------------- fake Discord IPC server

struct Frame {
    std::uint32_t opcode = 0;
    std::string payload;
};

std::uint32_t le32(unsigned char const* p) {
    return static_cast<std::uint32_t>(p[0]) | (static_cast<std::uint32_t>(p[1]) << 8) |
           (static_cast<std::uint32_t>(p[2]) << 16) | (static_cast<std::uint32_t>(p[3]) << 24);
}

bool waitReadable(int fd, std::chrono::milliseconds timeout) {
    auto deadline = std::chrono::steady_clock::now() + timeout;
    while (true) {
        auto remaining = std::chrono::duration_cast<std::chrono::milliseconds>(
            deadline - std::chrono::steady_clock::now()).count();
        if (remaining <= 0) return false;
        pollfd item{};
        item.fd = fd;
        item.events = POLLIN;
        int ready = ::poll(&item, 1, static_cast<int>(remaining));
        if (ready > 0) return (item.revents & (POLLIN | POLLHUP | POLLERR)) != 0;
        if (ready < 0 && errno == EINTR) continue;
        if (ready == 0) return false;
        return false;
    }
}

bool recvAll(int fd, void* buffer, std::size_t size, std::chrono::milliseconds timeout) {
    auto* out = static_cast<char*>(buffer);
    std::size_t got = 0;
    while (got < size) {
        if (!waitReadable(fd, timeout)) return false;
        ssize_t n = ::recv(fd, out + got, size - got, 0);
        if (n > 0) got += static_cast<std::size_t>(n);
        else if (n == 0) return false;
        else if (errno == EINTR) continue;
        else if (errno == EAGAIN || errno == EWOULDBLOCK) continue;
        else return false;
    }
    return true;
}

bool readFrame(int fd, Frame& frame, std::chrono::milliseconds timeout) {
    unsigned char header[8];
    if (!recvAll(fd, header, sizeof header, timeout)) return false;
    frame.opcode = le32(header);
    std::uint32_t length = le32(header + 4);
    if (length > 64 * 1024) return false;
    frame.payload.resize(length);
    if (length > 0 && !recvAll(fd, frame.payload.data(), length, timeout)) return false;
    return true;
}

bool sendFrame(int fd, std::uint32_t opcode, std::string_view payload) {
    std::string frame;
    frame.resize(8 + payload.size());
    std::uint32_t len = static_cast<std::uint32_t>(payload.size());
    frame[0] = static_cast<char>(opcode & 0xFFu);
    frame[1] = static_cast<char>((opcode >> 8) & 0xFFu);
    frame[2] = static_cast<char>((opcode >> 16) & 0xFFu);
    frame[3] = static_cast<char>((opcode >> 24) & 0xFFu);
    frame[4] = static_cast<char>(len & 0xFFu);
    frame[5] = static_cast<char>((len >> 8) & 0xFFu);
    frame[6] = static_cast<char>((len >> 16) & 0xFFu);
    frame[7] = static_cast<char>((len >> 24) & 0xFFu);
    if (!payload.empty()) std::memcpy(frame.data() + 8, payload.data(), payload.size());
    std::size_t sent = 0;
    while (sent < frame.size()) {
        int flags = 0;
#ifdef MSG_NOSIGNAL
        flags |= MSG_NOSIGNAL;
#endif
        ssize_t n = ::send(fd, frame.data() + sent, frame.size() - sent, flags);
        if (n > 0) sent += static_cast<std::size_t>(n);
        else if (n < 0 && errno == EINTR) continue;
        else return false;
    }
    return true;
}

int listenUnix(std::string const& path) {
    int fd = ::socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) return -1;
    sockaddr_un address{};
    address.sun_family = AF_UNIX;
    if (path.size() >= sizeof(address.sun_path)) {
        ::close(fd);
        return -1;
    }
    std::memcpy(address.sun_path, path.c_str(), path.size() + 1);
    ::unlink(path.c_str());
    socklen_t length = static_cast<socklen_t>(offsetof(sockaddr_un, sun_path) + path.size() + 1);
    if (::bind(fd, reinterpret_cast<sockaddr const*>(&address), length) != 0 || ::listen(fd, 4) != 0) {
        ::close(fd);
        return -1;
    }
    return fd;
}

int acceptWithTimeout(int listenFd, std::chrono::milliseconds timeout) {
    if (!waitReadable(listenFd, timeout)) return -1;
    return ::accept(listenFd, nullptr, nullptr);
}

std::string makeTempDir(char const* pattern) {
    std::string path(pattern);
    std::vector<char> buffer(path.begin(), path.end());
    buffer.push_back('\0');
    char* made = ::mkdtemp(buffer.data());
    if (!made) return {};
    return std::string(made);
}

void testNoDiscord() {
    using namespace aa::discord;

    std::string dir = makeTempDir("/tmp/aa-discord-empty-XXXXXX");
    check(!dir.empty(), "empty temp dir created");
    if (!dir.empty()) ::setenv("XDG_RUNTIME_DIR", dir.c_str(), 1);

    std::atomic<int> warns{0};
    ClientOptions options;
    options.minUpdateIntervalMs = 30;
    options.reconnectMinMs = 40;
    options.reconnectMaxMs = 120;
    options.handshakeTimeoutMs = 200;
    options.log = [&warns](LogLevel level, std::string const&) {
        if (level == LogLevel::Warn) warns.fetch_add(1);
    };

    Client client(options);
    client.start();
    client.setActivity(buildActivity(GameState{}, 123));
    std::this_thread::sleep_for(220ms);
    check(client.running(), "the client keeps running while Discord is not open");
    check(!client.connected(), "the client is not connected when Discord is not open");
    check(warns.load() == 1, "the missing Discord client is logged once, not in a loop");

    auto started = std::chrono::steady_clock::now();
    client.stop();
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - started).count();
    check(elapsed < 1500, "stop returns quickly when Discord is not open");
    check(!client.running(), "the client is stopped");

    std::error_code ec;
    std::filesystem::remove_all(dir, ec);
}

void testFakeDiscord() {
    using namespace aa::discord;

    std::string dir = makeTempDir("/tmp/aa-discord-test-XXXXXX");
    check(!dir.empty(), "fake Discord temp dir created");
    if (dir.empty()) return;
    std::string socketPath = dir + "/discord-ipc-0";
    ::setenv("XDG_RUNTIME_DIR", dir.c_str(), 1);

    int listenFd = listenUnix(socketPath);
    check(listenFd >= 0, "fake Discord listens on discord-ipc-0");
    if (listenFd < 0) {
        std::error_code ec;
        std::filesystem::remove_all(dir, ec);
        return;
    }

    std::atomic<bool> firstReady{false};
    std::atomic<bool> reconnected{false};
    std::atomic<int> connectedLogs{0};
    std::uint32_t const pid = static_cast<std::uint32_t>(::getpid());

    std::thread server([&] {
        auto const timeout = 3000ms;
        Frame frame;

        int conn = acceptWithTimeout(listenFd, timeout);
        check(conn >= 0, "first Discord connection accepted");
        if (conn < 0) return;

        check(readFrame(conn, frame, 2000ms), "handshake frame arrives");
        check(frame.opcode == 0, "handshake uses opcode 0");
        check(frame.payload.find("\"v\":1") != std::string::npos, "handshake carries RPC version 1");
        check(frame.payload.find("\"client_id\":\"1588361429059248231\"") != std::string::npos,
              "handshake carries the AltFlow application id");
        check(sendFrame(conn, 1, R"({"cmd":"DISPATCH","evt":"READY","data":{"v":1,"user":{"id":"1","username":"tester"}}})"),
              "Discord sends READY");

        check(readFrame(conn, frame, 2000ms), "first SET_ACTIVITY arrives");
        check(frame.opcode == 1, "SET_ACTIVITY uses opcode 1");
        check(frame.payload.find("\"cmd\":\"SET_ACTIVITY\"") != std::string::npos, "command is SET_ACTIVITY");
        check(frame.payload.find("\"pid\":" + std::to_string(pid)) != std::string::npos, "pid is this process");
        check(frame.payload.find("\"details\":\"Playing AltFlow\"") != std::string::npos, "first activity shows Playing AltFlow");
        check(frame.payload.find("\"state\":\"Main menu\"") != std::string::npos, "first activity shows Main menu");
        check(frame.payload.find("\"large_image\":\"altflow_logo\"") != std::string::npos, "large image asset key is sent");
        check(frame.payload.find("\"small_image\":\"altflow_icon\"") != std::string::npos, "small image asset key is sent");
        check(frame.payload.find("\"large_text\":\"AltFlow - spam assist for Geometry Dash\"") != std::string::npos,
              "large hover text is sent");
        check(frame.payload.find("\"label\":\"Get AltFlow\"") != std::string::npos, "Get AltFlow button is sent");
        check(frame.payload.find("\"label\":\"Join the Discord\"") != std::string::npos, "Join the Discord button is sent");
        check(frame.payload.find("\"timestamps\":{\"start\":1700000000}") != std::string::npos, "timer start is sent in seconds");
        check(frame.payload.find("\"nonce\":\"altflow-") != std::string::npos, "the request has a nonce");

        // Server PING must be answered with PONG and the same payload.
        check(sendFrame(conn, 3, R"({"nonce":"ping-test"})"), "Discord sends a PING");
        check(readFrame(conn, frame, 2000ms), "PONG frame arrives");
        check(frame.opcode == 4 && frame.payload == R"({"nonce":"ping-test"})", "PING gets a matching PONG");

        firstReady = true;

        // Wait for the coalesced, throttled update with the in-level state.
        bool sawUpdate = false;
        for (int i = 0; i < 6 && !sawUpdate; ++i) {
            if (!readFrame(conn, frame, 2500ms)) break;
            if (frame.payload.find("\"state\":\"In level test\"") != std::string::npos) {
                sawUpdate = true;
                check(frame.payload.find("\"details\":\"Playing Geometry Dash with AltFlow\"") != std::string::npos,
                      "updated activity shows Geometry Dash with AltFlow");
                check(frame.payload.find("\"small_text\":\"Assist active: Wave (Controllable wave)\"") != std::string::npos,
                      "updated activity shows the active controllable wave hover text");
                check(frame.payload.find("\"buttons\":[") != std::string::npos, "updated activity keeps the buttons");
            }
        }
        check(sawUpdate, "the updated activity reaches Discord");

        // Simulate Discord closing or restarting.
        ::close(conn);

        int conn2 = acceptWithTimeout(listenFd, timeout);
        check(conn2 >= 0, "the client reconnects after Discord closes");
        if (conn2 < 0) return;

        check(readFrame(conn2, frame, 2000ms), "reconnect handshake arrives");
        check(frame.opcode == 0, "reconnect starts with a handshake");
        check(frame.payload.find("\"client_id\":\"1588361429059248231\"") != std::string::npos,
              "reconnect handshake uses the AltFlow application id");
        check(sendFrame(conn2, 1, R"({"cmd":"DISPATCH","evt":"READY","data":{"v":1,"user":{"id":"1","username":"tester"}}})"),
              "Discord sends READY again");

        bool resent = false;
        for (int i = 0; i < 4 && !resent; ++i) {
            if (!readFrame(conn2, frame, 2500ms)) break;
            if (frame.payload.find("\"state\":\"In level test\"") != std::string::npos) resent = true;
        }
        check(resent, "the current activity is sent again after reconnecting");
        reconnected = true;

        // stop() must clear the activity before closing.
        bool sawClear = false;
        for (int i = 0; i < 6 && !sawClear; ++i) {
            if (!readFrame(conn2, frame, 3000ms)) break;
            if (frame.payload.find("\"activity\":null") != std::string::npos) {
                sawClear = true;
                check(frame.payload.find("\"cmd\":\"SET_ACTIVITY\"") != std::string::npos, "clear uses SET_ACTIVITY");
            }
        }
        check(sawClear, "activity is cleared when the client stops");
        ::close(conn2);
    });

    ClientOptions options;
    options.pid = pid;
    options.minUpdateIntervalMs = 80;
    options.reconnectMinMs = 100;
    options.reconnectMaxMs = 400;
    options.handshakeTimeoutMs = 1000;
    options.log = [&connectedLogs](LogLevel level, std::string const& text) {
        if (level == LogLevel::Info && text.find("connected") != std::string::npos) connectedLogs.fetch_add(1);
    };

    Client client(options);
    client.start();
    client.setActivity(buildActivity(GameState{}, 1700000000));

    auto deadline = std::chrono::steady_clock::now() + 4s;
    while (!firstReady.load() && std::chrono::steady_clock::now() < deadline) std::this_thread::sleep_for(10ms);
    check(firstReady.load(), "client completed the first handshake and update");
    check(client.connected(), "client reports connected after READY");

    // Three rapid changes: the worker coalesces them and sends only the last one.
    GameState first;
    first.inLevel = true;
    first.levelName = "First";
    client.setActivity(buildActivity(first, 1700000000));

    GameState second;
    second.inLevel = true;
    second.levelName = "Second";
    client.setActivity(buildActivity(second, 1700000000));

    GameState finalState;
    finalState.inLevel = true;
    finalState.levelName = "In level test";
    finalState.modeKey = "wave";
    finalState.assistActive = true;
    finalState.waveControl = true;
    client.setActivity(buildActivity(finalState, 1700000000));

    deadline = std::chrono::steady_clock::now() + 6s;
    while (!reconnected.load() && std::chrono::steady_clock::now() < deadline) std::this_thread::sleep_for(10ms);
    check(reconnected.load(), "client reconnected and resent its activity");

    auto stopStarted = std::chrono::steady_clock::now();
    client.stop();
    auto stopMs = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - stopStarted).count();
    check(stopMs < 1500, "stop returns promptly");
    check(!client.connected(), "client reports disconnected after stop");
    check(!client.running(), "client reports stopped after stop");
    check(connectedLogs.load() >= 2, "each READY is logged as connected");

    server.join();
    ::close(listenFd);
    std::error_code ec;
    std::filesystem::remove_all(dir, ec);
}

} // namespace

int main() {
    testModel();
    testNoDiscord();
    testFakeDiscord();

    if (g_failed.load() != 0) {
        std::printf("discord_test: %d failed\n", g_failed.load());
        return 1;
    }
    std::printf("discord_test: ok\n");
    return 0;
}

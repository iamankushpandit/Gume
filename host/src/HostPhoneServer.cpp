// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* See HostPhoneServer.h. HTTP/1.1 just far enough for one page, a redirect
 * and a WebSocket upgrade; SHA-1 and base64 only for the handshake. */
#include "HostPhoneServer.h"

#include "HostPhonePage.h"

#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <atomic>
#include <cerrno>
#include <strings.h>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <deque>
#include <mutex>
#include <thread>
#include <vector>

namespace HostPhoneServer {
namespace {

/* -- SHA-1 and base64, for Sec-WebSocket-Accept --------------------------- */

uint32_t rol(uint32_t v, int n) { return v << n | v >> (32 - n); }

void sha1(const std::string& in, uint8_t out[20]) {
    uint32_t h[5] = {0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0};
    std::string m = in;
    const uint64_t bits = static_cast<uint64_t>(in.size()) * 8;
    m.push_back(static_cast<char>(0x80));
    while (m.size() % 64 != 56) m.push_back('\0');
    for (int i = 7; i >= 0; --i) m.push_back(static_cast<char>(bits >> (8 * i)));
    for (size_t off = 0; off < m.size(); off += 64) {
        uint32_t w[80];
        for (int i = 0; i < 16; ++i) {
            const auto* p = reinterpret_cast<const uint8_t*>(m.data() + off + 4 * i);
            w[i] = static_cast<uint32_t>(p[0]) << 24 | p[1] << 16 | p[2] << 8 | p[3];
        }
        for (int i = 16; i < 80; ++i) w[i] = rol(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
        uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4];
        for (int i = 0; i < 80; ++i) {
            uint32_t f, k;
            if (i < 20) { f = (b & c) | (~b & d); k = 0x5A827999; }
            else if (i < 40) { f = b ^ c ^ d; k = 0x6ED9EBA1; }
            else if (i < 60) { f = (b & c) | (b & d) | (c & d); k = 0x8F1BBCDC; }
            else { f = b ^ c ^ d; k = 0xCA62C1D6; }
            const uint32_t t = rol(a, 5) + f + e + k + w[i];
            e = d; d = c; c = rol(b, 30); b = a; a = t;
        }
        h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e;
    }
    for (int i = 0; i < 5; ++i) {
        for (int j = 0; j < 4; ++j) out[4 * i + j] = static_cast<uint8_t>(h[i] >> (24 - 8 * j));
    }
}

std::string base64(const uint8_t* p, size_t n) {
    static const char* T = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string r;
    for (size_t i = 0; i < n; i += 3) {
        const uint32_t v = static_cast<uint32_t>(p[i]) << 16 | (i + 1 < n ? p[i + 1] << 8 : 0) |
                           (i + 2 < n ? p[i + 2] : 0);
        r += T[v >> 18 & 63];
        r += T[v >> 12 & 63];
        r += i + 1 < n ? T[v >> 6 & 63] : '=';
        r += i + 2 < n ? T[v & 63] : '=';
    }
    return r;
}

/* -- Connections ----------------------------------------------------------- */

struct Conn {
    int fd = -1;
    int id = 0;
    bool ws = false;
    std::string in, out;
    bool closeAfterWrite = false;
    bool left = false;                // the phone closed it, and did not only fall silent
    uint32_t heardMs = 0, askedMs = 0;
};

/* A phone that runs out of battery or range closes nothing, and TCP finds it
 * out after a quarter of an hour, with the lead of the group games in its
 * hands all that time (issue 355). So every open page is asked for a sign of
 * life, which a browser gives by itself, and one that gave none for SILENT_MS
 * is closed here. */
constexpr uint32_t ASK_EVERY_MS = 6000;
constexpr uint32_t SILENT_MS = 22000;

std::mutex lock;                      // guards everything below
std::deque<Event> events;
std::vector<Conn> conns;
std::string home = "/";
std::vector<std::pair<std::string, std::pair<std::string, std::string>>> files;   // path, type, body
int listenFd = -1;
int boundPort = 0;
int nextId = 1;
int wakePipe[2] = {-1, -1};
std::atomic<bool> stopping{false};
std::thread worker;
const auto epoch = std::chrono::steady_clock::now();

void push(Event::Kind kind, int conn, std::string text = std::string()) {
    Event e;
    e.kind = kind;
    e.conn = conn;
    e.atMs = nowMs();
    e.text = std::move(text);
    events.push_back(std::move(e));
}

std::string frame(const std::string& text, uint8_t opcode = 0x1) {
    std::string f;
    f.push_back(static_cast<char>(0x80 | opcode));
    if (text.size() < 126) {
        f.push_back(static_cast<char>(text.size()));
    } else {
        f.push_back(126);
        f.push_back(static_cast<char>(text.size() >> 8));
        f.push_back(static_cast<char>(text.size() & 0xff));
    }
    return f + text;
}

std::string header(const std::string& req, const char* name) {
    const size_t len = std::strlen(name);
    size_t pos = 0;
    while ((pos = req.find("\r\n", pos)) != std::string::npos) {
        pos += 2;
        if (req.size() - pos > len && strncasecmp(req.c_str() + pos, name, len) == 0 && req[pos + len] == ':') {
            size_t v = pos + len + 1;
            while (v < req.size() && req[v] == ' ') ++v;
            const size_t end = req.find("\r\n", v);
            return req.substr(v, end == std::string::npos ? std::string::npos : end - v);
        }
    }
    return std::string();
}

const std::pair<std::string, std::string>* fileAt(const std::string& path) {
    for (const auto& f : files) {
        if (f.first == path) return &f.second;
    }
    return nullptr;
}

/* A complete request is in c.in: answer it. */
void answerHttp(Conn& c, const std::string& req) {
    const size_t sp1 = req.find(' '), sp2 = req.find(' ', sp1 + 1);
    const std::string method = req.substr(0, sp1);
    const std::string path = sp1 == std::string::npos ? "/" : req.substr(sp1 + 1, sp2 - sp1 - 1);
    const std::string key = header(req, "Sec-WebSocket-Key");
    if (method == "GET" && path == "/ws" && !key.empty()) {
        c.out += "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
                 "Sec-WebSocket-Accept: " + acceptFor(key) + "\r\n\r\n";
        c.ws = true;
        push(Event::Open, c.id);
        return;
    }
    if (method == "GET" && (path == "/" || path.rfind("/?", 0) == 0)) {
        const std::string body = PAGE;
        c.out += "HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\nCache-Control: no-store\r\n"
                 "Content-Length: " + std::to_string(body.size()) + "\r\nConnection: close\r\n\r\n" + body;
    } else if (const std::pair<std::string, std::string>* f = fileAt(path)) {
        c.out += "HTTP/1.1 200 OK\r\nContent-Type: " + f->first + "\r\nCache-Control: max-age=3600\r\n"
                 "Content-Length: " + std::to_string(f->second.size()) + "\r\nConnection: close\r\n\r\n" + f->second;
    } else {
        /* Everything else, the phones' connectivity checks included, is sent to
         * the page: that is the captive portal. */
        c.out += "HTTP/1.1 302 Found\r\nLocation: " + home + "\r\nCache-Control: no-store\r\n"
                 "Content-Length: 0\r\nConnection: close\r\n\r\n";
    }
    c.closeAfterWrite = true;
}

/* WebSocket frames in c.in. False when the connection must close. */
bool readFrames(Conn& c) {
    while (c.in.size() >= 2) {
        const auto* p = reinterpret_cast<const uint8_t*>(c.in.data());
        const uint8_t opcode = p[0] & 0x0f;
        const bool fin = (p[0] & 0x80) != 0;
        const bool masked = (p[1] & 0x80) != 0;
        size_t len = p[1] & 0x7f, at = 2;
        if (!masked || !fin) return false;
        if (len == 126) {
            if (c.in.size() < 4) return true;
            len = static_cast<size_t>(p[2]) << 8 | p[3];
            at = 4;
        } else if (len == 127) {
            return false;
        }
        if (len > static_cast<size_t>(MAX_MESSAGE)) return false;
        if (c.in.size() < at + 4 + len) return true;
        const uint8_t* mask = p + at;
        std::string payload(len, '\0');
        for (size_t i = 0; i < len; ++i) payload[i] = static_cast<char>(p[at + 4 + i] ^ mask[i % 4]);
        c.in.erase(0, at + 4 + len);
        if (opcode == 0x8) {
            c.left = true;
            return false;
        }
        if (opcode == 0x9) {
            c.out += frame(payload, 0xA);
        } else if (opcode == 0x1) {
            push(Event::Text, c.id, std::move(payload));
        } else if (opcode != 0xA) {
            return false;
        }
    }
    return true;
}

void closeConn(size_t i) {
    Conn& c = conns[i];
    if (c.ws) push(Event::Close, c.id, c.left ? "left" : "");
    ::close(c.fd);
    conns.erase(conns.begin() + static_cast<long>(i));
}

void serve() {
    while (!stopping) {
        std::vector<pollfd> fds;
        {
            std::lock_guard<std::mutex> g(lock);
            fds.push_back({listenFd, POLLIN, 0});
            fds.push_back({wakePipe[0], POLLIN, 0});
            for (const Conn& c : conns) {
                fds.push_back({c.fd, static_cast<short>(POLLIN | (c.out.empty() ? 0 : POLLOUT)), 0});
            }
        }
        if (::poll(fds.data(), fds.size(), 1000) < 0) continue;
        if (fds[1].revents & POLLIN) {
            char drain[64];
            while (::read(wakePipe[0], drain, sizeof drain) > 0) {}
        }
        std::lock_guard<std::mutex> g(lock);
        if (fds[0].revents & POLLIN) {
            sockaddr_in peer{};
            socklen_t peerLen = sizeof peer;
            const int fd = ::accept4(listenFd, reinterpret_cast<sockaddr*>(&peer), &peerLen, SOCK_CLOEXEC);
            if (fd >= 0) {
                /* A phone in the room, or nobody: see inRoom(). */
                if (peer.sin_family != AF_INET || !inRoom(ntohl(peer.sin_addr.s_addr))
                    || static_cast<int>(conns.size()) >= MAX_CONNECTIONS) {
                    ::close(fd);
                } else {
                    ::fcntl(fd, F_SETFL, ::fcntl(fd, F_GETFL) | O_NONBLOCK);
                    const int one = 1;
                    ::setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof one);
                    Conn c;
                    c.fd = fd;
                    c.id = nextId++;
                    c.heardMs = c.askedMs = nowMs();
                    conns.push_back(std::move(c));
                }
            }
        }
        for (size_t f = 2; f < fds.size(); ++f) {
            size_t i = 0;
            while (i < conns.size() && conns[i].fd != fds[f].fd) ++i;
            if (i == conns.size()) continue;
            Conn& c = conns[i];
            bool keep = true;
            if (fds[f].revents & (POLLERR | POLLHUP | POLLNVAL)) keep = false;
            if (keep && (fds[f].revents & POLLIN)) {
                char buf[2048];
                const ssize_t n = ::read(c.fd, buf, sizeof buf);
                if (n <= 0) {
                    keep = false;
                } else {
                    c.heardMs = nowMs();
                    c.in.append(buf, static_cast<size_t>(n));
                    if (c.ws) {
                        keep = readFrames(c);
                    } else if (c.in.size() > 8192) {
                        keep = false;
                    } else {
                        const size_t end = c.in.find("\r\n\r\n");
                        if (end != std::string::npos) {
                            const std::string req = c.in.substr(0, end + 2);
                            c.in.erase(0, end + 4);
                            answerHttp(c, req);
                        }
                    }
                }
            }
            if (keep && !c.out.empty()) {
                const ssize_t n = ::write(c.fd, c.out.data(), c.out.size());
                if (n > 0) c.out.erase(0, static_cast<size_t>(n));
                if (n > 0 && !c.ws) c.heardMs = nowMs();   // a page still being fetched
                if (n < 0 && errno != EAGAIN) keep = false;
                if (c.out.empty() && c.closeAfterWrite) keep = false;
            }
            if (!keep) closeConn(i);
        }
        const uint32_t t = nowMs();
        for (size_t i = conns.size(); i-- > 0;) {
            Conn& c = conns[i];
            if (t - c.heardMs >= SILENT_MS) {
                closeConn(i);
            } else if (c.ws && t - c.askedMs >= ASK_EVERY_MS) {
                c.askedMs = t;
                c.out += frame(std::string(), 0x9);
            }
        }
    }
}

void wake() {
    if (wakePipe[1] >= 0) {
        const char b = 1;
        (void)!::write(wakePipe[1], &b, 1);
    }
}

}   // namespace

uint32_t nowMs() {
    return static_cast<uint32_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - epoch).count());
}

std::string acceptFor(const std::string& key) {
    uint8_t digest[20];
    sha1(key + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11", digest);
    return base64(digest, sizeof digest);
}

bool start(int p) {
    if (listenFd >= 0) return true;
    /* Close on exec: the hotspot script starts hostapd and dnsmasq, which
     * outlive Braino and would hold the port against its restart. */
    const int fd = ::socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (fd < 0) return false;
    const int one = 1;
    ::setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_port = htons(static_cast<uint16_t>(p));
    a.sin_addr.s_addr = htonl(INADDR_ANY);
    if (::bind(fd, reinterpret_cast<sockaddr*>(&a), sizeof a) != 0 || ::listen(fd, 8) != 0) {
        std::printf("[phones] cannot listen on port %d: %s\n", p, std::strerror(errno));
        std::fflush(stdout);
        ::close(fd);
        return false;
    }
    if (::pipe(wakePipe) == 0) {
        ::fcntl(wakePipe[0], F_SETFL, O_NONBLOCK);
        ::fcntl(wakePipe[1], F_SETFL, O_NONBLOCK);
    }
    listenFd = fd;
    boundPort = p;
    stopping = false;
    worker = std::thread(serve);
    std::printf("[phones] serving the controller page on port %d\n", p);
    std::fflush(stdout);
    return true;
}

void stop() {
    if (listenFd < 0) return;
    stopping = true;
    wake();
    if (worker.joinable()) worker.join();
    std::lock_guard<std::mutex> g(lock);
    for (Conn& c : conns) ::close(c.fd);
    conns.clear();
    ::close(listenFd);
    listenFd = -1;
    for (int& f : wakePipe) {
        if (f >= 0) ::close(f);
        f = -1;
    }
}

bool running() { return listenFd >= 0; }
int port() { return boundPort; }

void addFile(const std::string& path, const std::string& type, const std::string& body) {
    std::lock_guard<std::mutex> g(lock);
    for (auto& f : files) {
        if (f.first == path) {
            f.second = {type, body};
            return;
        }
    }
    files.push_back({path, {type, body}});
}

void setHome(const std::string& url) {
    std::lock_guard<std::mutex> g(lock);
    home = url;
}

bool next(Event& out) {
    std::lock_guard<std::mutex> g(lock);
    if (events.empty()) return false;
    out = std::move(events.front());
    events.pop_front();
    return true;
}

void send(int conn, const std::string& text) {
    {
        std::lock_guard<std::mutex> g(lock);
        for (Conn& c : conns) {
            if (c.id == conn && c.ws) c.out += frame(text);
        }
    }
    wake();
}

void sendAll(const std::string& text) {
    {
        std::lock_guard<std::mutex> g(lock);
        for (Conn& c : conns) {
            if (c.ws) c.out += frame(text);
        }
    }
    wake();
}

}   // namespace HostPhoneServer

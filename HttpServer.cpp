#include "HttpServer.hpp"

#include <cstring>
#include <exception>
#include <iostream>
#include <stdexcept>

#ifdef _WIN32
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <winsock2.h>
#  include <ws2tcpip.h>
using socket_t = SOCKET;
static void closeSocket(socket_t s) { closesocket(s); }
#else
#  include <arpa/inet.h>
#  include <netinet/in.h>
#  include <sys/socket.h>
#  include <unistd.h>
using socket_t = int;
static constexpr socket_t INVALID_SOCKET = -1;
static void closeSocket(socket_t s) { close(s); }
#endif

namespace ensab {

// ---------- Utilitaires d'URL ----------

namespace {
int hexValue(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}
} // namespace

std::string urlDecode(std::string_view s) {
    std::string out;
    out.reserve(s.size());
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '+') {
            out += ' ';
        } else if (s[i] == '%' && i + 2 < s.size() && hexValue(s[i + 1]) >= 0 && hexValue(s[i + 2]) >= 0) {
            out += static_cast<char>(hexValue(s[i + 1]) * 16 + hexValue(s[i + 2]));
            i += 2;
        } else {
            out += s[i];
        }
    }
    return out;
}

std::string urlEncode(std::string_view s) {
    static const char* hex = "0123456789ABCDEF";
    std::string out;
    for (unsigned char c : s) {
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
            c == '-' || c == '_' || c == '.') {
            out += static_cast<char>(c);
        } else if (c == ' ') {
            out += '+';
        } else {
            out += '%';
            out += hex[c >> 4];
            out += hex[c & 15];
        }
    }
    return out;
}

Params parseUrlEncoded(std::string_view s) {
    Params params;
    while (!s.empty()) {
        const std::size_t amp = s.find('&');
        const std::string_view pair = s.substr(0, amp);
        const std::size_t eq = pair.find('=');
        if (eq != std::string_view::npos)
            params[urlDecode(pair.substr(0, eq))] = urlDecode(pair.substr(eq + 1));
        else if (!pair.empty())
            params[urlDecode(pair)] = "";
        if (amp == std::string_view::npos)
            break;
        s.remove_prefix(amp + 1);
    }
    return params;
}

std::string HttpRequest::get(const std::string& key) const {
    auto it = query.find(key);
    if (it != query.end())
        return it->second;
    it = form.find(key);
    return it != form.end() ? it->second : std::string();
}

HttpResponse HttpResponse::redirect(const std::string& to) {
    HttpResponse r;
    r.status = 303;
    r.location = to;
    return r;
}

HttpResponse HttpResponse::notFound(const std::string& html) {
    HttpResponse r;
    r.status = 404;
    r.body = html;
    return r;
}

// ---------- Serveur ----------

HttpServer::HttpServer(Handler handler)
    : handler_(std::move(handler)), listener_(static_cast<std::uintptr_t>(INVALID_SOCKET)) {
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) // démarre le réseau de Windows
        throw std::runtime_error("Impossible d'initialiser Winsock");
#endif
}

HttpServer::~HttpServer() {
    if (listening_)
        closeSocket(static_cast<socket_t>(listener_));
#ifdef _WIN32
    WSACleanup();
#endif
}

int HttpServer::listen(int first, int last) {
    // 1. Créer la « prise » réseau.
    socket_t s = socket(AF_INET, SOCK_STREAM, 0);
    if (s == INVALID_SOCKET)
        return -1;
    int yes = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&yes), sizeof yes);

    // 2. La brancher sur 127.0.0.1 et sur le premier port libre.
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    for (int port = first; port <= last; ++port) {
        addr.sin_port = htons(static_cast<unsigned short>(port));
        if (bind(s, reinterpret_cast<sockaddr*>(&addr), sizeof addr) == 0 && ::listen(s, 16) == 0) { // 3. écouter
            listener_ = static_cast<std::uintptr_t>(s);
            listening_ = true;
            return port;
        }
    }
    closeSocket(s);
    return -1;
}

void HttpServer::serveForever() {
    for (;;) {
        // 4. Attendre qu'un navigateur se connecte.
        socket_t client = accept(static_cast<socket_t>(listener_), nullptr, nullptr);
        if (client == INVALID_SOCKET)
            continue;
        handleClient(static_cast<std::uintptr_t>(client));
        closeSocket(client);
    }
}

namespace {

void sendAll(socket_t s, const std::string& data) {
    std::size_t sent = 0;
    while (sent < data.size()) {
        const int k = static_cast<int>(send(s, data.data() + sent, static_cast<int>(data.size() - sent), 0));
        if (k <= 0)
            return;
        sent += static_cast<std::size_t>(k);
    }
}

const char* statusText(int status) {
    switch (status) {
    case 200: return "200 OK";
    case 303: return "303 See Other";
    case 400: return "400 Bad Request";
    case 404: return "404 Not Found";
    case 413: return "413 Payload Too Large";
    default: return "500 Internal Server Error";
    }
}

} // namespace

void HttpServer::handleClient(std::uintptr_t clientHandle) {
    const socket_t client = static_cast<socket_t>(clientHandle);
    constexpr std::size_t kMaxRequest = 256 * 1024;

    // 5. Lire la demande : en-têtes jusqu'à la ligne vide, puis le corps (POST).
    std::string raw;
    char buf[8192];
    std::size_t headerEnd = std::string::npos, contentLength = 0;
    while (raw.size() < kMaxRequest) {
        const int k = static_cast<int>(recv(client, buf, sizeof buf, 0));
        if (k <= 0)
            break;
        raw.append(buf, static_cast<std::size_t>(k));
        if (headerEnd == std::string::npos) {
            headerEnd = raw.find("\r\n\r\n");
            if (headerEnd != std::string::npos) {
                // Recherche de « Content-Length: » sans tenir compte des majuscules.
                std::string lower = raw.substr(0, headerEnd);
                for (char& c : lower)
                    c = static_cast<char>(c >= 'A' && c <= 'Z' ? c + 32 : c);
                const std::size_t pos = lower.find("content-length:");
                if (pos != std::string::npos)
                    contentLength = std::strtoul(lower.c_str() + pos + 15, nullptr, 10);
            }
        }
        if (headerEnd != std::string::npos && raw.size() >= headerEnd + 4 + contentLength)
            break;
    }
    if (headerEnd == std::string::npos)
        return;

    HttpResponse response;
    try {
        if (contentLength > kMaxRequest) {
            response.status = 413;
            response.body = "Demande trop grande";
        } else {
            // 6. Découper « GET /doc?id=3 HTTP/1.1 ».
            HttpRequest req;
            const std::size_t lineEnd = raw.find("\r\n");
            const std::string line = raw.substr(0, lineEnd);
            const std::size_t sp1 = line.find(' '), sp2 = line.find(' ', sp1 + 1);
            req.method = line.substr(0, sp1);
            std::string target = sp1 == std::string::npos ? "/" : line.substr(sp1 + 1, sp2 - sp1 - 1);
            const std::size_t qm = target.find('?');
            req.path = target.substr(0, qm);
            if (qm != std::string::npos)
                req.query = parseUrlEncoded(std::string_view(target).substr(qm + 1));
            if (req.method == "POST")
                req.form = parseUrlEncoded(std::string_view(raw).substr(headerEnd + 4, contentLength));
            // 7. Fabriquer la page.
            response = handler_(req);
        }
    } catch (const std::exception& e) {
        std::cerr << "Erreur pendant une requête : " << e.what() << "\n";
        response = HttpResponse{};
        response.status = 500;
        response.contentType = "text/plain; charset=utf-8";
        response.body = std::string("Erreur interne : ") + e.what();
    }

    // 8. Envoyer la réponse.
    std::string head = std::string("HTTP/1.1 ") + statusText(response.status) + "\r\n";
    if (!response.location.empty())
        head += "Location: " + response.location + "\r\n";
    head += "Content-Type: " + response.contentType + "\r\n";
    head += "Content-Length: " + std::to_string(response.body.size()) + "\r\n";
    head += "Cache-Control: no-store\r\nConnection: close\r\n\r\n";
    sendAll(client, head);
    sendAll(client, response.body);
}

} // namespace ensab

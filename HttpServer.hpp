// HttpServer.hpp — Mini serveur web (HTTP/1.1) écrit avec les sockets du système.
//
// Windows : Winsock (winsock2.h, bibliothèque ws2_32). Linux / Mac : sys/socket.h.
// Le serveur n'écoute que sur 127.0.0.1 : le site n'est visible que sur cet ordinateur.
//
// Fonctionnement : le navigateur envoie une demande en texte
//     GET /?q=stage+data HTTP/1.1
// le serveur la découpe (méthode, chemin, paramètres), appelle la fonction
// « handler » qui fabrique la page HTML, puis renvoie une réponse en texte
//     HTTP/1.1 200 OK
//     Content-Type: text/html; charset=utf-8
//     (ligne vide)
//     <!doctype html>...
#pragma once

#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <string_view>

namespace ensab {

using Params = std::map<std::string, std::string>;

struct HttpRequest {
    std::string method; // "GET" ou "POST"
    std::string path;   // "/doc"
    Params query;       // paramètres de l'adresse : ?id=12&q=stage
    Params form;        // champs d'un formulaire envoyé en POST

    std::string get(const std::string& key) const; // cherche dans query puis form
};

struct HttpResponse {
    int status = 200;
    std::string contentType = "text/html; charset=utf-8";
    std::string body;
    std::string location; // pour une redirection (303)

    static HttpResponse redirect(const std::string& to);
    static HttpResponse notFound(const std::string& html);
};

/// "stage+data%20%C3%A9t%C3%A9" -> "stage data été"
std::string urlDecode(std::string_view s);
/// "stage été" -> "stage+%C3%A9t%C3%A9"
std::string urlEncode(std::string_view s);
/// "a=1&b=deux" -> {a: 1, b: deux}
Params parseUrlEncoded(std::string_view s);

class HttpServer {
public:
    using Handler = std::function<HttpResponse(const HttpRequest&)>;

    explicit HttpServer(Handler handler);
    ~HttpServer();
    HttpServer(const HttpServer&) = delete;
    HttpServer& operator=(const HttpServer&) = delete;

    /// Ouvre le premier port libre entre `first` et `last`. Renvoie le port, ou -1.
    int listen(int first, int last);

    /// Boucle infinie : accepter un navigateur, répondre, recommencer.
    void serveForever();

private:
    Handler handler_;
    std::uintptr_t listener_;
    bool listening_ = false;

    void handleClient(std::uintptr_t client);
};

} // namespace ensab

// main.cpp — ENSAB Student : le moteur de recherche des étudiants de l'ENSA Berrechid.
//
// Lance le serveur web local puis ouvre le navigateur sur http://127.0.0.1:8080/
// Options :  --db fichier.db   --port 8080   --taille 5000   --sans-navigateur
#include <cstdlib>
#include <iostream>
#include <string>

#ifdef _WIN32
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <winsock2.h>
#  include <windows.h>
#endif

#include "HttpServer.hpp"
#include "SearchEngine.hpp"
#include "Site.hpp"

int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8); // affichage des accents dans le terminal
#endif
    std::string dbPath = "ensab_student.db";
    int port = 8080;
    std::size_t defaultSize = 5000;
    bool openBrowser = true;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--db" && i + 1 < argc) dbPath = argv[++i];
        else if (arg == "--port" && i + 1 < argc) port = std::atoi(argv[++i]);
        else if (arg == "--taille" && i + 1 < argc) defaultSize = std::strtoul(argv[++i], nullptr, 10);
        else if (arg == "--sans-navigateur") openBrowser = false;
    }

    std::cout << "=== ENSAB Student : la plateforme des étudiants de l'ENSA Berrechid ===\n\n";
    try {
        ensab::SearchEngine engine(dbPath, defaultSize);
        ensab::Site site(engine);
        ensab::HttpServer server([&site](const ensab::HttpRequest& req) { return site.handle(req); });

        const int bound = server.listen(port, port + 19);
        if (bound < 0) {
            std::cerr << "Aucun port libre entre " << port << " et " << port + 19 << ".\n";
            return 1;
        }
        const std::string url = "http://127.0.0.1:" + std::to_string(bound) + "/";
        std::cout << "\n>>> Site prêt : " << url << "\n"
                  << ">>> Laisse ce terminal ouvert. Pour arrêter : Ctrl+C (ou l'icône poubelle du terminal).\n\n"
                  << std::flush;
#ifdef _WIN32
        if (openBrowser)
            std::system(("start \"\" \"" + url + "\"").c_str()); // ouvre le navigateur par défaut
#else
        (void)openBrowser;
#endif
        server.serveForever();
    } catch (const std::exception& e) {
        std::cerr << "Erreur : " << e.what() << "\n";
        return 1;
    }
    return 0;
}

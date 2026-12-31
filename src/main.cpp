#include <cstddef>
#include <exception>
#include <iomanip>
#include <iostream>
#include <limits>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "sensor/StorageEngine.hpp"

namespace {

void printSeparator() {
    std::cout << "------------------------------------------------------------\n";
}

void printSensor(const sensor::SensorRecord& record) {
    std::cout << "ID          : " << record.id << '\n'
              << "Nom         : " << record.name << '\n'
              << "Localisation: " << record.location << '\n'
              << "Type        : " << record.type << '\n'
              << "Mesure      : speed=" << record.measurement.speed
              << " km/h, flow=" << record.measurement.flow
              << " m3/h, occupancy=" << record.measurement.occupancy << " %\n"
              << "Etat        : " << (record.active ? "actif" : "inactif") << '\n';
}

std::string trim(const std::string& value) {
    const std::size_t first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return "";
    }
    const std::size_t last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

bool readLine(const std::string& prompt, std::string& out) {
    std::cout << prompt;
    if (!std::getline(std::cin, out)) {
        return false;
    }
    out = trim(out);
    return true;
}

std::optional<int> parseInt(const std::string& text) {
    std::istringstream stream(text);
    int value = 0;
    char extra = '\0';
    if (!(stream >> value) || (stream >> extra)) {
        return std::nullopt;
    }
    return value;
}

std::optional<double> parseDouble(const std::string& text) {
    std::istringstream stream(text);
    double value = 0.0;
    char extra = '\0';
    if (!(stream >> value) || (stream >> extra)) {
        return std::nullopt;
    }
    return value;
}

std::optional<int> askInt(const std::string& prompt) {
    std::string line;
    if (!readLine(prompt, line)) {
        return std::nullopt;
    }
    const auto value = parseInt(line);
    if (!value.has_value()) {
        std::cout << "Saisie invalide : un entier est attendu.\n";
    }
    return value;
}

std::optional<double> askDouble(const std::string& prompt) {
    std::string line;
    if (!readLine(prompt, line)) {
        return std::nullopt;
    }
    const auto value = parseDouble(line);
    if (!value.has_value()) {
        std::cout << "Saisie invalide : un nombre est attendu.\n";
    }
    return value;
}

std::optional<bool> askBool(const std::string& prompt) {
    std::string line;
    if (!readLine(prompt, line)) {
        return std::nullopt;
    }
    if (line == "1" || line == "oui" || line == "OUI" || line == "o" || line == "O") {
        return true;
    }
    if (line == "0" || line == "non" || line == "NON" || line == "n" || line == "N") {
        return false;
    }
    std::cout << "Saisie invalide : repondez par 1/0, oui/non ou o/n.\n";
    return std::nullopt;
}

std::optional<sensor::SensorRecord> askRecord(int id) {
    std::string name;
    std::string location;
    std::string type;
    if (!readLine("Nom : ", name) || !readLine("Localisation : ", location) || !readLine("Type : ", type)) {
        return std::nullopt;
    }

    if (name.empty() || location.empty() || type.empty()) {
        std::cout << "Saisie invalide : nom, localisation et type ne doivent pas etre vides.\n";
        return std::nullopt;
    }

    const auto speed = askDouble("Mesure - speed (km/h) : ");
    if (!speed.has_value()) return std::nullopt;
    const auto flow = askDouble("Mesure - flow (m3/h) : ");
    if (!flow.has_value()) return std::nullopt;
    const auto occupancy = askDouble("Mesure - occupancy (%) : ");
    if (!occupancy.has_value()) return std::nullopt;
    const auto active = askBool("Etat actif ? (1=actif, 0=inactif) : ");
    if (!active.has_value()) return std::nullopt;

    sensor::SensorRecord record;
    record.id = id;
    record.name = name;
    record.location = location;
    record.type = type;
    record.measurement = sensor::SensorData{*speed, *flow, *occupancy};
    record.active = *active;

    if (!record.isValid()) {
        std::cout << "Mesure invalide : speed [0,400], flow [0,10000], occupancy [0,100], valeurs finies.\n";
        return std::nullopt;
    }
    return record;
}

void showMenu() {
    printSeparator();
    std::cout << "Plateforme de supervision des capteurs\n";
    std::cout << "1. Ajouter un capteur\n";
    std::cout << "2. Supprimer un capteur\n";
    std::cout << "3. Modifier un capteur\n";
    std::cout << "4. Rechercher un capteur par ID\n";
    std::cout << "5. Afficher tous les capteurs\n";
    std::cout << "6. Quitter\n";
    printSeparator();
}

std::optional<sensor::StorageKind> chooseStorage() {
    std::cout << "Choisissez la strategie de stockage :\n";
    std::cout << "1. Stockage ordonne (TreeStorage / std::map)\n";
    std::cout << "2. Stockage hache (HashStorage / std::unordered_map)\n";
    std::cout << "3. Stockage hybride (HybridStorage)\n";

    while (std::cin.good()) {
        std::string line;
        if (!readLine("Votre choix : ", line)) {
            return std::nullopt;
        }
        const auto choice = parseInt(line);
        if (!choice.has_value()) {
            std::cout << "Choix invalide. Entrez 1, 2 ou 3.\n";
            continue;
        }
        switch (*choice) {
        case 1:
            return sensor::StorageKind::Tree;
        case 2:
            return sensor::StorageKind::Hash;
        case 3:
            return sensor::StorageKind::Hybrid;
        default:
            std::cout << "Choix invalide. Entrez 1, 2 ou 3.\n";
            break;
        }
    }
    return std::nullopt;
}

const char* storageName(sensor::StorageKind kind) {
    switch (kind) {
    case sensor::StorageKind::Tree:
        return "TreeStorage (std::map)";
    case sensor::StorageKind::Hash:
        return "HashStorage (std::unordered_map)";
    case sensor::StorageKind::Hybrid:
        return "HybridStorage (map + unordered_map)";
    }
    return "Inconnu";
}

void addSensor(sensor::StorageEngine& engine) {
    const auto id = askInt("ID du capteur a ajouter : ");
    if (!id.has_value()) return;
    const auto record = askRecord(*id);
    if (!record.has_value()) return;

    if (engine.addRecord(*id, *record)) {
        std::cout << "Capteur ajoute avec succes.\n";
    } else {
        std::cout << "Echec : un capteur avec l'ID " << *id << " existe deja ou les donnees sont invalides.\n";
    }
}

void removeSensor(sensor::StorageEngine& engine) {
    const auto id = askInt("ID du capteur a supprimer : ");
    if (!id.has_value()) return;
    if (engine.erase(*id)) {
        std::cout << "Capteur supprime avec succes.\n";
    } else {
        std::cout << "Echec : aucun capteur trouve avec l'ID " << *id << ".\n";
    }
}

void updateSensor(sensor::StorageEngine& engine) {
    const auto id = askInt("ID du capteur a modifier : ");
    if (!id.has_value()) return;
    const auto existing = engine.get(*id);
    if (!existing.has_value()) {
        std::cout << "Echec : aucun capteur trouve avec l'ID " << *id << ".\n";
        return;
    }

    std::cout << "Capteur actuel :\n";
    printSensor(*existing);
    std::cout << "Saisissez les nouvelles informations (l'ID sera conserve) :\n";

    const auto updated = askRecord(*id);
    if (!updated.has_value()) return;

    if (engine.updateRecord(*id, *updated)) {
        std::cout << "Capteur modifie avec succes.\n";
    } else {
        std::cout << "Echec de la modification.\n";
    }
}

void findSensor(const sensor::StorageEngine& engine) {
    const auto id = askInt("ID du capteur a rechercher : ");
    if (!id.has_value()) return;
    const auto record = engine.get(*id);
    if (!record.has_value()) {
        std::cout << "Aucun capteur trouve avec l'ID " << *id << ".\n";
        return;
    }
    std::cout << "Capteur trouve :\n";
    printSensor(*record);
}

void listSensors(const sensor::StorageEngine& engine) {
    const std::vector<int> ids = engine.keys();
    if (ids.empty()) {
        std::cout << "Aucun capteur enregistre.\n";
        return;
    }
    std::cout << "Nombre de capteurs : " << ids.size() << "\n";
    for (int id : ids) {
        const auto record = engine.get(id);
        if (!record.has_value()) {
            std::cout << "Erreur de coherence : capteur " << id << " introuvable.\n";
            continue;
        }
        printSeparator();
        printSensor(*record);
    }
}

} // namespace

int main() {
    std::cout << "=== Plateforme de supervision des capteurs ===\n";
    const auto selected = chooseStorage();
    if (!selected.has_value()) {
        std::cout << "Entree terminee. Au revoir.\n";
        return 0;
    }

    // La creation de la strategie est centralisee dans StorageFactory
    // (appelee ici via la Facade StorageEngine).
    sensor::StorageEngine engine(*selected);
    std::cout << "Strategie selectionnee : " << storageName(*selected) << "\n";
    std::cout << "Stockage en memoire (RAM) : les donnees sont perdues a la fermeture.\n";

    bool running = true;
    while (running && std::cin.good()) {
        showMenu();
        std::string line;
        if (!readLine("Choix : ", line)) {
            break;
        }
        const auto choice = parseInt(line);
        if (!choice.has_value()) {
            std::cout << "Choix invalide. Entrez un nombre entre 1 et 6.\n";
            continue;
        }

        try {
            switch (*choice) {
            case 1:
                addSensor(engine);
                break;
            case 2:
                removeSensor(engine);
                break;
            case 3:
                updateSensor(engine);
                break;
            case 4:
                findSensor(engine);
                break;
            case 5:
                listSensors(engine);
                break;
            case 6:
                running = false;
                std::cout << "Fermeture de la plateforme.\n";
                break;
            default:
                std::cout << "Choix invalide. Entrez un nombre entre 1 et 6.\n";
                break;
            }
        } catch (const std::exception& ex) {
            std::cout << "Erreur : " << ex.what() << "\n";
        }
    }

    if (!std::cin.good() && running) {
        std::cout << "\nEntree interrompue. Fermeture de la plateforme.\n";
    }
    return 0;
}

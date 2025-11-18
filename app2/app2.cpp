#include <iostream>
#include <fstream>
#include <limits>
#include <string>
#include <vector>
#include <set>
#include <algorithm>

class Logger {
private:
    std::ofstream logFile;
public:
    Logger(const std::string& filename = "log.txt") {
        logFile.open(filename, std::ios::app);
    }

    ~Logger() {
        if (logFile.is_open()) {
            logFile.close();
        }
    }

    void log(const std::string& action) {
        if (logFile.is_open()) {
            logFile << action << std::endl;
        }
        std::cout << "LOG: " << action << std::endl;
    }
};

class Pipe {
private:
    static int nextId;
    int id;
public:
    std::string name;
    double kilometer_mark;
    double length;
    double diameter;
    bool under_repair;

    Pipe() : id(nextId++), name(""), kilometer_mark(0), length(0), diameter(0), under_repair(false) {}

    int getId() const { return id; }
    static int getNextId() { return nextId; }
    static void setNextId(int newId) { nextId = newId; }

    void save(std::ostream& out) const {
        out << id << "\n" << name << "\n" << kilometer_mark << "\n"
            << length << "\n" << diameter << "\n" << under_repair << "\n";
    }

    void load(std::istream& in) {
        in >> id;
        in.ignore();
        std::getline(in, name);
        in >> kilometer_mark >> length >> diameter >> under_repair;
        Pipe::nextId = std::max(Pipe::nextId, id + 1);
    }
};

int Pipe::nextId = 1;

class CompressorStation {
private:
    static int nextId;
    int id;
public:
    std::string name;
    int total_workshops;
    int active_workshops;
    int station_class;

    CompressorStation() : id(nextId++), name(""), total_workshops(0), active_workshops(0), station_class(0) {}

    int getId() const { return id; }
    static int getNextId() { return nextId; }
    static void setNextId(int newId) { nextId = newId; }

    double getUnusedPercentage() const {
        if (total_workshops == 0) return 0;
        return ((total_workshops - active_workshops) * 100.0) / total_workshops;
    }

    void save(std::ostream& out) const {
        out << id << "\n" << name << "\n" << total_workshops << "\n"
            << active_workshops << "\n" << station_class << "\n";
    }

    void load(std::istream& in) {
        in >> id;
        in.ignore();
        std::getline(in, name);
        in >> total_workshops >> active_workshops >> station_class;
        CompressorStation::nextId = std::max(CompressorStation::nextId, id + 1);
    }
};

int CompressorStation::nextId = 1;

// Перегрузка операторов вывода для красивого отображения
std::ostream& operator<<(std::ostream& os, const Pipe& pipe) {
    os << "Pipe ID: " << pipe.getId() << "\nName: " << pipe.name
        << "\nKilometer mark: " << pipe.kilometer_mark << "\nLength: " << pipe.length
        << " km\nDiameter: " << pipe.diameter << " mm\nUnder repair: "
        << (pipe.under_repair ? "Yes" : "No") << "\n";
    return os;
}

std::ostream& operator<<(std::ostream& os, const CompressorStation& station) {
    os << "Station ID: " << station.getId() << "\nName: " << station.name
        << "\nWorkshops: " << station.active_workshops << "/" << station.total_workshops
        << "\nClass: " << station.station_class << "\nUnused: "
        << station.getUnusedPercentage() << "%\n";
    return os;
}

class GasNetwork {
private:
    std::vector<Pipe> pipes;
    std::vector<CompressorStation> stations;
    Logger logger;

    template<typename T>
    void deleteById(std::vector<T>& items, int id) {
        auto it = std::find_if(items.begin(), items.end(),
            [id](const T& item) { return item.getId() == id; });
        if (it != items.end()) {
            items.erase(it);
            logger.log("Deleted object with ID " + std::to_string(id));
        }
    }

    template<typename T>
    void displayAll(const std::vector<T>& items, const std::string& type) {
        if (items.empty()) {
            std::cout << "No " << type << " available.\n";
            return;
        }
        for (const auto& item : items) {
            std::cout << item << "\n";
        }
    }

public:
    void addPipe() {
        Pipe newPipe;
        std::cin.ignore();
        std::cout << "Enter pipe name: ";
        std::getline(std::cin, newPipe.name);

        std::cout << "Enter kilometer mark: ";
        newPipe.kilometer_mark = getPositiveInput<double>();

        std::cout << "Enter length (km): ";
        newPipe.length = getPositiveInput<double>();

        std::cout << "Enter diameter (mm): ";
        newPipe.diameter = getPositiveInput<double>();

        std::cout << "Is the pipe under repair? (1 - yes, 0 - no): ";
        newPipe.under_repair = getBoolInput();

        pipes.push_back(newPipe);
        logger.log("Added pipe: " + newPipe.name + " (ID: " + std::to_string(newPipe.getId()) + ")");
    }

    void addStation() {
        CompressorStation newStation;
        std::cin.ignore();
        std::cout << "Enter station name: ";
        std::getline(std::cin, newStation.name);

        std::cout << "Enter number of workshops: ";
        newStation.total_workshops = getPositiveInput<int>();

        std::cout << "Enter number of active workshops: ";
        newStation.active_workshops = getBoundedInput<int>(0, newStation.total_workshops);

        std::cout << "Enter station class: ";
        newStation.station_class = getPositiveInput<int>();

        stations.push_back(newStation);
        logger.log("Added station: " + newStation.name + " (ID: " + std::to_string(newStation.getId()) + ")");
    }

    void displayAllObjects() {
        std::cout << "=== PIPES ===\n";
        displayAll(pipes, "pipes");
        std::cout << "=== COMPRESSOR STATIONS ===\n";
        displayAll(stations, "stations");
    }

    void editPipe() {
        if (pipes.empty()) {
            std::cout << "No pipes available.\n";
            return;
        }

        auto foundPipes = findPipes();
        if (foundPipes.empty()) {
            std::cout << "No pipes found matching criteria.\n";
            return;
        }

        std::cout << "Found pipes:\n";
        for (int id : foundPipes) {
            auto it = std::find_if(pipes.begin(), pipes.end(),
                [id](const Pipe& p) { return p.getId() == id; });
            if (it != pipes.end()) std::cout << *it << "\n";
        }

        std::set<int> selectedIds = selectPipesForBatch(foundPipes);
        batchEditPipes(selectedIds);
    }

    void editStation() {
        if (stations.empty()) {
            std::cout << "No stations available.\n";
            return;
        }

        std::cout << "1. Start workshop\n2. Stop workshop\nSelect option: ";
        int choice = getBoundedInput<int>(1, 2);

        for (auto& station : stations) {
            if (choice == 1 && station.active_workshops < station.total_workshops) {
                station.active_workshops++;
                logger.log("Started workshop at station ID " + std::to_string(station.getId()));
            }
            else if (choice == 2 && station.active_workshops > 0) {
                station.active_workshops--;
                logger.log("Stopped workshop at station ID " + std::to_string(station.getId()));
            }
        }
    }

    void deleteObject() {
        std::cout << "1. Delete pipe\n2. Delete station\nSelect option: ";
        int choice = getBoundedInput<int>(1, 2);

        std::cout << "Enter ID to delete: ";
        int id = getPositiveInput<int>();

        if (choice == 1) {
            deleteById(pipes, id);
        }
        else {
            deleteById(stations, id);
        }
    }

    void findObjects() {
        std::cout << "1. Find pipes\n2. Find stations\nSelect option: ";
        int choice = getBoundedInput<int>(1, 2);

        if (choice == 1) {
            auto found = findPipes();
            std::cout << "Found " << found.size() << " pipes:\n";
            for (int id : found) {
                auto it = std::find_if(pipes.begin(), pipes.end(),
                    [id](const Pipe& p) { return p.getId() == id; });
                if (it != pipes.end()) std::cout << *it << "\n";
            }
        }
        else {
            auto found = findStations();
            std::cout << "Found " << found.size() << " stations:\n";
            for (int id : found) {
                auto it = std::find_if(stations.begin(), stations.end(),
                    [id](const CompressorStation& s) { return s.getId() == id; });
                if (it != stations.end()) std::cout << *it << "\n";
            }
        }
    }

    void saveToFile() {
        std::string filename;
        std::cout << "Enter filename: ";
        std::cin >> filename;

        std::ofstream file(filename);
        if (file) {
            file << Pipe::getNextId() << "\n" << CompressorStation::getNextId() << "\n";
            file << pipes.size() << "\n";
            for (const auto& pipe : pipes) pipe.save(file);

            file << stations.size() << "\n";
            for (const auto& station : stations) station.save(file);

            std::cout << "Data saved successfully.\n";
            logger.log("Saved data to " + filename);
        }
        else {
            std::cout << "Error saving file.\n";
        }
    }

    void loadFromFile() {
        std::string filename;
        std::cout << "Enter filename: ";
        std::cin >> filename;

        std::ifstream file(filename);
        if (file) {
            int pipeNextId, stationNextId;
            file >> pipeNextId >> stationNextId;
            Pipe::setNextId(pipeNextId);
            CompressorStation::setNextId(stationNextId);

            size_t pipeCount, stationCount;
            file >> pipeCount;
            pipes.resize(pipeCount);
            for (auto& pipe : pipes) pipe.load(file);

            file >> stationCount;
            stations.resize(stationCount);
            for (auto& station : stations) station.load(file);

            std::cout << "Data loaded successfully.\n";
            logger.log("Loaded data from " + filename);
        }
        else {
            std::cout << "Error loading file.\n";
        }
    }

private:
    template<typename T>
    T getPositiveInput() {
        T value;
        while (!(std::cin >> value) || value <= 0) {
            std::cout << "Invalid input. Enter positive number: ";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        return value;
    }

    template<typename T>
    T getBoundedInput(T min, T max) {
        T value;
        while (!(std::cin >> value) || value < min || value > max) {
            std::cout << "Invalid input. Enter number between " << min << " and " << max << ": ";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        return value;
    }

    bool getBoolInput() {
        int value;
        while (!(std::cin >> value) || (value != 0 && value != 1)) {
            std::cout << "Invalid input. Enter 1 for yes or 0 for no: ";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        return value == 1;
    }

    std::vector<int> findPipes() {
        std::vector<int> found;
        std::cout << "1. Find by name\n2. Find by repair status\nSelect option: ";
        int choice = getBoundedInput<int>(1, 2);

        if (choice == 1) {
            std::string name;
            std::cout << "Enter name to search: ";
            std::cin.ignore();
            std::getline(std::cin, name);
            for (const auto& pipe : pipes) {
                if (pipe.name.find(name) != std::string::npos) {
                    found.push_back(pipe.getId());
                }
            }
        }
        else {
            std::cout << "1. Under repair\n2. Not under repair\nSelect status: ";
            int status = getBoundedInput<int>(1, 2);
            bool repairStatus = (status == 1);
            for (const auto& pipe : pipes) {
                if (pipe.under_repair == repairStatus) {
                    found.push_back(pipe.getId());
                }
            }
        }
        return found;
    }

    std::vector<int> findStations() {
        std::vector<int> found;
        std::cout << "1. Find by name\n2. Find by unused percentage\nSelect option: ";
        int choice = getBoundedInput<int>(1, 2);

        if (choice == 1) {
            std::string name;
            std::cout << "Enter name to search: ";
            std::cin.ignore();
            std::getline(std::cin, name);
            for (const auto& station : stations) {
                if (station.name.find(name) != std::string::npos) {
                    found.push_back(station.getId());
                }
            }
        }
        else {
            std::cout << "Enter minimum unused percentage: ";
            double minPercent = getPositiveInput<double>();
            for (const auto& station : stations) {
                if (station.getUnusedPercentage() >= minPercent) {
                    found.push_back(station.getId());
                }
            }
        }
        return found;
    }

    std::set<int> selectPipesForBatch(const std::vector<int>& foundPipes) {
        std::set<int> selected;
        std::cout << "1. Edit all found\n2. Select specific pipes\nChoose option: ";
        int choice = getBoundedInput<int>(1, 2);

        if (choice == 1) {
            selected.insert(foundPipes.begin(), foundPipes.end());
        }
        else {
            std::cout << "Enter pipe IDs to edit (end with -1): ";
            int id;
            while (std::cin >> id && id != -1) {
                if (std::find(foundPipes.begin(), foundPipes.end(), id) != foundPipes.end()) {
                    selected.insert(id);
                }
                else {
                    std::cout << "ID " << id << " not in found pipes.\n";
                }
            }
        }
        return selected;
    }

    void batchEditPipes(const std::set<int>& selectedIds) {
        std::cout << "1. Toggle repair status\n2. Edit properties\nChoose action: ";
        int action = getBoundedInput<int>(1, 2);

        for (auto& pipe : pipes) {
            if (selectedIds.count(pipe.getId())) {
                if (action == 1) {
                    pipe.under_repair = !pipe.under_repair;
                    logger.log("Toggled repair status for pipe ID " + std::to_string(pipe.getId()));
                }
                else {
                    editPipeProperties(pipe);
                }
            }
        }
    }

    void editPipeProperties(Pipe& pipe) {
        std::cin.ignore();
        std::cout << "Editing pipe ID " << pipe.getId() << ":\n";

        std::cout << "Enter new name (current: " << pipe.name << "): ";
        std::string newName;
        std::getline(std::cin, newName);
        if (!newName.empty()) {
            pipe.name = newName;
        }

        std::cout << "Enter new kilometer mark (current: " << pipe.kilometer_mark << "): ";
        pipe.kilometer_mark = getPositiveInput<double>();

        std::cout << "Enter new length (current: " << pipe.length << "): ";
        pipe.length = getPositiveInput<double>();

        std::cout << "Enter new diameter (current: " << pipe.diameter << "): ";
        pipe.diameter = getPositiveInput<double>();

        logger.log("Edited properties of pipe ID " + std::to_string(pipe.getId()));
    }
};

int main() {
    GasNetwork network;

    while (true) {
        std::cout << "\n1. Add pipe\n2. Add compressor station\n3. View all objects\n"
            "4. Edit pipes\n5. Edit stations\n6. Delete object\n7. Find objects\n"
            "8. Save\n9. Load\n0. Exit\nSelect option: ";

        int choice;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        try {
            switch (choice) {
            case 1: network.addPipe(); break;
            case 2: network.addStation(); break;
            case 3: network.displayAllObjects(); break;
            case 4: network.editPipe(); break;
            case 5: network.editStation(); break;
            case 6: network.deleteObject(); break;
            case 7: network.findObjects(); break;
            case 8: network.saveToFile(); break;
            case 9: network.loadFromFile(); break;
            case 0: return 0;
            default: std::cout << "Invalid option.\n";
            }
        }
        catch (const std::exception& e) {
            std::cout << "Error: " << e.what() << "\n";
        }
    }
}
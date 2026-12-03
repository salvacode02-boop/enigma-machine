#include <cctype>
#include <chrono>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <memory>
#include <set>
#include <sstream>
#include <string>
#include <vector>
#include "Attack.hpp"
#include "AttackLog.hpp"
#include "Configuration.hpp"
#include "Machine.hpp"
#include "errors.hpp"

namespace {

using Options = std::map<std::string, std::string>;

const char* const USAGE = R"(EnigmaCrack - maquina Enigma I/M3 y ataque criptoanalitico

Uso: enigma <comando> [opciones]

Comandos:
  cifrar      Cifra un mensaje con una configuracion.
  descifrar   Descifra un mensaje (en Enigma es la misma operacion que cifrar).
  guardar     Guarda una configuracion en un archivo binario.
  cargar      Muestra una configuracion guardada.
  entrenar    Cuenta los n-gramas de un corpus y guarda el modelo en binario.
  atacar      Recupera la configuracion de un mensaje cifrado sin conocer la llave.
  bitacora    Muestra la bitacora de ataques.
  interactivo Pide pares del tablero y un mensaje por teclado.
  ayuda       Muestra este mensaje.

Configuracion (cifrar, descifrar, guardar):
  --config ARCHIVO     carga la configuracion de un archivo (las demas opciones la modifican)
  --rotors I-II-III    rotores izquierdo-medio-derecho, de I a V, sin repetir
  --reflector B        reflector B o C
  --rings AAA          anillos (Ringstellung)
  --positions AAA      posiciones iniciales (Grundstellung)
  --plugboard "AQ EZ"  pares del tablero, hasta 10

Mensaje (cifrar, descifrar, atacar):
  --text "MENSAJE"     mensaje en la linea de comandos
  --file ARCHIVO       mensaje leido de un archivo de texto
  --out ARCHIVO        guarda el resultado en un archivo

guardar:   --out ARCHIVO (obligatorio)
cargar:    --config ARCHIVO (obligatorio)
entrenar:  --corpus ARCHIVO (obligatorio)  --n 3 (2, 3 o 4)  --model model3.bin
atacar:    --scorer both|ioc|ngram (both)  --model model3.bin  --corpus ARCHIVO  --n 3
           --top 5  --candidates 200  --reflector B
           --log bitacora.bin  --save ARCHIVO (guarda la mejor configuracion)
bitacora:  --log bitacora.bin  --entry N (muestra solo la entrada N)

Ejemplos:
  enigma cifrar --rotors IV-II-V --positions QEV --text "El ataque comenzara al amanecer"
  enigma entrenar --corpus ../data/corpus_quijote_es.txt
  enigma atacar --file cifrado.txt --save clave.cfg
)";

const std::set<std::string> CONFIG_OPTIONS = {"config", "rotors", "reflector", "rings",
                                              "positions", "plugboard"};

Options parseOptions(int argc, char* argv[], std::set<std::string> allowed) {
    Options options;
    for (int i = 2; i < argc; i++) {
        std::string key = argv[i];
        if (key.size() < 3 || key.compare(0, 2, "--") != 0) {
            throw InvalidConfigError("unexpected argument '" + key + "'");
        }
        key = key.substr(2);
        if (allowed.count(key) == 0) {
            throw InvalidConfigError("unknown option --" + key);
        }
        if (i + 1 >= argc) {
            throw InvalidConfigError("option --" + key + " needs a value");
        }
        options[key] = argv[++i];
    }
    return options;
}

std::set<std::string> join(std::set<std::string> a, const std::set<std::string>& b) {
    a.insert(b.begin(), b.end());
    return a;
}

std::string get(const Options& options, const std::string& key, const std::string& fallback) {
    auto found = options.find(key);
    return found == options.end() ? fallback : found->second;
}

std::string required(const Options& options, const std::string& key) {
    auto found = options.find(key);
    if (found == options.end()) {
        throw InvalidConfigError("missing option --" + key);
    }
    return found->second;
}

unsigned long number(const Options& options, const std::string& key, unsigned long fallback,
                     unsigned long minimum, unsigned long maximum) {
    auto found = options.find(key);
    if (found == options.end()) {
        return fallback;
    }
    unsigned long value = 0;
    size_t used = 0;
    try {
        value = std::stoul(found->second, &used);
    } catch (const std::exception&) {
        used = 0;
    }
    if (used == 0 || used != found->second.size() || value < minimum || value > maximum) {
        throw InvalidConfigError("--" + key + " must be a number between " +
                                 std::to_string(minimum) + " and " + std::to_string(maximum));
    }
    return value;
}

std::vector<std::string> splitRotors(const std::string& text) {
    std::vector<std::string> names;
    std::string current;
    for (char ch : text) {
        if (ch == '-' || ch == ',' || ch == ' ') {
            if (!current.empty()) {
                names.push_back(current);
            }
            current.clear();
        } else {
            current += ch;
        }
    }
    if (!current.empty()) {
        names.push_back(current);
    }
    if (names.size() != 3) {
        throw InvalidConfigError("--rotors needs three rotors, for example IV-II-V");
    }
    return names;
}

Configuration configFromOptions(const Options& options) {
    Configuration base = options.count("config") ? Configuration::load(options.at("config"))
                                                 : Configuration();
    std::vector<std::string> rotors = splitRotors(get(options, "rotors", base.getRotors()));
    return Configuration(rotors[0], rotors[1], rotors[2],
                         get(options, "reflector", base.getReflector()),
                         get(options, "rings", base.getRings()),
                         get(options, "positions", base.getPositions()),
                         get(options, "plugboard", base.getPlugboardPairs()));
}

std::string readMessage(const Options& options) {
    bool hasText = options.count("text") > 0;
    bool hasFile = options.count("file") > 0;
    if (hasText == hasFile) {
        throw InvalidConfigError("use exactly one of --text or --file");
    }
    if (hasText) {
        return options.at("text");
    }
    std::ifstream file(options.at("file"));
    if (!file) {
        throw EnigmaError("Cannot open " + options.at("file"));
    }
    std::ostringstream content;
    content << file.rdbuf();
    return content.str();
}

void writeOutput(const Options& options, const std::string& label, const std::string& text) {
    if (options.count("out")) {
        std::ofstream file(options.at("out"));
        if (!file || !(file << text << '\n')) {
            throw EnigmaError("Cannot write " + options.at("out"));
        }
        std::cout << label << " guardado en " << options.at("out") << " (" << text.size()
                  << " letras)" << std::endl;
    } else {
        std::cout << label << ": " << text << std::endl;
    }
}

std::string lettersOnly(const std::string& text) {
    std::string letters;
    for (char ch : text) {
        if (std::isalpha(static_cast<unsigned char>(ch))) {
            letters += static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        }
    }
    return letters;
}

std::string formatTime(std::int64_t timestamp) {
    std::time_t time = static_cast<std::time_t>(timestamp);
    std::tm local = *std::localtime(&time);
    std::ostringstream out;
    out << std::put_time(&local, "%Y-%m-%d %H:%M:%S");
    return out.str();
}

int commandEncrypt(int argc, char* argv[], const std::string& label) {
    Options options = parseOptions(argc, argv, join(CONFIG_OPTIONS, {"text", "file", "out"}));
    Configuration config = configFromOptions(options);
    std::string message = readMessage(options);
    Machine machine = config.buildMachine();
    std::string result = machine.encrypt(message);
    if (result.empty()) {
        throw InvalidConfigError("the message has no letters A-Z");
    }
    std::cout << "Configuracion: " << config << std::endl;
    writeOutput(options, label, result);
    return 0;
}

int commandSave(int argc, char* argv[]) {
    Options options = parseOptions(argc, argv, join(CONFIG_OPTIONS, {"out"}));
    Configuration config = configFromOptions(options);
    std::string path = required(options, "out");
    config.save(path);
    std::cout << "Configuracion guardada en " << path << ": " << config << std::endl;
    return 0;
}

int commandLoad(int argc, char* argv[]) {
    Options options = parseOptions(argc, argv, {"config"});
    Configuration config = Configuration::load(required(options, "config"));
    std::cout << config << std::endl;
    return 0;
}

template <int N>
void train(const std::string& corpus, const std::string& model) {
    FrequencyTable<N> table;
    table.trainFromFile(corpus);
    table.save(model);
    std::cout << "Modelo de " << N << "-gramas: " << table.getTotal() << " " << N
              << "-gramas contados, guardado en " << model << std::endl;
}

int commandTrain(int argc, char* argv[]) {
    Options options = parseOptions(argc, argv, {"corpus", "n", "model"});
    std::string corpus = required(options, "corpus");
    int n = static_cast<int>(number(options, "n", 3, 2, 4));
    std::string model = get(options, "model", "model" + std::to_string(n) + ".bin");
    switch (n) {
        case 2: train<2>(corpus, model); break;
        case 3: train<3>(corpus, model); break;
        default: train<4>(corpus, model); break;
    }
    return 0;
}

template <int N>
std::unique_ptr<Scorer> makeNGramScorer(const Options& options) {
    FrequencyTable<N> table;
    if (options.count("corpus")) {
        table.trainFromFile(options.at("corpus"));
    } else {
        table.load(get(options, "model", "model" + std::to_string(N) + ".bin"));
    }
    return std::unique_ptr<Scorer>(new NGramScorer<N>(table));
}

std::unique_ptr<Scorer> loadNGramScorer(const Options& options) {
    int n = static_cast<int>(number(options, "n", 3, 2, 4));
    switch (n) {
        case 2: return makeNGramScorer<2>(options);
        case 3: return makeNGramScorer<3>(options);
        default: return makeNGramScorer<4>(options);
    }
}

int commandAttack(int argc, char* argv[]) {
    Options options = parseOptions(argc, argv,
                                   {"text", "file", "scorer", "model", "corpus", "n", "top",
                                    "candidates", "reflector", "log", "save"});
    std::string ciphertext = lettersOnly(readMessage(options));
    std::string mode = get(options, "scorer", "both");
    if (mode != "both" && mode != "ioc" && mode != "ngram") {
        throw InvalidConfigError("--scorer must be both, ioc or ngram");
    }
    size_t top = number(options, "top", 5, 1, 100);
    size_t candidates = number(options, "candidates", 200, 1, 10000);
    if (mode == "both" && candidates < top) {
        throw InvalidConfigError("--candidates must be at least --top");
    }
    std::string reflector = get(options, "reflector", "B");

    IndexOfCoincidence ioc;
    std::unique_ptr<Scorer> ngram;
    if (mode != "ioc") {
        ngram = loadNGramScorer(options);
    }
    const Scorer& firstScorer = mode == "ngram" ? *ngram : static_cast<const Scorer&>(ioc);
    std::string scorerName = mode == "both" ? ioc.name() + " -> " + ngram->name() : firstScorer.name();

    Attack attack(ciphertext, firstScorer, reflector);
    std::vector<RotorOrder> orders = Attack::allOrders();

    std::cout << "Ataque: " << attack.getCiphertext().size() << " letras, " << orders.size()
              << " ordenes x 17576 posiciones, reflector " << attack.getReflector()
              << ", puntaje: " << scorerName << std::endl;

    auto start = std::chrono::steady_clock::now();
    std::vector<AttackResult> results =
        mode == "both" ? attack.runTwoPhase(*ngram, orders, candidates, top)
                       : attack.runTop(orders, top);
    double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();

    std::cout << "Tiempo: " << std::fixed << std::setprecision(2) << seconds << " s\n\n"
              << std::left << std::setw(4) << "#" << std::setw(11) << "Rotores" << std::setw(12)
              << "Posiciones" << std::right << std::setw(12) << "Puntaje" << "   Texto\n";
    for (size_t i = 0; i < results.size(); i++) {
        const AttackResult& r = results[i];
        std::string rotors = r.order.left + "-" + r.order.middle + "-" + r.order.right;
        std::string preview = r.plaintext.substr(0, 40) + (r.plaintext.size() > 40 ? "..." : "");
        std::cout << std::left << std::setw(4) << i + 1 << std::setw(11) << rotors
                  << std::setw(12) << r.positions << std::right << std::setw(12)
                  << std::setprecision(4) << r.score << "   " << preview << "\n";
    }

    const AttackResult& best = results.front();
    Configuration bestConfig(best.order.left, best.order.middle, best.order.right,
                             attack.getReflector(), "AAA", best.positions);
    std::cout << "\nMejor configuracion: " << bestConfig << "\nTexto descifrado:\n"
              << best.plaintext << "\n" << std::endl;

    LogEntry entry;
    entry.config = bestConfig;
    entry.scorer = scorerName;
    entry.score = best.score;
    entry.seconds = seconds;
    entry.threads = 1;
    entry.letters = static_cast<std::uint32_t>(attack.getCiphertext().size());
    entry.timestamp = static_cast<std::int64_t>(std::time(nullptr));
    AttackLog log(get(options, "log", "bitacora.bin"));
    long long index = log.append(entry);
    std::cout << "Registrado en la bitacora " << log.getPath() << " (entrada " << index << ")"
              << std::endl;

    if (options.count("save")) {
        bestConfig.save(options.at("save"));
        std::cout << "Mejor configuracion guardada en " << options.at("save") << std::endl;
    }
    return 0;
}

void printLogEntry(long long index, const LogEntry& entry) {
    std::cout << std::left << std::setw(5) << index << formatTime(entry.timestamp) << "  "
              << entry.config << "\n     puntaje " << std::fixed << std::setprecision(4)
              << entry.score << " (" << entry.scorer << "), " << std::setprecision(2)
              << entry.seconds << " s, " << entry.threads << " hilo(s), " << entry.letters
              << " letras\n";
}

int commandLog(int argc, char* argv[]) {
    Options options = parseOptions(argc, argv, {"log", "entry"});
    AttackLog log(get(options, "log", "bitacora.bin"));
    if (options.count("entry")) {
        long long index = static_cast<long long>(
            number(options, "entry", 0, 0, 1000000000));
        printLogEntry(index, log.read(index));
        return 0;
    }
    std::vector<LogEntry> entries = log.readAll();
    if (entries.empty()) {
        std::cout << "La bitacora " << log.getPath() << " esta vacia." << std::endl;
        return 0;
    }
    std::cout << "Bitacora " << log.getPath() << ": " << entries.size() << " entrada(s)\n\n";
    for (size_t i = 0; i < entries.size(); i++) {
        printLogEntry(static_cast<long long>(i), entries[i]);
    }
    return 0;
}

int commandInteractive() {
    char a, b;
    Plugboard plugboard;
    while(plugboard.getPairCount() < Plugboard::MAX_PAIRS){
        std::cout << "Ingrese el par de letras: ";
        std::cin >> a >> b;
        if(!std::cin){
            std::cout << "\nEntrada terminada" << std::endl;
            return 1;
        }
        if(a == '0' || b == '0') break;
        try{
            plugboard.addPair(a, b);
        } catch(const InvalidConfigError& e){
            std::cout << "Error: " << e.what() << std::endl;
        }
    }
    std::cout << "Plugboard map: " << plugboard.getMap() << std::endl;

    Machine machine(Rotor::fromName("I"), Rotor::fromName("II"), Rotor::fromName("III"),
                    Reflector::fromName("B"), plugboard);

    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::string message = "";
    std::cout <<"Ingrese el mensaje a cifrar: ";
    std::getline(std::cin, message);
    if(!std::cin){
        std::cout << "\nEntrada terminada" << std::endl;
        return 1;
    }

    machine.setPositions("AAA");
    std::string cipher = machine.encrypt(message);

    machine.setPositions("AAA");
    std::string plain = machine.encrypt(cipher);

    std::cout << "Mensaje:    " << message << std::endl;
    std::cout << "Cifrado:    " << cipher << std::endl;
    std::cout << "Descifrado: " << plain << std::endl;
    return 0;
}

int run(int argc, char* argv[]) {
    if (argc < 2) {
        std::cout << USAGE;
        return 1;
    }
    std::string command = argv[1];
    if (command == "cifrar") return commandEncrypt(argc, argv, "Cifrado");
    if (command == "descifrar") return commandEncrypt(argc, argv, "Descifrado");
    if (command == "guardar") return commandSave(argc, argv);
    if (command == "cargar") return commandLoad(argc, argv);
    if (command == "entrenar") return commandTrain(argc, argv);
    if (command == "atacar") return commandAttack(argc, argv);
    if (command == "bitacora") return commandLog(argc, argv);
    if (command == "interactivo") return commandInteractive();
    if (command == "ayuda" || command == "--help" || command == "-h") {
        std::cout << USAGE;
        return 0;
    }
    throw InvalidConfigError("unknown command '" + command + "' (use: enigma ayuda)");
}

}

int main(int argc, char* argv[]) {
    try {
        return run(argc, argv);
    } catch (const EnigmaError& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "Unexpected error: " << e.what() << std::endl;
        return 2;
    }
}

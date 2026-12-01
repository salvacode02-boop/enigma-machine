#include <iostream>
#include <string>
#include <fstream>
#include "FrequencyTable.hpp"

static_assert(FrequencyTable<3>::SIZE == 17576, "26^3 must be 17576");
static_assert(FrequencyTable<4>::SIZE == 456976, "26^3 must be 456976");

int failures = 0;

void check(bool ok, const std::string& name){
    std::cout << (ok ? "ok " : "Fail    ") << name << std::endl;
    if(!ok) failures++;
}

int main(){

    check(FrequencyTable<3>::index("QUE") == 11340, "index QUE == 11340");
    check(FrequencyTable<3>::index("AAA") == 0, "index AAA == 0");
    check(FrequencyTable<3>::index("ZZZ") == 17575, "index ZZZ == 17575");

    FrequencyTable<3> table;
    table.add("QUE");
    table.add("QUE");
    table.add("ATA");

    check(table.getTotal() == 3, "There has to be 3 n-grams");

    check(table.count("QUE") == 2, "QUE counted twice");
    check(table.count("ATA") == 1, "ATA counted once");
    check(table.count("XYZ") == 0, "XYZ never added");

    bool threw = false;
    try{
        FrequencyTable<3>::index("QU");
    }catch(const InvalidConfigError& e){
        threw = true;
    }
    check(threw, "Index rejects wrong length");
    
    threw = false;
    try{
        table.add("Q1E");
    }catch(const InvalidConfigError&){
        threw = true;
    }
    check(threw, "Add rejects invalid letters");
    check(table.getTotal() == 3, "Failed add does not change total");

    // --- Regla de tres ---
    // Hasta aquí, table tiene: QUE = 2, ATA = 1, total = 3.

    // Constructor de copia: copy NO existía, se crea a partir de table.
    FrequencyTable<3> copy = table;
    check(copy.count("QUE") == 2 && copy.getTotal() == 3, "Copy has the same counts");
    copy.add("QUE");
    check(copy.count("QUE") == 3, "Copy changes after add");
    check(table.count("QUE") == 2 && table.getTotal() == 3, "Original unchanged after copy is modified");

    // Operador de asignación: assigned YA existía y tenía sus propios datos.
    FrequencyTable<3> assigned;
    assigned.add("XYZ");
    assigned = table;
    check(assigned.count("XYZ") == 0, "Assignment replaces the old contents");
    check(assigned.count("ATA") == 1 && assigned.getTotal() == 3, "Assignment copies counts and total");
    assigned.add("ATA");
    check(table.count("ATA") == 1, "Original unchanged after assigned is modified");

    // Autoasignación (a través de una referencia, como pasaría sin querer).
    FrequencyTable<3>& same = table;
    table = same;
    check(table.count("QUE") == 2 && table.getTotal() == 3, "Self-assignment keeps the data");

    // Asignación en cadena: c = b = a.
    FrequencyTable<3> first;
    FrequencyTable<3> second;
    first = second = table;
    check(first.getTotal() == 3 && second.getTotal() == 3, "Chained assignment works");

    // --- normalize: dejar el texto como lo escribiría un operador (solo A-Z) ---
    check(FrequencyTable<3>::normalize("hola mundo") == "HOLAMUNDO", "normalize: lowercase and spaces");
    check(FrequencyTable<3>::normalize("1, 2... 3!") == "", "normalize: digits and punctuation removed");
    check(FrequencyTable<3>::normalize("¿Qué tal, 2 días?") == "QUETALDIAS", "normalize: accents and inverted marks");
    check(FrequencyTable<3>::normalize("año") == "ANO", "normalize: ñ -> N");
    check(FrequencyTable<3>::normalize("pingüino") == "PINGUINO", "normalize: ü -> U");
    check(FrequencyTable<3>::normalize("ÁÉÍÓÚ Ñ") == "AEIOUN", "normalize: uppercase accents");
    check(FrequencyTable<3>::normalize("¡Hola!") == "HOLA", "normalize: ¡ removed");
    check(FrequencyTable<3>::normalize("Qué día") == "QUEDIA", "normalize: space does not eat the next letter");
    std::string cut = "ab";
    cut += static_cast<char>(0xC3);   // archivo cortado: primer byte de un acento sin el segundo
    check(FrequencyTable<3>::normalize(cut) == "AB", "normalize: lone 0xC3 at the end is ignored");

    // --- train: normaliza y cuenta con ventana deslizante ---
    FrequencyTable<3> trained;
    trained.train("ATAQUE");
    check(trained.getTotal() == 4, "train ATAQUE: 6 - 3 + 1 = 4 trigrams");
    check(trained.count("TAQ") == 1, "train ATAQUE: TAQ counted");

    FrequencyTable<3> tooShort;
    tooShort.train("AB");
    check(tooShort.getTotal() == 0, "train: text shorter than N adds nothing");

    FrequencyTable<3> dirty;
    dirty.train("ata que");
    check(dirty.getTotal() == 4, "train normalizes before counting");

    FrequencyTable<3> accented;
    accented.train("día");
    check(accented.count("DIA") == 1, "train handles accents");

    // --- trainFromFile: leer el corpus desde un archivo ---
    // ENIGMA_DATA_DIR lo define CMake con la ruta absoluta de data/,
    // porque ctest corre las pruebas desde build/.
    std::string corpusPath = std::string(ENIGMA_DATA_DIR) + "/corpus_es.txt";
    FrequencyTable<3> spanish;
    spanish.trainFromFile(corpusPath);
    check(spanish.getTotal() > 0, "trainFromFile: corpus has trigrams");
    check(spanish.count("QUE") > spanish.count("XYZ"), "trainFromFile: QUE is more common than XYZ");

    // Archivo que no existe.
    threw = false;
    try {
        FrequencyTable<3> missing;
        missing.trainFromFile("no_existe.txt");
    } catch (const CorruptCorpusError&) {
        threw = true;
    }
    check(threw, "trainFromFile: missing file throws CorruptCorpusError");

    // Archivo que abre bien pero no tiene letras.
    // Se crea dentro de build/ (donde corre ctest) y se cierra al terminar la línea (RAII).
    std::ofstream("empty_corpus.txt") << "123 !!!";
    threw = false;
    try {
        FrequencyTable<3> empty;
        empty.trainFromFile("empty_corpus.txt");
    } catch (const CorruptCorpusError&) {
        threw = true;
    }
    check(threw, "trainFromFile: file without letters throws CorruptCorpusError");


    std::cout << (failures == 0 ? "PASSED" : "FAILED") << std::endl;
    return failures == 0 ? 0 : 1;
}

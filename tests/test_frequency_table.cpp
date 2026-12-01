#include <iostream>
#include <string>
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


    std::cout << (failures == 0 ? "PASSED" : "FAILED") << std::endl;
    return failures == 0 ? 0 : 1;
}

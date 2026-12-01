#ifndef SCORER_HPP
#define SCORER_HPP

#include <string>
#include <vector>
#include <cmath>
#include "FrequencyTable.hpp"

// Mide qué tan parecido a un idioma real es un texto (solo letras A-Z).
// Regla para todas las hijas: MÁS ALTO = MÁS PARECIDO AL IDIOMA.
// El ataque solo conoce esta interfaz (polimorfismo): se le puede pasar
// cualquier Scorer sin cambiar el código del ataque.
class Scorer {
public:
    virtual ~Scorer() = default;
    virtual double score(const std::string& text) const = 0;
    virtual std::string name() const = 0;
};

// Índice de coincidencia: probabilidad de que dos letras tomadas al azar
// del texto sean iguales.
//   español ≈ 0.075     texto aleatorio ≈ 1/26 ≈ 0.0385
// No necesita entrenamiento, pero con textos cortos distingue poco.
class IndexOfCoincidence : public Scorer {
public:
    double score(const std::string& text) const override;
    std::string name() const override { return "IndexOfCoincidence"; }
};

// Puntaje por n-gramas: suma log10(P(n-grama)) con las frecuencias del corpus.
// Un n-grama común en español suma un número cercano a 0; uno raro, un número
// muy negativo. El texto con la suma más alta es el más "español".
template <int N>
class NGramScorer : public Scorer {
private:
    // logProb[i] = log10 de la probabilidad del n-grama con índice i.
    // Se calcula una sola vez en el constructor, porque el ataque llama a
    // score() millones de veces.
    std::vector<double> logProb;

public:
    explicit NGramScorer(const FrequencyTable<N>& table)
        : logProb(FrequencyTable<N>::SIZE) {
        // Suavizado de Laplace (+1): un n-grama que nunca apareció en el corpus
        // no tiene probabilidad 0 (log10(0) = -infinito), solo muy baja.
        const double denominator =
            static_cast<double>(table.getTotal() + FrequencyTable<N>::SIZE);
        std::string ngram(N, 'A');
        for (long long i = 0; i < FrequencyTable<N>::SIZE; i++) {
            // Convierte el índice i de vuelta a su n-grama (base 26, al revés).
            long long rest = i;
            for (int pos = N - 1; pos >= 0; pos--) {
                ngram[pos] = static_cast<char>('A' + rest % 26);
                rest /= 26;
            }
            logProb[i] = std::log10((table.count(ngram) + 1.0) / denominator);
        }
    }

    double score(const std::string& text) const override {
        // Ventana deslizante con índice "rodante": en lugar de crear un
        // substr y llamar a index() en cada posición, se actualiza el índice
        // quitando la letra que sale y agregando la que entra.
        double total = 0.0;
        long long index = 0;
        int lettersInWindow = 0;
        for (char ch : text) {
            if (ch < 'A' || ch > 'Z') {
                lettersInWindow = 0;   // algo que no es letra rompe la ventana
                index = 0;
                continue;
            }
            index = (index * 26 + (ch - 'A')) % FrequencyTable<N>::SIZE;
            if (++lettersInWindow >= N) {
                total += logProb[index];
            }
        }
        return total;
    }

    std::string name() const override { return std::to_string(N) + "-gram"; }
};

#endif

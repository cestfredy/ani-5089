#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    long long seuil = 0;
    long long cadenceMin = 0;
    int n = 0;
    if (!(std::cin >> seuil >> cadenceMin >> n)) {
        n = 0;
    }
    int attentes = 0;
    int saines = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long gpu = 0;
        long long cpu = 0;
        long long cadence = 0;
        if (!(std::cin >> nom >> gpu >> cpu >> cadence)) {
            break;
        }
        bool gpuGrand = gpu >= seuil;
        bool cpuGrand = cpu >= seuil;
        std::string verdict;
        if (gpuGrand && cpuGrand) {
            verdict = gpu >= cpu ? "LES DEUX GPU" : "LES DEUX CPU";
        } else if (gpuGrand) {
            verdict = "CARTE";
        } else if (cpuGrand) {
            verdict = "PROCESSEUR";
        } else if (cadence < cadenceMin) {
            verdict = "ATTENTE";
            ++attentes;
        } else {
            verdict = "RIEN A FAIRE";
            ++saines;
        }
        std::cout << nom << ' ' << verdict << '\n';
    }
    std::cout << "ATTENTES " << attentes << '\n';
    std::cout << "SAINES " << saines << '\n';
    return 0;
}

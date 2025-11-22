#include <iostream>
#include "jeu.h"

using std::cout;
using std::cin;
using std::endl;
using std::string;



// morceau de code récupéré de 
// https://stackoverflow.com/questions/478898/how-do-i-execute-a-command-and-get-the-output-of-the-command-within-c-using-po
// pour récupérer la sortie d'une commande bash
// utilisé pour récupérer le type de terminal utilisé (à l'aide de pstree)
#include <iostream>
#include <stdexcept>
#include <stdio.h>
#include <string>
std::string exec(const char* cmd) {
    char buffer[128];
    std::string result = "";
    FILE* pipe = popen(cmd, "r");
    if (!pipe) throw std::runtime_error("popen() failed! (essayez de lancer le programme sans pixelart");
    try {
        while (fgets(buffer, sizeof buffer, pipe) != NULL) {
            result += buffer;
        }
    } catch (...) {
        pclose(pipe);
        throw;
    }
    pclose(pipe);
    return result;
}

int main(int argc, char *argv[]) {


    // string term = exec("pstree -As $$ | awk -F \"---\" '{print $3}'");
    // cout << term << endl;

    // valgrind indique 129 bytes non libérés sur cette ligne
    Jeu jeu = Jeu(argc, argv);
    // jeu.lancement();
}


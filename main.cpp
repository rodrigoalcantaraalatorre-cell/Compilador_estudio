#include "estructuras.h"
#include <cstdio>

int main() {

    string cadena;

    static Token tokens[MAX_TOKENS];
    int numTokens = 0;

    static Error errores[MAX_ERRORES];
    int numErrores = 0;

    static Nodo nodos[MAX_TOKENS];
    int numNodos = 0;

    static Simbolo simbolos[MAX_TOKENS];
    int numSimbolos = 0;

    static Temporal temporales[MAX_TOKENS];
    int numTemporales = 0;

    int raiz = -1;

    remove("salida.txt");

    if (!leerArchivo(cadena)) {

        return 1;
    }

//lexico
    if (!analizarLexico(cadena, tokens, numTokens)) {

        return 1;
    }

    mostrarTablaLexica(tokens, numTokens);

    detectarErroresLexicos(tokens, numTokens, errores, numErrores);

    if (numErrores != 0) {

        mostrarErrores(errores, numErrores);

        return 1;
    }

    cout << "Analisis lexico correcto.\n";

//sintactico
    raiz = analizarSintactico(tokens, numTokens, errores, numErrores, nodos, numNodos);

    mostrarDerivacion(numErrores);

    if (numErrores != 0 || raiz == -1) {

        mostrarErrores(errores, numErrores);

        return 1;
    }

    cout << "Analisis sintactico correcto.\n";

    //semantico
    construirTablaSimbolos(tokens, simbolos, numSimbolos, errores, numErrores);

    string tipoResultado = analizarSemantico(nodos, numNodos, simbolos, numSimbolos, errores, numErrores, raiz);

    if (numErrores == 0) {

        solicitarValoresFaltantes(nodos, numNodos, simbolos, numSimbolos, errores, numErrores, raiz);
    }

    mostrarAnalisisSemantico(errores, numErrores);

    if (numErrores != 0) {

        return 1;
    }




    string resultado = generarCodigoIntermedio(nodos, numNodos, simbolos, numSimbolos, temporales, numTemporales, raiz);

    mostrarCodigoIntermedio(temporales, numTemporales, resultado, tipoResultado);


    if (!generarEnsamblador(simbolos, numSimbolos, temporales, numTemporales, resultado, tipoResultado)) {

        remove("salida.txt");

        cout << "No se pudo generar salida.txt\n";

        return 1;
    }

    cout << "\nEnsamblador generado correctamente.\n";

    cout << "Archivo: salida.txt\n";

    return 0;
}

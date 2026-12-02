#include "estructuras.h"

string forma;
static string pasos[MAX_PASOS];
int numPasos = 0;
int nivelParentesis = 0; // profundidad de parentesis

bool declaracion(Token tokens[], int &pos);
int crearNodo(Nodo nodos[], int &numNodos, Token t, int izquierdo, int derecho);
int expresion(Token tokens[], int numTokens, int &pos, Nodo nodos[], int &numNodos);
int termino(Token tokens[], int numTokens, int &pos, bool permiteNegativo, Nodo nodos[], int &numNodos);
int factor(Token tokens[], int numTokens, int &pos, Nodo nodos[], int &numNodos);
void generarDerivacion(Token tokens[], int inicio);
void aplicarProduccion(string simbolo, string reemplazo);
void derivarExpresion(Token tokens[], int &pos);
void errorSintactico(Token tokens[], Error errores[], int &numErrores, int pos, string mensaje);

int analizarSintactico(Token tokens[], int numTokens, Error errores[], int &numErrores, Nodo nodos[], int &numNodos) {
    int pos = 0, destino = -1, raiz = -1;
    Token asignacion;
    nivelParentesis = 0;
    numNodos = 0;
    numPasos = 0;

    // checa declaraciones al inicio (codigos 13 y 14)
    while (tokens[pos].codigo == 13 || tokens[pos].codigo == 14) {
        if (!declaracion(tokens, pos)) {
            errorSintactico(tokens, errores, numErrores, pos, "Declaracion incorrecta cerca de: ");

            // avanza hasta el siguiente ; o fin para seguir validando
            while (tokens[pos].codigo != 11 && tokens[pos].codigo != 15 && tokens[pos].codigo != 13 && tokens[pos].codigo != 14) {
                pos++;
            }
            if (tokens[pos].codigo == 11) {
                pos++;
            }
        }
    }

    // revisa si empieza con asignacion (id =)
    int inicio = pos;
    if (tokens[pos].codigo == 1 && tokens[pos+1].codigo == 8) {
        destino = crearNodo(nodos, numNodos, tokens[pos], -1, -1);
        asignacion = tokens[pos+1];
        pos = pos + 2;
    }

    // arma el arbol de la expresion
    raiz = expresion(tokens, numTokens, pos, nodos, numNodos);
    if (raiz == -1) {
        errorSintactico(tokens, errores, numErrores, pos, "Expresion incorrecta cerca de: ");
        return -1;
    }

    // valida cierre con punto y coma
    if (tokens[pos].codigo != 11) {
        errorSintactico(tokens, errores, numErrores, pos, "Se esperaba punto y coma antes de: ");
        return -1;
    }
    pos++;

    // verifica que no sobre nada despues del ;
    if (tokens[pos].codigo != 15) {
        errorSintactico(tokens, errores, numErrores, pos, "Contenido adicional no permitido: ");
        return -1;
    }

    if (numErrores != 0) {
        return -1;
    }

    // si hubo asignacion la pone como raiz del arbol
    if (destino != -1) {
        raiz = crearNodo(nodos, numNodos, asignacion, destino, raiz);
    }

    generarDerivacion(tokens, inicio);
    return raiz;
}

// formato esperado: tipo id, id = num;
bool declaracion(Token tokens[], int &pos) {
    if (tokens[pos].codigo != 13 && tokens[pos].codigo != 14) {
        return false;
    }
    pos++;

    while (true) {
        // debe venir un id
        if (tokens[pos].codigo != 1) {
            return false;
        }
        pos++;

        // si trae inicializacion (=)
        if (tokens[pos].codigo == 8) {
            pos++;
            // acepta signo negativo antes del numero
            if (tokens[pos].codigo == 5) {
                pos++;
            }
            // valida entero o decimal
            if (tokens[pos].codigo != 2 && tokens[pos].codigo != 3) {
                return false;
            }
            pos++;
        }

        // si hay coma sigue otra variable
        if (tokens[pos].codigo == 12) {
            pos++;
        } else {
            break;
        }
    }

    // cierra con ;
    if (tokens[pos].codigo == 11) {
        pos++;
        return true;
    }

    return false;
}

// mete el nodo al arreglo y regresa su indice
int crearNodo(Nodo nodos[], int &numNodos, Token t, int izquierdo, int derecho) {
    Nodo n;
    n.texto = t.lexema;
    n.codigo = t.codigo;
    n.izquierdo = izquierdo;
    n.derecho = derecho;
    n.linea = t.linea;
    n.columna = t.columna;
    n.nivel = nivelParentesis;

    nodos[numNodos] = n;
    numNodos++;
    return numNodos - 1;
}

// resuelve + y - (menor jerarquia)
int expresion(Token tokens[], int numTokens, int &pos, Nodo nodos[], int &numNodos) {
    int izquierdo = termino(tokens, numTokens, pos, true, nodos, numNodos);
    if (izquierdo == -1) {
        return -1;
    }

    while (tokens[pos].codigo == 4 || tokens[pos].codigo == 5) {
        Token operador = tokens[pos];
        pos++;

        // false porque ya no se permite signo unario despues de + o -
        int derecho = termino(tokens, numTokens, pos, false, nodos, numNodos);
        if (derecho == -1) {
            return -1;
        }
        izquierdo = crearNodo(nodos, numNodos, operador, izquierdo, derecho);
    }

    return izquierdo;
}

// resuelve * y / (mayor jerarquia)
int termino(Token tokens[], int numTokens, int &pos, bool permiteNegativo, Nodo nodos[], int &numNodos) {
    bool negativo = false;
    Token signo;

    // checa si empieza con menos unario
    if (permiteNegativo && tokens[pos].codigo == 5) {
        negativo = true;
        signo = tokens[pos];
        pos++;
    }

    int izquierdo = factor(tokens, numTokens, pos, nodos, numNodos);
    if (izquierdo == -1) {
        return -1;
    }

    // guarda el menos unario como nodo NEG
    if (negativo) {
        signo.lexema = "NEG";
        izquierdo = crearNodo(nodos, numNodos, signo, -1, izquierdo);
    }

    while (tokens[pos].codigo == 6 || tokens[pos].codigo == 7) {
        Token operador = tokens[pos];
        pos++;

        int derecho = factor(tokens, numTokens, pos, nodos, numNodos);
        if (derecho == -1) {
            return -1;
        }
        izquierdo = crearNodo(nodos, numNodos, operador, izquierdo, derecho);
    }

    return izquierdo;
}

// id, numero o parentesis
int factor(Token tokens[], int numTokens, int &pos, Nodo nodos[], int &numNodos) {
    if (tokens[pos].codigo == 1 || tokens[pos].codigo == 2 || tokens[pos].codigo == 3) {
        int nodo = crearNodo(nodos, numNodos, tokens[pos], -1, -1);
        pos++;
        return nodo;
    }

    // subexpresion entre parentesis
    if (tokens[pos].codigo == 9) {
        pos++;
        nivelParentesis++;
        int nodo = expresion(tokens, numTokens, pos, nodos, numNodos);
        nivelParentesis--;

        if (nodo == -1) {
            return -1;
        }

        // verifica que cierre el parentesis
        if (tokens[pos].codigo == 10) {
            pos++;
            return nodo;
        }
    }

    return -1;
}

// inicia derivacion desde el simbolo inicial S
void generarDerivacion(Token tokens[], int inicio) {
    numPasos = 0;
    forma = " S ";
    pasos[numPasos] = forma;
    numPasos++;

    if (tokens[inicio].codigo == 1 && tokens[inicio+1].codigo == 8) {
        aplicarProduccion("S", "id = S");
        inicio = inicio + 2;
    }
    derivarExpresion(tokens, inicio);
}

// busca el no terminal mas a la izquierda y lo sustituye
void aplicarProduccion(string simbolo, string reemplazo) {
    string buscar = " " + simbolo + " ";
    size_t posicion = forma.find(buscar);

    if (posicion != string::npos) {
        if (reemplazo == "") {
            forma.replace(posicion, buscar.length(), " ");
        } else {
            forma.replace(posicion, buscar.length(), " " + reemplazo + " ");
        }
        pasos[numPasos] = forma;
        numPasos++;
    }
}

/*
GRAMATICA:
S -> id = S
S -> num O S | num U S
S -> id O S  | id U S
S -> ( S ) O S | ( S ) U S
S -> ( S ) | - S | num | id
O -> * | /
U -> + | -
*/
void derivarExpresion(Token tokens[], int &pos) {
    // caso de signo negativo al inicio
    if (tokens[pos].codigo == 5) {
        aplicarProduccion("S", "- S");
        pos++;
    }

    string primero;
    int siguiente = pos + 1;

    // busca el parentesis que cierra para saber que operador sigue
    if (tokens[pos].codigo == 9) {
        primero = "( S )";
        int nivel = 1;

        while (nivel != 0) {
            if (tokens[siguiente].codigo == 9) {
                nivel++;
            }
            if (tokens[siguiente].codigo == 10) {
                nivel--;
            }
            siguiente++;
        }
    } else if (tokens[pos].codigo == 1) {
        primero = "id";
    } else {
        primero = "num";
    }

    // mira el token que sigue despues del primer operando
    string operador = "";
    int codigo = tokens[siguiente].codigo;

    if (codigo == 6 || codigo == 7) {
        operador = "O";
    }
    if (codigo == 4 || codigo == 5) {
        operador = "U";
    }

    // sustituye S por la produccion que toca
    if (operador.empty()) {
        aplicarProduccion("S", primero);
    } else {
        aplicarProduccion("S", primero + " " + operador + " S");
    }

    // si habia parentesis deriva primero lo de adentro
    if (tokens[pos].codigo == 9) {
        pos++;
        derivarExpresion(tokens, pos);
        pos++;
    } else {
        pos++;
    }

    // cambia O o U por el operador real y sigue por la derecha
    if (!operador.empty()) {
        aplicarProduccion(operador, tokens[pos].lexema);
        pos++;
        derivarExpresion(tokens, pos);
    }
}

// guarda el error con su linea y columna
void errorSintactico(Token tokens[], Error errores[], int &numErrores, int pos, string mensaje) {
    Error e;
    e.tipo = "SINTACTICO";
    e.descripcion = mensaje + tokens[pos].lexema;
    e.linea = tokens[pos].linea;
    e.columna = tokens[pos].columna;
    errores[numErrores] = e;
    numErrores++;
}

// imprime los pasos de la derivacion si no hubo errores
void mostrarDerivacion(int numErrores) {
    cout << "\n";
    cout << "DERIVACION POR IZQUIERDA\n\n";

    if (numErrores != 0) {
        cout << "No se genero la derivacion porque existen errores.\n";
    } else {
        for (int i = 0; i < numPasos; i++) {
            if (i != 0) {
                cout << "=> ";
            }
            cout << pasos[i] << "\n";
        }
    }
}

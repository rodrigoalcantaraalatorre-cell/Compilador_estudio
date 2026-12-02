#include "estructuras.h"

string forma;
static string pasos[MAX_PASOS];
int numPasos = 0;
int nivelParentesis = 0; //profundidad de los parentesis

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

    //validar declaraciones
    while (tokens[pos].codigo == 13 || tokens[pos].codigo == 14) {

        if (!declaracion(tokens, pos)) {

            errorSintactico(tokens, errores, numErrores, pos, "Declaracion incorrecta cerca de: ");

            while (tokens[pos].codigo != 11 && tokens[pos].codigo != 15 && tokens[pos].codigo != 13 && tokens[pos].codigo != 14) {
                pos++;
            }

            if (tokens[pos].codigo == 11) {
                pos++;
            }
        }
    }


    //RECONOCER LA ASIGNACION 
    int inicio = pos;
    if (tokens[pos].codigo == 1 && tokens[pos+1].codigo == 8) {

        destino = crearNodo(nodos, numNodos, tokens[pos], -1, -1);
        asignacion = tokens[pos+1]; //nodo final
        pos = pos + 2;
    }

    raiz = expresion(tokens, numTokens, pos, nodos, numNodos);

    if (raiz == -1) {
        errorSintactico(tokens, errores, numErrores, pos, "Expresion incorrecta cerca de: ");
        return -1;
    }


    //VALIDAR EL ;
    if (tokens[pos].codigo != 11) {
        errorSintactico(tokens, errores, numErrores, pos, "Se esperaba punto y coma antes de: ");
        return -1;
    }
    pos++;

    if (tokens[pos].codigo != 15) {
        errorSintactico(tokens, errores, numErrores, pos, "Contenido adicional no permitido: ");
        return -1;
    }

    if (numErrores != 0) {
        return -1;
    }

    if (destino != -1) {
        raiz = crearNodo(nodos, numNodos, asignacion, destino, raiz);
    }

    generarDerivacion(tokens, inicio);

    return raiz;
}


// orden gramatical entero x,y=5; 
bool declaracion(Token tokens[], int &pos) {

    // comenzar con un tipo de dato.
    if (tokens[pos].codigo != 13 && tokens[pos].codigo != 14) {
        return false;
    }

    pos++;

  
    while (true) {

        // Despues del tipo debe existir un identificador.
        if (tokens[pos].codigo != 1) {
            return false;
        }

        pos++;

        if (tokens[pos].codigo == 8) {

            pos++;

            
            if (tokens[pos].codigo == 5) {
                pos++;
            }

            // El valor inicial debe ser un numero entero o decimal 
            if (tokens[pos].codigo != 2 && tokens[pos].codigo != 3) {
                return false;
            }

            pos++;
        }

        // coma entonces otra variable
        if (tokens[pos].codigo == 12) {
            pos++;
        }
        else {
            break;
        }
    }

    //finaliza con punto y coma
    if (tokens[pos].codigo == 11) {
        pos++;
        return true;
    }

    return false;
}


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


// JERARQUIA DE OPERACIONES: expresion() reconoce sumas y restas 
//primero termino() para las mul y div
int expresion(Token tokens[], int numTokens, int &pos, Nodo nodos[], int &numNodos) {

    int izquierdo = termino(tokens, numTokens, pos, true, nodos, numNodos);

    if (izquierdo == -1) {
        return -1;
    }


    while (tokens[pos].codigo == 4 || tokens[pos].codigo == 5) {

        Token operador = tokens[pos];
        pos++;

        // derecho primero para las mul y div prioridad ante las add y sub
        int derecho = termino(tokens, numTokens, pos, false, nodos, numNodos);

        if (derecho == -1) {
            return -1;
        }
        izquierdo = crearNodo(nodos, numNodos, operador, izquierdo, derecho);
    }

    return izquierdo;
}




// Reconoce multiplicaciones, divisiones 

int termino(Token tokens[], int numTokens, int &pos, bool permiteNegativo, Nodo nodos[], int &numNodos) {

    bool negativo = false;
    Token signo;

    if (permiteNegativo && tokens[pos].codigo == 5) {
        negativo = true;
        signo = tokens[pos];
        pos++;
    }

    // numero, identificador o parentesis.
    int izquierdo = factor(tokens, numTokens, pos, nodos, numNodos);

    if (izquierdo == -1) {
        return -1;
    }

    //identificar negativo
    if (negativo) {
        signo.lexema = "NEG";
        izquierdo = crearNodo(nodos, numNodos, signo, -1, izquierdo);
    }

//mul y div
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


// Identificadores, numeros y expresiones entre parentesis
int factor(Token tokens[], int numTokens, int &pos, Nodo nodos[], int &numNodos) {

    // 1 = identificador, 2 = entero, 3 = decimal.
    if (tokens[pos].codigo == 1 || tokens[pos].codigo == 2 || tokens[pos].codigo == 3) {

        int nodo = crearNodo(nodos, numNodos, tokens[pos], -1, -1);
        pos++;
        return nodo;
    }


    // PRIORIDAD DE LOS PARENTESIS
    if (tokens[pos].codigo == 9) {

        pos++;
        nivelParentesis++;
        int nodo = expresion(tokens, numTokens, pos, nodos, numNodos);
        nivelParentesis--;

        if (nodo == -1) {
            return -1;
        }

        //cierre parentesis
        if (tokens[pos].codigo == 10) {
            pos++;
            return nodo;
        }
    }
    return -1;
}

//derivacion por izq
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


void aplicarProduccion(string simbolo, string reemplazo) {

    string buscar = " " + simbolo + " ";

    // find() busca la primera aparicion del simbolo.
    // size_t es el tipo utilizado para posiciones y longitudes.
    // Buscar la primera aparicion permite sustituir desde la izquierda.

    size_t posicion = forma.find(buscar);

    // string::npos significa que no se encontro el simbolo.
    if (posicion != string::npos) {

       
        if (reemplazo == "") {
            forma.replace(posicion, buscar.length(), " ");
        }
        else {
            forma.replace(posicion, buscar.length(), " " + reemplazo + " ");
        }
        pasos[numPasos] = forma;
        numPasos++;
    }
}

// GRAMATICA:
// S -> id = S
// S -> num O S | num U S
// S -> id O S  | id U S
// S -> ( S ) O S | ( S ) U S
// S -> ( S ) | - S | num | id
// O -> * | /
// U -> + | -

void derivarExpresion(Token tokens[], int &pos) {

    // Produccion para un signo negativo.
    if (tokens[pos].codigo == 5) {
        aplicarProduccion("S", "- S");
        pos++;
    }

    string primero;
    int siguiente = pos + 1;

    if (tokens[pos].codigo == 9) {

        primero = "( S )";
        int nivel = 1;

        // parentsis anidados busca el cierre
        while (nivel != 0) {

            if (tokens[siguiente].codigo == 9) {
                nivel++;
            }

            if (tokens[siguiente].codigo == 10) {
                nivel--;
            }

            siguiente++;
        }
    }

   
    else if (tokens[pos].codigo == 1) {
        primero = "id";
    }

    else {
        primero = "num";
    }

    string operador = "";
    int codigo = tokens[siguiente].codigo;

    if (codigo == 6 || codigo == 7) {
        operador = "O";
    }

    if (codigo == 4 || codigo == 5) {
        operador = "U";
    }

    // empty() comprueba si la cadena esta vacia.
    if (operador.empty()) {
        aplicarProduccion("S", primero);
    }
    else {
        // Formar produc
        aplicarProduccion("S", primero + " " + operador + " S");
    }

    // Deriva primero el parentesis
    if (tokens[pos].codigo == 9) {
        pos++;
        derivarExpresion(tokens, pos);
        pos++;
    }
    else {
        pos++;
    }

    if (!operador.empty()) {

        aplicarProduccion(operador, tokens[pos].lexema);
        pos++;
        derivarExpresion(tokens, pos);
    }
}

void errorSintactico(Token tokens[], Error errores[], int &numErrores, int pos, string mensaje) {

    Error e;

    e.tipo = "SINTACTICO";
    e.descripcion = mensaje + tokens[pos].lexema;
    e.linea = tokens[pos].linea;
    e.columna = tokens[pos].columna;
    errores[numErrores] = e;
    numErrores++;
}

void mostrarDerivacion(int numErrores) {

    cout << "\n";
    cout << "DERIVACION POR IZQUIERDA\n\n";

    if (numErrores != 0) {
        cout << "No se genero la derivacion porque existen errores.\n";
    }
    else {

        for (int i = 0; i < numPasos; i++) {

            if (i != 0) {
                cout << "=> ";
            }

            cout << pasos[i] << endl;
        }
    }
}

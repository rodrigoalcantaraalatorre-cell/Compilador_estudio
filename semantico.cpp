#include "estructuras.h"

// Registra las variables declaradas y evita que se repitan.
void construirTablaSimbolos(Token tokens[], Simbolo simbolos[], int &numSimbolos, Error errores[], int &numErrores) {
    int pos = 0;
    numSimbolos = 0;
    
    // Identifica que las declaraciones sean de tipo entero y decimal.
    while (tokens[pos].codigo == 13 || tokens[pos].codigo == 14) {
        string tipo = tokens[pos].lexema;
        pos++;

        // Permite declarar varias variables del mismo tipo.
        while (true) {
            Simbolo s;        
            //guarda los datos de la varibale
            s.identificador = tokens[pos].lexema;
            s.tipo = tipo;
            s.valor = "";
            s.inicializado = false;
            s.linea = tokens[pos].linea;
            s.columna = tokens[pos].columna;
            pos++;
            
            // Comprueba si la variable tiene un valor inicial.
            if (tokens[pos].codigo == 8) {
                pos++;
            // Reconoce el signo negativo.
                if (tokens[pos].codigo == 5) {
                    s.valor = "-";
                    pos++;
                }
                s.valor += tokens[pos].lexema;
                s.inicializado = true;
                pos++;
            }
            // Verifica que la variable no este declarada anteriormente.
            if (buscarSimbolo(simbolos, numSimbolos, s.identificador) != -1) {

                errorSemantico(errores, numErrores, "Variable duplicada: " + s.identificador, s.linea, s.columna);
            }
            else {
                // Agrega la variable a la tabla de simbolos.
                simbolos[numSimbolos] = s;
                numSimbolos++;
            }
            // Comprueba si existen mas variables en la declaracion.
            if (tokens[pos].codigo == 12) {
                pos++;
            }
            else {
                break;
            }
        }
        pos++;
    }
}
// ---------------------------------BUSCAR SIMBOLO---------------------------------------
// Busca una variable por su nombre y devuelve su posicion.
// Si no existe, regresa -1.
int buscarSimbolo(Simbolo simbolos[], int numSimbolos, string identificador) {
   // Recorre la tabla hasta encontrar el identificador.
    for (int i = 0; i < numSimbolos; i++) {
        if (simbolos[i].identificador == identificador) {
            return i;
        }
    }
    return -1;
}
//---------------------------------------------------------------------------------------
// ****************************REGISTRO DE ERRORES SEMANTICOS**********************************
// Guarda los errores encontrados y su ubicacion en el codigo.
void errorSemantico(Error errores[], int &numErrores, string mensaje, int linea, int columna) {
    Error e;
    e.tipo = "SEMANTICO";
    e.descripcion = mensaje;
    e.linea = linea;
    e.columna = columna;

    errores[numErrores] = e;

    // Actualiza la cantidad de errores registrados.
    numErrores++;
}



// ---------------------------------INICIAR EL ANALISIS SEMANTICO---------------------------------------------------------------------
// Valida las declaraciones y comienza el analisis del arbol.
string analizarSemantico(Nodo nodos[], int numNodos, Simbolo simbolos[], int numSimbolos, Error errores[], int &numErrores, int raiz) {
    validarDeclaraciones(simbolos, numSimbolos, errores, numErrores);
     // Analiza el arbol desde su nodo principal.
    return analizarNodo(nodos, numNodos, simbolos, numSimbolos, errores, numErrores, raiz);
}
// *************************************VALIDAR DECLARACIONES******************************************************

// Comprueba que los valores iniciales sean compatibles con su tipo.
void validarDeclaraciones(Simbolo simbolos[], int numSimbolos, Error errores[], int &numErrores) {

    for (int i = 0; i < numSimbolos; i++) {
        Simbolo s = simbolos[i];
        // Solo revisa las variables que tienen un valor inicial.
        if (s.inicializado) {

          // Evita asignar decimales a variables enteras.
            if (s.tipo == "entero" && s.valor.find('.') != string::npos) {

                errorSemantico(errores, numErrores, "No se puede asignar un decimal a un entero: " + s.identificador, s.linea, s.columna);
            }

          // Comprueba que el valor este dentro del rango permitido.
            else if (!valorRepresentable(s.valor, s.tipo)) {

                errorSemantico(errores, numErrores, "Valor fuera de rango: " + s.identificador, s.linea, s.columna);
            }
        }
    }
}



//  VALIDAR FORMATO Y RANGO NUMERICO
// Comprueba que un numero tenga un formato correcto y este dentro
// del rango permitido para valores de 16 bits.

bool valorRepresentable(string valor, string tipo) {

    long numero = 0;
    int i = 0, decimales = 0;

     // Variables para reconocer el signo y el punto decimal.
    bool negativo = false;
    bool punto = false;
    bool hayEnteros = false;

    // Rechaza cadenas vacias.
    if (valor.empty()) {

        return false;
    }

    // Reconoce si el numero es negativo.
    if (valor[0] == '-') {

        negativo = true;
        i++;
    }

    // Revisa cada caracter del numero.
    while (i < (int)valor.length()) {

        // esDigito() pertenece al lexico y reconoce del '0' al '9'.
        if (esDigito(valor[i])) {

            // Convierte el caracter a numero.
            numero = numero * 10 + (valor[i] - '0');

            // Cuenta los decimales o identifica la parte entera.
            if (punto) {

                decimales++;
            }
            else {

                hayEnteros = true;
            }

            // Evita valores demasiado grandes o mas de dos decimales.
            if (numero > 32768 || decimales > 2) {

                return false;
            }
        }

       // Permite un solo punto en numeros decimales.
        else if (valor[i] == '.' && !punto && hayEnteros && tipo == "decimal") {

            punto = true;
        }
        else {

            return false;
        }

        i++;
    }

    // Rechaza numeros sin parte entera o sin cifras decimales.
    if (!hayEnteros || (punto && decimales == 0)) {

        return false;
    }

    // Ajusta los decimales a una escala de 100.
    if (tipo == "decimal") {

        while (decimales < 2) {

            numero *= 10;
            decimales++;
        }
    }
    // Comprueba los limites de un numero de 16 bits con signo.
    if (negativo) {

        return numero <= 32768;
    }

    return numero <= 32767;
}



// BLOQUE 7. ANALIZAR LOS NODOS DEL ARBOL

// Recorre el arbol de forma recursiva para comprobar tipos,
// variables declaradas, numeros y operaciones.

string analizarNodo(Nodo nodos[], int numNodos, Simbolo simbolos[], int numSimbolos, Error errores[], int &numErrores, int pos) {

    // Comprueba que exista el nodo.
    if (pos == -1) {

        return "error";
    }

    // &n es una referencia al nodo original, no una copia.
    // Cualquier cambio en n modifica directamente nodos[pos].
    Nodo &n = nodos[pos];


    // CASO 1. IDENTIFICADORES
    //Busca la variable en la tabla de simbolos.
    if (n.codigo == 1) {

        int encontrado = buscarSimbolo(simbolos, numSimbolos, n.texto);

        // Detecta variables que no fueron declaradas.
        if (encontrado == -1) {

            errorSemantico(errores, numErrores, "Variable no declarada: " + n.texto, n.linea, n.columna);

            n.tipo = "error";
        }
        else {
            // Obtiene el tipo de la variable
            n.tipo = simbolos[encontrado].tipo;
        }

        return n.tipo;
    }


    // CASO 2. NUMEROS

    // Identifica si el numero es entero o decimal.
    if (n.codigo == 2 || n.codigo == 3) {

        if (n.codigo == 2) {

            n.tipo = "entero";
        }
        else {

            n.tipo = "decimal";
        }

          // Comprueba que el numero no exceda el rango permitido.
        if (!valorRepresentable(n.texto, n.tipo)) {

            errorSemantico(errores, numErrores, "Numero fuera de rango: " + n.texto, n.linea, n.columna);

            n.tipo = "error";
        }

        return n.tipo;
    }


    // CASO 3. NEGATIVO UNARIO
    // Identifica un signo negativo que tiene un solo operando.
    if (n.codigo == 5 && n.izquierdo == -1) {

        int hijo = n.derecho;

          // Comprueba si el operando es un numero.
        if (nodos[hijo].codigo == 2 || nodos[hijo].codigo == 3) {

            string tipo = "entero";

            if (nodos[hijo].codigo == 3) {

                tipo = "decimal";
            }
            // Une el signo negativo con el numero.
            string valor = "-" + nodos[hijo].texto;

             // Valida el rango del numero negativo.
            if (!valorRepresentable(valor, tipo)) {

                errorSemantico(errores, numErrores, "Numero fuera de rango: " + valor, n.linea, n.columna);

                tipo = "error";
            }

            nodos[hijo].tipo = tipo;
            n.tipo = tipo;
        }
        else {
            // Analiza el operando mediante recursividad.
            n.tipo = analizarNodo(nodos, numNodos, simbolos, numSimbolos, errores, numErrores, hijo);
        }

        return n.tipo;
    }


    // CASO 4. OPERACIONES Y ASIGNACIONES

    // Analiza los dos operandos de la expresion.
    string izquierdo = analizarNodo(nodos, numNodos, simbolos, numSimbolos, errores, numErrores, n.izquierdo);

    string derecho = analizarNodo(nodos, numNodos, simbolos, numSimbolos, errores, numErrores, n.derecho);

    // Si algun operando tiene errores, los transmite al nodo actual.
    if (izquierdo == "error" || derecho == "error") {

        n.tipo = "error";
    }

    // Comprueba si el nodo representa una asignacion.
    else if (n.codigo == 8) {

        // Evita asignar un decimal a una variable entera.
        if (izquierdo == "entero" && derecho == "decimal") {

            errorSemantico(errores, numErrores, "No se puede asignar un decimal a un entero.", n.linea, n.columna);

            n.tipo = "error";
        }
        else {
             // El resultado conserva el tipo de la variable destino.
            n.tipo = izquierdo;
        }
    }
    else {

        // Obtiene el tipo de resultado de la operacion.
        n.tipo = tipoOperacion(izquierdo, derecho, n.texto);
    }

    return n.tipo;
}



// BLOQUE 9. DETERMINAR EL TIPO DE UNA OPERACION

// Determina si una operacion produce un resultado entero o decimal.
string tipoOperacion(string izquierdo, string derecho, string operador) {

    // Propaga los errores de los operandos.
    if (izquierdo == "error" || derecho == "error") {

        return "error";
    }

   // La division o el uso de decimales produce un resultado decimal.
    if (operador == "/" || izquierdo == "decimal" || derecho == "decimal") {

        return "decimal";
    }
     // Si ambos operandos son enteros, devuelve un entero.
    return "entero";
}



// BLOQUE 10. BUSCAR VARIABLES SIN VALOR

// Busca variables sin inicializar y solicita sus valores al usuario.

bool solicitarValoresFaltantes(Nodo nodos[], int numNodos, Simbolo simbolos[], int numSimbolos, Error errores[], int &numErrores, int raiz) {

    int destino = -1;

    // Identifica la variable que recibira el resultado.
    if (nodos[raiz].codigo == 8) {

        destino = nodos[raiz].izquierdo;
    }
    // Recorre los nodos buscando identificadores.
    for (int i = 0; i < numNodos; i++) {

        // Ignora la variable destino de la asignacion.
        if (nodos[i].codigo == 1 && i != destino) {

            int pos = buscarSimbolo(simbolos, numSimbolos, nodos[i].texto);

            // Comprueba que la variable exista y no tenga valor.
            if (pos != -1 && !simbolos[pos].inicializado) {

                // Solicita el valor y comprueba que sea valido.
                if (!solicitarValor(simbolos[pos])) {

                    errorSemantico(errores, numErrores, "No se obtuvo el valor de: " + simbolos[pos].identificador, nodos[i].linea, nodos[i].columna);

                    return false;
                }
            }
        }
    }

    return true;
}



// BLOQUE 11. SOLICITAR EL VALOR DE UNA VARIABLE

// Pide un valor por consola y comprueba que sea valido.
bool solicitarValor(Simbolo &s) {

    string valor;
     // Repite la solicitud hasta recibir un valor correcto.
    while (true) {

        cout << "Ingrese el valor de " << s.identificador << " (" << s.tipo << "): ";

        // Comprueba que la lectura se realice correctamente.
        if (!(cin >> valor)) {

            return false;
        }

        // Valida el valor antes de guardarlo.
        if (valorRepresentable(valor, s.tipo)) {

            s.valor = valor;
            s.inicializado = true;

            return true;
        }

        cout << "Valor incorrecto o fuera de rango.\n";
        cout << "Intente nuevamente.\n";
    }
}

// Muestra si el analisis termino correctamente o si existen errores.
void mostrarAnalisisSemantico(Error errores[], int numErrores) {

    cout << "\nANALISIS SEMANTICO\n\n";
    // Si no hay errores, muestra el resultado correcto.
    if (numErrores == 0) {

        cout << "Analisis semantico correcto.\n";
        cout << "Numero de errores: 0\n";
    }
    else {
        // Muestra los errores encontrados durante el analisis.
        mostrarErrores(errores, numErrores);
    }
}

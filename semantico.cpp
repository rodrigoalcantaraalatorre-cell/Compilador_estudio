#include "estructuras.h"

// registra las variables declaradas, tipo, valor, ubicacion y checa que no duplique
void construirTablaSimbolos(Token tokens[], Simbolo simbolos[], int &numSimbolos, Error errores[], int &numErrores) {
    int pos = 0;
    numSimbolos = 0;
    // Reconoce declaraciones: 13 = entero, 14 = decimal.
    //LAS UNICAS DOS QUE SE NECESITAN: ENTERO Y DECIMAL
    
    while (tokens[pos].codigo == 13 || tokens[pos].codigo == 14) {
        string tipo = tokens[pos].lexema;
        pos++;

        // Permite declarar varias variables del mismo tipo.
        // Ejemplo: entero x, y, z;
        while (true) {
            Simbolo s;        //DECLARACION DE SIMBOLO 
            //recordar que: Simbolo para almacenar un único símbolo o carácter (como 'A', '$', 'ñ'), se utiliza el tipo de dato fundamental char. ⁠
            //---------------------------------------------------------
            // Llenamos una estructura con los datos de la variable.
            s.identificador = tokens[pos].lexema;
            s.tipo = tipo;
            s.valor = "";
            s.inicializado = false;
            s.linea = tokens[pos].linea;
            s.columna = tokens[pos].columna;
            pos++;
            //---------------------------------------------------------
            // El codigo 8 es "=". Indica que existe un valor inicial.
            if (tokens[pos].codigo == 8) {
                pos++;
                // El codigo 5 permite guardar numeros negativos.
                if (tokens[pos].codigo == 5) {
                    s.valor = "-";
                    pos++;
                }
                // += concatena el numero con el signo, si existe.
                s.valor += tokens[pos].lexema;
                s.inicializado = true;
                pos++;
            }
            // Si la busqueda regresa algo distinto de -1,
            // significa que la variable ya fue declarada.
            if (buscarSimbolo(simbolos, numSimbolos, s.identificador) != -1) {

                errorSemantico(errores, numErrores, "Variable duplicada: " + s.identificador, s.linea, s.columna);
            }
            else {
                // Guarda la variable en la tabla de simbolos.
                simbolos[numSimbolos] = s;
                numSimbolos++;
            }
            // El codigo 12 es una coma.
            // Si existe, continuamos con otra variable del mismo tipo.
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
// Utiliza una busqueda secuencial.
// Regresa la posicion de la variable dentro del arreglo.
int buscarSimbolo(Simbolo simbolos[], int numSimbolos, string identificador) {
    for (int i = 0; i < numSimbolos; i++) {
        if (simbolos[i].identificador == identificador) {
            return i;
        }
    }
    // -1 indica que la variable no existe en la tabla.
    return -1;
}
//---------------------------------------------------------------------------------------
// ****************************REGISTRO DE ERRORES SEMANTICOS**********************************
// Almacena los errores en un arreglo de estructuras.
// No detecta ni imprime errores por si sola, solamente los guarda.

void errorSemantico(Error errores[], int &numErrores, string mensaje, int linea, int columna) {
    Error e;
    e.tipo = "SEMANTICO";
    e.descripcion = mensaje;
    e.linea = linea;
    e.columna = columna;

    errores[numErrores] = e;

    // El & permite modificar el contador original del main.
    numErrores++;
}



// ---------------------------------INICIAR EL ANALISIS SEMANTICO---------------------------------------------------------------------

// Dirige el analisis en dos partes:
// 1. Validar las declaraciones.
// 2. Analizar el arbol sintactico desde su raiz.

string analizarSemantico(Nodo nodos[], int numNodos, Simbolo simbolos[], int numSimbolos, Error errores[], int &numErrores, int raiz) {
    validarDeclaraciones(simbolos, numSimbolos, errores, numErrores);
    // Regresa el tipo de dato resultante al main.
    return analizarNodo(nodos, numNodos, simbolos, numSimbolos, errores, numErrores, raiz);
}
// *************************************VALIDAR DECLARACIONES******************************************************

// Comprueba la compatibilidad entre el tipo de una variable
// y su valor inicial, ademas de verificar su rango.

void validarDeclaraciones(Simbolo simbolos[], int numSimbolos, Error errores[], int &numErrores) {

    for (int i = 0; i < numSimbolos; i++) {

        // Copia el simbolo porque solo necesitamos consultarlo.
        Simbolo s = simbolos[i];

        // Solo revisamos variables que recibieron un valor inicial.
        if (s.inicializado) {

            // find('.') busca un punto dentro del valor.
            // string::npos significa que no se encontro.
            // Si es distinto de npos, existe un punto decimal.
            // Detecta estrechamiento: entero x = 3.5;
            if (s.tipo == "entero" && s.valor.find('.') != string::npos) {

                errorSemantico(errores, numErrores, "No se puede asignar un decimal a un entero: " + s.identificador, s.linea, s.columna);
            }

            // Si el valor no es representable, registra un error.
            else if (!valorRepresentable(s.valor, s.tipo)) {

                errorSemantico(errores, numErrores, "Valor fuera de rango: " + s.identificador, s.linea, s.columna);
            }
        }
    }
}



// BLOQUE 7. VALIDAR FORMATO Y RANGO NUMERICO

// Comprueba que un numero tenga un formato correcto y pueda
// representarse utilizando 16 bits con signo en EMU8086.
// Los decimales utilizan punto fijo con una escala de 100.

bool valorRepresentable(string valor, string tipo) {

    long numero = 0;
    int i = 0, decimales = 0;

    // Variables de control del formato numerico.
    bool negativo = false;
    bool punto = false;
    bool hayEnteros = false;

    // empty() comprueba si la cadena esta vacia.
    if (valor.empty()) {

        return false;
    }

    // Reconoce el signo negativo al inicio del numero.
    if (valor[0] == '-') {

        negativo = true;
        i++;
    }

    // length() regresa la cantidad de caracteres de la cadena.
    // (int) convierte esa longitud a tipo entero.
    while (i < (int)valor.length()) {

        // esDigito() pertenece al lexico y reconoce del '0' al '9'.
        if (esDigito(valor[i])) {

            // Convierte caracteres a numeros y acumula sus digitos.
            // Restar '0' convierte, por ejemplo, '5' en 5.
            // Multiplicar por 10 desplaza los digitos anteriores.
            numero = numero * 10 + (valor[i] - '0');

            // Cuenta las cifras que aparecen despues del punto.
            if (punto) {

                decimales++;
            }
            else {

                hayEnteros = true;
            }

            // Rechaza magnitudes excesivas o mas de dos decimales.
            if (numero > 32768 || decimales > 2) {

                return false;
            }
        }

        // Acepta un punto si no existe otro, hay una parte entera
        // y el tipo permitido es decimal.
        else if (valor[i] == '.' && !punto && hayEnteros && tipo == "decimal") {

            punto = true;
        }
        else {

            return false;
        }

        i++;
    }

    // Rechaza numeros sin parte entera o sin cifras tras el punto.
    // Ejemplos: ".5", "3." o solamente "-".
    if (!hayEnteros || (punto && decimales == 0)) {

        return false;
    }

    // Completa la escala de 100 para representar los decimales.
    // 3.5: acumula 35 y multiplica una vez por 10 = 350.
    // 3.52: acumula 352 y no necesita multiplicar.
    if (tipo == "decimal") {

        while (decimales < 2) {

            numero *= 10;
            decimales++;
        }
    }

    // Rango de 16 bits con signo: -32768 hasta 32767.
    // numero contiene la magnitud, sin el signo negativo.
    if (negativo) {

        return numero <= 32768;
    }

    return numero <= 32767;
}



// BLOQUE 8. ANALIZAR LOS NODOS DEL ARBOL

// Realiza un recorrido recursivo en profundidad.
// Analiza primero los hijos para determinar el tipo del nodo padre.
// Comprueba identificadores, numeros, negativos y asignaciones.

string analizarNodo(Nodo nodos[], int numNodos, Simbolo simbolos[], int numSimbolos, Error errores[], int &numErrores, int pos) {

    // -1 indica que no existe un nodo en esa posicion.
    if (pos == -1) {

        return "error";
    }

    // &n es una referencia al nodo original, no una copia.
    // Cualquier cambio en n modifica directamente nodos[pos].
    Nodo &n = nodos[pos];


    // CASO 1. IDENTIFICADORES

    // El codigo 1 representa una variable.
    // Busca su declaracion para conocer su tipo de dato.
    if (n.codigo == 1) {

        int encontrado = buscarSimbolo(simbolos, numSimbolos, n.texto);

        // Si no existe en la tabla, la variable no fue declarada.
        if (encontrado == -1) {

            errorSemantico(errores, numErrores, "Variable no declarada: " + n.texto, n.linea, n.columna);

            n.tipo = "error";
        }
        else {

            // Recupera el tipo de dato de la tabla de simbolos.
            n.tipo = simbolos[encontrado].tipo;
        }

        return n.tipo;
    }


    // CASO 2. NUMEROS

    // Utiliza los codigos del lexico para determinar el tipo.
    // 2 = numero entero, 3 = numero decimal.
    if (n.codigo == 2 || n.codigo == 3) {

        if (n.codigo == 2) {

            n.tipo = "entero";
        }
        else {

            n.tipo = "decimal";
        }

        // Comprueba el rango del numero individual.
        if (!valorRepresentable(n.texto, n.tipo)) {

            errorSemantico(errores, numErrores, "Numero fuera de rango: " + n.texto, n.linea, n.columna);

            n.tipo = "error";
        }

        return n.tipo;
    }


    // CASO 3. NEGATIVO UNARIO

    // El signo menos tiene codigo 5.
    // Se diferencia de una resta porque no tiene hijo izquierdo.
    // Una resta tiene dos hijos y un negativo solamente uno.
    if (n.codigo == 5 && n.izquierdo == -1) {

        int hijo = n.derecho;

        // Si el hijo es un numero, valida el negativo completo.
        if (nodos[hijo].codigo == 2 || nodos[hijo].codigo == 3) {

            string tipo = "entero";

            if (nodos[hijo].codigo == 3) {

                tipo = "decimal";
            }

            // Concatena el signo con el numero antes de validarlo.
            // Permite comprobar correctamente casos como -32768.
            string valor = "-" + nodos[hijo].texto;

            if (!valorRepresentable(valor, tipo)) {

                errorSemantico(errores, numErrores, "Numero fuera de rango: " + valor, n.linea, n.columna);

                tipo = "error";
            }

            // El nodo negativo y su hijo tienen el mismo tipo.
            nodos[hijo].tipo = tipo;
            n.tipo = tipo;
        }
        else {

            // Si el hijo es una variable o expresion,
            // utiliza recursividad para determinar su tipo.
            n.tipo = analizarNodo(nodos, numNodos, simbolos, numSimbolos, errores, numErrores, hijo);
        }

        return n.tipo;
    }


    // CASO 4. OPERACIONES Y ASIGNACIONES

    // La funcion se llama a si misma para analizar ambos hijos.
    // Cada llamada regresa el tipo de dato del nodo analizado.
    // Los numeros e identificadores permiten terminar la recursion.

    string izquierdo = analizarNodo(nodos, numNodos, simbolos, numSimbolos, errores, numErrores, n.izquierdo);

    string derecho = analizarNodo(nodos, numNodos, simbolos, numSimbolos, errores, numErrores, n.derecho);

    // Propaga los errores de los hijos hacia el nodo padre.
    if (izquierdo == "error" || derecho == "error") {

        n.tipo = "error";
    }

    // El codigo 8 representa una asignacion.
    else if (n.codigo == 8) {

        // Detecta estrechamiento:
        // Variable destino entera y expresion de tipo decimal.
        if (izquierdo == "entero" && derecho == "decimal") {

            errorSemantico(errores, numErrores, "No se puede asignar un decimal a un entero.", n.linea, n.columna);

            n.tipo = "error";
        }
        else {

            // Permite ensanchamiento de entero a decimal
            // y asignaciones entre tipos iguales.
            // El resultado toma el tipo de la variable destino.
            n.tipo = izquierdo;
        }
    }
    else {

        // Si es una operacion aritmetica, determina su tipo.
        n.tipo = tipoOperacion(izquierdo, derecho, n.texto);
    }

    return n.tipo;
}



// BLOQUE 9. DETERMINAR EL TIPO DE UNA OPERACION

// Contiene las reglas de tipos para las operaciones aritmeticas.
// No realiza operaciones matematicas, solamente clasifica su tipo.

string tipoOperacion(string izquierdo, string derecho, string operador) {

    if (izquierdo == "error" || derecho == "error") {

        return "error";
    }

    // Una division siempre produce un tipo decimal.
    // Si un operando es decimal, el resultado tambien es decimal.
    if (operador == "/" || izquierdo == "decimal" || derecho == "decimal") {

        return "decimal";
    }

    // Las sumas, restas y multiplicaciones entre enteros
    // producen un resultado de tipo entero.
    return "entero";
}



// BLOQUE 10. BUSCAR VARIABLES SIN VALOR

// Recorre los nodos buscando variables declaradas sin inicializar.
// Excluye el nodo destino de la asignacion porque recibira el resultado.

bool solicitarValoresFaltantes(Nodo nodos[], int numNodos, Simbolo simbolos[], int numSimbolos, Error errores[], int &numErrores, int raiz) {

    int destino = -1;

    // Obtiene la posicion de la variable destino.
    if (nodos[raiz].codigo == 8) {

        destino = nodos[raiz].izquierdo;
    }

    for (int i = 0; i < numNodos; i++) {

        // Busca identificadores excepto el nodo destino.
        if (nodos[i].codigo == 1 && i != destino) {

            int pos = buscarSimbolo(simbolos, numSimbolos, nodos[i].texto);

            // Comprueba que la variable exista y no tenga valor.
            // !inicializado significa que inicializado es false.
            if (pos != -1 && !simbolos[pos].inicializado) {

                // Solicita un valor y registra un error si falla la lectura.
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

// Solicita valores por consola hasta recibir uno valido.
// Simbolo &s permite modificar directamente la tabla de simbolos.

bool solicitarValor(Simbolo &s) {

    string valor;

    while (true) {

        cout << "Ingrese el valor de " << s.identificador << " (" << s.tipo << "): ";

        // Comprueba si fallo la lectura de cin.
        if (!(cin >> valor)) {

            return false;
        }

        // Valida el formato, tipo permitido y rango del valor.
        if (valorRepresentable(valor, s.tipo)) {

            s.valor = valor;
            s.inicializado = true;

            return true;
        }

        cout << "Valor incorrecto o fuera de rango.\n";
        cout << "Intente nuevamente.\n";
    }
}


void mostrarAnalisisSemantico(Error errores[], int numErrores) {

    cout << "\nANALISIS SEMANTICO\n\n";

    if (numErrores == 0) {

        cout << "Analisis semantico correcto.\n";
        cout << "Numero de errores: 0\n";
    }
    else {

        mostrarErrores(errores, numErrores);
    }
}

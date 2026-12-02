
// BLOQUE 1. LIBRERIAS

#include "estructuras.h"



// BLOQUE 2. GENERAR CODIGO INTERMEDIO

// Recibe el arbol sintactico con los tipos de datos
// establecidos por el semantico.
//
// Genera codigo de tres direcciones mediante registros
// similares a cuadruplos: resultado, operandos y operacion.
//
// Utiliza un metodo iterativo, no recursivo.

string generarCodigoIntermedio(Nodo nodos[], int numNodos, Simbolo simbolos[], int numSimbolos, Temporal temporales[], int &numTemporales, int raiz) {

    numTemporales = 0;

    // Si no existe una raiz, no hay arbol que procesar.
    if (raiz == -1) {

        return "";
    }

    // contador genera los nombres T1, T2, T3...
    int contador = 1;

    // Obtiene el nivel mas profundo de los parentesis.
    int maximo = obtenerNivelMaximo(nodos, numNodos);


    // PARTE 1. CREAR EL ARREGLO DE REFERENCIAS

    // Relaciona cada posicion del arbol con un numero,
    // identificador o temporal.
    // Permite utilizar el resultado de una operacion en otra.

    string referencias[MAX_TOKENS];

    for (int i = 0; i < numNodos; i++) {

        // 1 = identificador, 2 = entero, 3 = decimal.
        // Inicialmente solo guarda los operandos del arbol.

        if (nodos[i].codigo == 1 || nodos[i].codigo == 2 || nodos[i].codigo == 3) {

            referencias[i] = nodos[i].texto;
        }
    }


    // PARTE 2. RECORRER LAS OPERACIONES

    // JERARQUIA:
    // El primer for recorre los niveles de parentesis
    // desde el mas profundo hasta el nivel cero.
    //
    // El segundo for aprovecha el orden de los nodos
    // construido anteriormente por el sintactico.

    for (int nivel = maximo; nivel >= 0; nivel--) {

        for (int i = 0; i < numNodos; i++) {

            // continue salta la iteracion actual del for.
            // Solo procesa nodos del nivel correspondiente.

            if (nodos[i].nivel != nivel) {

                continue;
            }

            // Ignora identificadores y numeros porque
            // ya se guardaron en referencias[].
            // La asignacion (codigo 8) se procesa al final.

            if (nodos[i].codigo == 1 || nodos[i].codigo == 2 ||
                nodos[i].codigo == 3 || nodos[i].codigo == 8) {

                continue;
            }

            // Recupera las posiciones de los operandos.
            int izq = nodos[i].izquierdo;
            int der = nodos[i].derecho;


            // PARTE 3. MANEJAR NUMEROS NEGATIVOS

            // Si NEG tiene como hijo un numero, concatena
            // el signo menos directamente con su referencia.
            // Ejemplo: "-" + "5" = "-5".
            // Evita generar un temporal innecesario.

            if (nodos[i].texto == "NEG" &&
                (nodos[der].codigo == 2 || nodos[der].codigo == 3)) {

                referencias[i] = "-" + referencias[der];

                continue;
            }


            // PARTE 4. CONSTRUIR UN TEMPORAL

            // Estructura que almacena una instruccion intermedia.
            Temporal t;

            // Genera un nombre disponible: T1, T2, T3...
            t.nombre = nombreTemporal(contador, simbolos, numSimbolos);

            // Traduce el operador a su instruccion correspondiente.
            // Ejemplo: "*" se convierte en "MUL".
            t.operacion = obtenerOperacion(nodos[i].texto);

            // Recupera el tipo resultante determinado por el semantico.
            t.tipo = nodos[i].tipo;


            // NEGATIVO UNARIO

            // Negar una variable o expresion requiere un solo operando.
            // Por eso operando2 y tipo2 se dejan vacios.

            if (nodos[i].texto == "NEG") {

                t.operando1 = referencias[der];
                t.operando2 = "";

                t.tipo1 = nodos[der].tipo;
                t.tipo2 = "";
            }
            else {


                // OPERACIONES BINARIAS

                // Recupera los operandos mediante referencias[].
                // Pueden ser numeros, variables o temporales anteriores.

                t.operando1 = referencias[izq];
                t.operando2 = referencias[der];

                // Guarda los tipos de ambos operandos.
                // El generador ASM los necesita para realizar
                // conversiones entre enteros y decimales.

                t.tipo1 = nodos[izq].tipo;
                t.tipo2 = nodos[der].tipo;
            }


            // PARTE 5. GUARDAR EL TEMPORAL

            // Almacena la instruccion completa en el arreglo.
            temporales[numTemporales] = t;

            numTemporales++;

            // INSTRUCCION FUNDAMENTAL:
            // Relaciona el nodo de la operacion con su temporal.
            // Permite que las siguientes operaciones lo utilicen.
            // Ejemplo: referencias[4] = "T1".

            referencias[i] = t.nombre;
        }
    }


    // PARTE 6. GENERAR LA ASIGNACION FINAL

    // El codigo 8 representa "=".
    // Se procesa al final porque primero necesitamos
    // generar todos los temporales de la expresion.

    if (nodos[raiz].codigo == 8) {

        // izq contiene la posicion de la variable destino.
        // der contiene la posicion del resultado de la expresion.

        int izq = nodos[raiz].izquierdo;
        int der = nodos[raiz].derecho;

        Temporal t;

        t.nombre = nombreTemporal(contador, simbolos, numSimbolos);

        // operando1 es la variable que recibe el resultado.
        // operando2 es el valor o temporal que se le asignara.

        t.operando1 = referencias[izq];
        t.operando2 = referencias[der];

        // MOV representa la asignacion de un valor.
        t.operacion = "MOV";

        t.tipo = nodos[raiz].tipo;

        // Conserva los tipos del destino y del resultado.
        // Permite al generador ASM saber si debe convertir
        // un entero a decimal.

        t.tipo1 = nodos[izq].tipo;
        t.tipo2 = nodos[der].tipo;

        temporales[numTemporales] = t;

        numTemporales++;

        // La referencia final es la variable destino,
        // porque ahi se almacenara el resultado en ASM.

        referencias[raiz] = referencias[izq];
    }

    // Regresa el nombre de la variable, temporal o valor final.
    // No regresa el resultado matematico de las operaciones.

    return referencias[raiz];
}



// BLOQUE 3. OBTENER EL NIVEL MAXIMO

// Busca la mayor profundidad de parentesis del arbol.
// Utiliza el campo nivel establecido por el sintactico.
//
// Sin parentesis: nivel 0.
// Un parentesis: nivel 1.
// Parentesis anidados: nivel 2, 3, etc.

int obtenerNivelMaximo(Nodo nodos[], int numNodos) {

    int maximo = 0;

    for (int i = 0; i < numNodos; i++) {

        // Conserva el nivel mas grande encontrado.
        if (nodos[i].nivel > maximo) {

            maximo = nodos[i].nivel;
        }
    }

    return maximo;
}



// BLOQUE 4. GENERAR NOMBRES DE TEMPORALES

// Genera nombres consecutivos T1, T2, T3...
// Evita que coincidan con variables declaradas por el usuario.
//
// &contador conserva los incrementos entre llamadas.

string nombreTemporal(int &contador, Simbolo simbolos[], int numSimbolos) {

    string nombre;

    // do while ejecuta al menos una vez su contenido,
    // porque primero necesitamos generar un nombre.

    do {

        // to_string() convierte un numero en una cadena.
        // Ejemplo: "T" + to_string(1) = "T1".

        nombre = "T" + to_string(contador);

        contador++;

    // Si el nombre ya existe en la tabla de simbolos,
    // genera otro hasta encontrar uno disponible.
    // buscarSimbolo() pertenece al semantico.

    } while (buscarSimbolo(simbolos, numSimbolos, nombre) != -1);

    return nombre;
}



// BLOQUE 5. TRADUCIR LAS OPERACIONES

// Convierte los simbolos del lenguaje en instrucciones
// del codigo intermedio.
//
// No realiza las operaciones matematicas.

string obtenerOperacion(string operador) {

    if (operador == "+") {

        return "ADD";
    }

    if (operador == "-") {

        return "SUB";
    }

    if (operador == "*") {

        return "MUL";
    }

    if (operador == "/") {

        return "DIV";
    }

    if (operador == "NEG") {

        return "NEG";
    }

    if (operador == "=") {

        return "MOV";
    }

    return "";
}



// BLOQUE 6. MOSTRAR CODIGO INTERMEDIO

// Recorre el arreglo de temporales e imprime
// las instrucciones que ya fueron generadas.
//
// No crea temporales, solamente los muestra.

void mostrarCodigoIntermedio(Temporal temporales[], int numTemporales, string resultado, string tipoResultado) {

    cout << "\nCODIGO INTERMEDIO\n\n";

    // empty() comprueba si la cadena esta vacia.
    // Si no existe una referencia final, no se genero codigo.

    if (resultado.empty()) {

        cout << "No se genero codigo intermedio.\n";

        return;
    }

    for (int i = 0; i < numTemporales; i++) {

        cout << temporales[i].nombre << " = " << temporales[i].operando1;

        // Solo imprime una coma y el segundo operando
        // cuando la instruccion tiene dos operandos.
        // NEG solamente necesita uno.

        if (!temporales[i].operando2.empty()) {

            cout << "," << temporales[i].operando2;
        }

        cout << " " << temporales[i].operacion << endl;
    }
}

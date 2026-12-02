#include "estructuras.h"
#include <iomanip>

bool leerArchivo(string &cadena) {

    ifstream archivo("entrada.txt");
    char caracter;

    if (!archivo.is_open()) {
        cout << "Error al abrir entrada.txt" << endl;
        return false;
    }

    cadena = "";
    // get() lee caracter por caracter, incluyendo espacios y saltos de linea, hasta llegar al final del archivo.
    while (archivo.get(caracter)) {

        if (cadena.length() >= 8192) {
            cout << "Entrada demasiado larga: maximo 8192 caracteres.\n";   //SE AÑADE LIMITE DE LONGITUD
            return false;
        }
        cadena = cadena + caracter;
    }
//AL HACER VALIDACION SE CIERRA Y SE RETORNA EL TRUE 
    archivo.close();
    return true;
}
//---------------------------------------------------------------------------------
//----------------------SECCION SEGUIMIENTO DE TOKENS------------------------------
bool esLetra(char c) {        //SEGUN EL LEXICO, ACEPTARA (a-z, A-Z) +
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}
bool esDigito(char c) {
    return c >= '0' && c <= '9';
}
//----------------------------------------------------------------------------------

// Reconoce los lexemas, los clasifica y los guarda como tokens.
bool analizarLexico(string cadena, Token tokens[], int &numTokens) {
    int i = 0, linea = 1, columna = 1;
    int longitud = cadena.length();
    numTokens = 0;
//--------------------------------------------COMPROBACION----------------------------------------------------------------
    while (i < longitud) {
        //Mientras... if hace la comprobacion de la cadena ingresada...
        if (numTokens >= MAX_TOKENS - 1 && cadena[i] != ' ' && cadena[i] != '\t' && cadena[i] != '\r' && cadena[i] != '\n') {
            cout << "Entrada demasiado larga: maximo 511 tokens.\n";
            return false;
        }
        //------------------------------------------------------------------------------------------------------------------
        Token t;

        t.linea = linea;
        t.columna = columna;

        //IDENTIFICADORES Y PALABRAS RESERVADAS
        if (esLetra(cadena[i])) {

            string palabra = "";

            // Agrupa todos los caracteres que forman el lexema.
            while (i < longitud && (esLetra(cadena[i]) || esDigito(cadena[i]) || cadena[i] == '_')) {
                palabra = palabra + cadena[i];
                i++;
                columna++;
            }
            t.lexema = palabra;
            //--------------------------------------------CLASIFICACION SEGUN TABLA---------------------------------
            if (palabra == "entero") { 
                t.tipo = "TIPO_ENTERO";
                t.codigo = 13; 
            }
            else if (palabra == "decimal") {
                t.tipo = "TIPO_DECIMAL"; 
                t.codigo = 14; 
            }
            else { 
                t.tipo = "IDENTIFICADOR"; 
                t.codigo = 1; 
            }
//--------------------------------------------------------------------------------------------------
            tokens[numTokens] = t;
            numTokens++;
        }

//----------------------------------------------NUMEROS ENTEROS Y DECIMALES---------------------------------------------------------
        else if (esDigito(cadena[i]) || cadena[i] == '.' || cadena[i] == '_') {

            string numero = "";
            int puntos = 0, decimales = 0;
            bool valido = esDigito(cadena[i]);

            while (i < longitud && (esDigito(cadena[i]) || cadena[i] == '.' || esLetra(cadena[i]) || cadena[i] == '_')) {
                if (cadena[i] == '.') {
                    puntos++;
                }
                else if (esDigito(cadena[i])) {

                    if (puntos > 0) {
                        decimales++;
                    }
                }
                else {
                    valido = false;
                }

                numero = numero + cadena[i];
                i++;
                columna++;
            }
    //--------------------Implementación de posible correccion de error---------------------------
            // Rechaza mas de un punto, mas de dos decimales o un punto sin decimales
            if (puntos > 1 || decimales > 2 || (puntos == 1 && decimales == 0)) {
                valido = false;
            }

            t.lexema = numero;
    //---------------------------------SEGUN TABLA DE SIMBOLOS----------------------------------------        
    //clasificacion de entero y decimal 
            if (!valido) { 
                t.tipo = "ERROR";
                t.codigo = 0; 
            } 
            else if (puntos == 0) { 
                t.tipo = "NUM_ENTERO"; 
                t.codigo = 2; 
            }
            else { 
                t.tipo = "NUM_DECIMAL"; 
                t.codigo = 3; 
            }
            tokens[numTokens] = t;
            numTokens++;
        }
        // salto de linea 
        else if (cadena[i] == '\n') {
            linea++;
            columna = 1;
            i++;
        }
    //---------------------DETECTANDO ESPACIOS----------------------------------
        // ESPACIOS ignorar
        else if (cadena[i] == ' ' || cadena[i] == '\t' || cadena[i] == '\r') { //NO SOLO IDENTIFICARA ESPACIOS, CADENA VACIA, ETC
            i++;
            columna++;
        }
    //---------------------------------------------------------------------------
       
        //------------------------CLASIFICACION DE OPERADORES----------------------------- 
        else {
            t.lexema = cadena[i];
            switch (cadena[i]) {
            //----------------------DETECTANDO LOS TIPOS DE OP. CLASIFICANDO PARA LA TABLA QUE GENERE-----------------------------
                case '+': t.tipo = "SUMA"; t.codigo = 4; break;
                case '-': t.tipo = "RESTA"; t.codigo = 5; break;
                case '*': t.tipo = "MULTIPLICACION"; t.codigo = 6; break;
                case '/': t.tipo = "DIVISION"; t.codigo = 7; break;
                case '=': t.tipo = "ASIGNACION"; t.codigo = 8; break;
                case '(': t.tipo = "PARENTESIS_IZQ"; t.codigo = 9; break;
                case ')': t.tipo = "PARENTESIS_DER"; t.codigo = 10; break;
                case ';': t.tipo = "PUNTO_COMA"; t.codigo = 11; break;
                case ',': t.tipo = "COMA"; t.codigo = 12; break;
                default: t.tipo = "ERROR"; t.codigo = 0; break;
            }
            tokens[numTokens++] = t;
            i++;
            columna++;
        }
    }

    // EOF (FINAL DEL ARCHIVO )para indicar que no hay mas tokens       *****ASISTENCIA 02**************

    Token t;
    t.lexema = "EOF"; 
    t.tipo = "FIN_ARCHIVO"; 
    t.codigo = 15;
    t.linea = linea; 
    t.columna = columna;

    tokens[numTokens] = t;
    numTokens++;
//---------------------------------------------------------------------------

    //TIPOS DE DATOS Y 'REGLAS'
    string tipoDeclaracion = "";

    for (int j = 0; j < numTokens; j++) {

        tokens[j].tipoDato = "-";
        tokens[j].regla = "-";
        switch (tokens[j].codigo) {

            case 13:
                tipoDeclaracion = "int";
                tokens[j].tipoDato = "int";
                break;
            case 14:
                tipoDeclaracion = "float";
                tokens[j].tipoDato = "float";
                break;
            case 1:
                tokens[j].regla = "idem";
                if (tipoDeclaracion != "") {
                    tokens[j].tipoDato = tipoDeclaracion;
                }
                else {
                    for (int k = j - 1; k >= 0; k--) {
                        if (tokens[k].lexema == tokens[j].lexema && tokens[k].codigo == 1) {
                            tokens[j].tipoDato = tokens[k].tipoDato;
                            break;
                        }
                    }
                }
                break;
            //-------------------------------------------------------------------------------------
            //------------------------***ASISTENCIA 03***-----------------------------------------
            //----------------------------NUMEROS ENTEROS Y DECIMALES------------------------------
            case 2:
                tokens[j].tipoDato = "int";
                tokens[j].regla = "idem";
                break;
            case 3:
                tokens[j].tipoDato = "float";
                tokens[j].regla = "idem";
                break;
            // REGLAS DE LAS OPERACIONES
            case 4:
                tokens[j].tipoDato = "num";
                tokens[j].regla = "num,num ADD";
                break;
            case 5:
                tokens[j].tipoDato = "num";
                tokens[j].regla = "num,num SUB";
                break;
            case 6:
                tokens[j].tipoDato = "num";
                tokens[j].regla = "num,num MUL";
                break;
            case 7:
                tokens[j].tipoDato = "num";
                tokens[j].regla = "num,num DIV";
                break;
            case 8:
                tokens[j].regla = "MOV";
                break;
            case 11:
                tipoDeclaracion = "";
                break;
        }
    }
    return true;
}
//--------------------------FIN DE CLASIFICACION DE 'REGLAS'------------------------------------


//************************************************************************************************
//--------------------------------TABLA LEXICA----------------------------------------------------
void mostrarTablaLexica(Token tokens[], int numTokens) {

    cout << "\nTABLA LEXICA\n\n";
    cout << left
         << setw(15) << "LEXEMA"
         << setw(20) << "TOKEN"
         << setw(15) << "TIPO DE DATO"
         << setw(20) << "REGLA"
         << setw(10) << "CODIGO"
         << setw(10) << "LINEA"
         << "COLUMNA\n";

    for (int i = 0; i < numTokens; i++) {

        cout << left
             << setw(15) << tokens[i].lexema
             << setw(20) << tokens[i].tipo
             << setw(15) << tokens[i].tipoDato
             << setw(20) << tokens[i].regla
             << setw(10) << tokens[i].codigo
             << setw(10) << tokens[i].linea
             << tokens[i].columna << endl;
    }
}
//------------------DETECCION DE ERRORES LEXICOS Y EXCEPCIONES-------------------------------------
void detectarErroresLexicos(Token tokens[], int numTokens, Error errores[], int &numErrores) {

    for (int i = 0; i < numTokens; i++) {

        if (tokens[i].codigo == 0) {        //detectar un token == 0 mandara un e, en este caso, error. llamara al objeto
            Error e;
            
            e.tipo = "LEXICO";            //LLAMAMOS A LOS TIPOS DE CLASIFICACION DEPENDIENDO EL ERROR 
            e.descripcion = "Lexema no valido: " + tokens[i].lexema;
            e.linea = tokens[i].linea; e.columna = tokens[i].columna;
            errores[numErrores] = e;
            numErrores++;
        }
    }
}
//-------------------------------------------------------------------------------------------------------------

//*****************************************************************************************************************************************
//------------------------------------------------------RESUMEN DE ERRORES PARA EL USUARIO-------------------------------------------------

void mostrarErrores(Error errores[], int numErrores) {
    cout << "\n";
    if (numErrores == 0) cout  << "No se encontraron errores.\n";        //Termina de hacer el recorrido y mostrara si hay error o no los hay. 
    for (int i = 0; i < numErrores; i++) {
        cout << "Error " << i+1 << "\nTipo: " << errores[i].tipo        //Al detectar un error mostrará en que parte viene el error. 
                << "\nDescripcion: " << errores[i].descripcion
                << "\nLinea: " << errores[i].linea
                << "\nColumna: " << errores[i].columna
                << "\n------------------------\n";
    }
}
//*****************************************************************************************************************************************

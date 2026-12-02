#ifndef ESTRUCTURAS_H //lo hacemos .h porque necesitamos que todos lo reconozcan
#define ESTRUCTURAS_H //evitar que se compile repetidamente 
#include <iostream>
#include <string>
#include <fstream> //leer y escribir archivos de texto
using namespace std;

const int MAX_TOKENS = 512;  
const int MAX_ERRORES = 2 * MAX_TOKENS; 
const int MAX_PASOS = 8 * MAX_TOKENS + 16;  

struct Token {
    string lexema, tipo, tipoDato, regla;
    int codigo, linea, columna;
};

struct Simbolo { //esta declarada o no su valor
    string identificador, tipo, valor; //decimal o entero el tipo
    int columna, linea;
    bool inicializado;
};

struct Error {
    string tipo, descripcion;
    int linea, columna;
};

struct Nodo {
    string texto,tipo;
    int codigo, izquierdo, derecho, linea, columna, nivel;
};

struct Temporal{
    string nombre, operando1, operando2, operacion;
    string tipo, tipo1, tipo2;
};

bool leerArchivo(string &cadena); //obtener la cadena (entrada)
bool esLetra(char c);
bool esDigito(char c);
bool analizarLexico(string cadena, Token tokens[], int &numTokens);
void mostrarTablaLexica(Token tokens[], int numTokens);
void detectarErroresLexicos(Token tokens[], int numTokens, Error errores[], int &numErrores);
void mostrarErrores(Error errores[], int numErrores);
int analizarSintactico(Token tokens[], int numTokens, Error errores[], int &numErrores, Nodo nodos[], int &numNodos);
void mostrarDerivacion(int numErrores);
void construirTablaSimbolos(Token tokens[], Simbolo simbolos[], int &numSimbolos, Error errores[], int &numErrores);
int buscarSimbolo(Simbolo simbolos[], int numSimbolos, string identificador);
void errorSemantico(Error errores[], int &numErrores, string mensaje, int linea, int columna);
string analizarSemantico(Nodo nodos[], int numNodos, Simbolo simbolos[], int numSimbolos, Error errores[], int &numErrores, int raiz);
void validarDeclaraciones(Simbolo simbolos[], int numSimbolos, Error errores[], int &numErrores);
bool valorRepresentable(string valor, string tipo);
string analizarNodo(Nodo nodos[], int numNodos, Simbolo simbolos[], int numSimbolos, Error errores[], int &numErrores, int pos);
string tipoOperacion(string izquierdo, string derecho, string operador);
bool solicitarValoresFaltantes(Nodo nodos[], int numNodos, Simbolo simbolos[], int numSimbolos, Error errores[], int &numErrores, int raiz);
bool solicitarValor(Simbolo &s);
void mostrarAnalisisSemantico(Error errores[], int numErrores);
string generarCodigoIntermedio(Nodo nodos[], int numNodos, Simbolo simbolos[], int numSimbolos, Temporal temporales[], int &numTemporales, int raiz);
int obtenerNivelMaximo(Nodo nodos[], int numNodos);
string nombreTemporal(int &contador, Simbolo simbolos[], int numSimbolos);
string obtenerOperacion(string operador);
void mostrarCodigoIntermedio(Temporal temporales[], int numTemporales, string resultado, string tipoResultado);
bool generarEnsamblador(Simbolo simbolos[], int numSimbolos, Temporal temporales[], int numTemporales, string resultado, string tipoResultado);
void traducirTemporal(ofstream &archivo, Simbolo simbolos[], int numSimbolos, Temporal temporales[], int numTemporales, int i);
string operandoAsm(string operando, string tipo, Simbolo simbolos[], int numSimbolos, Temporal temporales[], int numTemporales);
string convertirNumero(string valor, string tipo);
void cargarDecimal32(ofstream &archivo, string operando, string tipo);
void escribirRutinasImpresion(ofstream &archivo);
void declararVariablesAsm(ofstream &archivo, Simbolo simbolos[], int numSimbolos, Temporal temporales[], int numTemporales);

#endif
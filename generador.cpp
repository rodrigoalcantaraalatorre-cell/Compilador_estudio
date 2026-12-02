#include "estructuras.h"
#include <cmath>

bool generarEnsamblador(Simbolo simbolos[], int numSimbolos, Temporal temporales[], int numTemporales, string resultado, string tipoResultado) {
    //En caso de que el resultado sea igual a un empty (nada, nulo, vacio) regresa un false.
    if (resultado.empty()) {
        return false;
    }
    ofstream archivo("salida.txt");
    if (!archivo) {
        cout << "Error al crear salida.txt\n";
        return false;
    }
//-------------------------------SE DECIDE ESTRUCTURAR EL CODIGO PARA EMU8086 EN UN FORMATO "EMPTY" EL CUAL ES NECESARIO DECLARAR ORG-----------------"
    //En comparacion de usar el EXE TEMPLETE que ya viene de cajon toda la estructura 
    archivo << "ORG 100H\n\n";    //el código se cargará en la memoria en el desplazamiento (offset) 100h (256 bytes).
    archivo << "PUSH CS\n";       //Decrementa el registro SP en 2 y almacena el valor de la fuente (registro, segmento o memoria) en la dirección SS:SP.
    archivo << "POP DS\n";        //Lee el valor de la dirección SS:SP, lo transfiere al destino (debe ser un registro o memoria) y luego incrementa el registro SP en 2.

    for (int i = 0; i < numTemporales; i++) {
        traducirTemporal(archivo, simbolos, numSimbolos, temporales, numTemporales, i);
    }
//----------------------------COMENZAMOS A REALIZAR EL GENERADOR DEL ARCHIVO .TXT PARA EL EMU8086----------------------------------------------
    string valor = operandoAsm(resultado, tipoResultado, simbolos, numSimbolos, temporales, numTemporales);

    archivo << "\n; RESULTADO FINAL\n";
    archivo << "    MOV AX, " << valor << endl;
    archivo << "    MOV [RESULTADO_FINAL], AX\n";
    archivo << "    MOV AH, 09H\n";    //Recordemos que mov ah, 09h es para hacer una impresion en pantalla 
    archivo << "    MOV DX, OFFSET MSG_RESULTADO\n"; //Recordemos que utilizando la plantilla empty, es necesario agregar este tipo de sintaxis
    archivo << "    INT 21H\n";     //Interrupcion 21h
    archivo << "    MOV AX, [RESULTADO_FINAL]\n";    //Se transfiere del resultado final al AX
    if (tipoResultado == "entero") {
        archivo << "    CALL IMPRIMIR_ENTERO\n"; //SE LLAMA A IMPRIMIR ENTERO
    }
    else {
        archivo << "    CALL IMPRIMIR_DECIMAL\n";    //SE LLAMA A IMPRIMIR DECIMAL 
    }
    archivo << "    MOV AH, 02H\n";    //MOV AH, 02H es para imprimir un caracter o simbolo
    archivo << "    MOV DL, 13\n";    //MOV DL, 13 imprimira el 13 pero es necesario moverlo al dl para que sea detectado
    archivo << "    INT 21H\n";        //INT 21H para salida en pantalla pueh 

    archivo << "    MOV AH, 02H\n";    //POQUITO DE LO MISMO DE ARRIBA.
    archivo << "    MOV DL, 10\n";
    archivo << "    INT 21H\n";
                                        //---  :P-------------------
    archivo << "\nFIN_OK:\n";

    archivo << "    MOV AX, 4C00H\n";        //MARCA EL FINAL DEL ARCHIVO DEL ARCHIVO EN EMU
    archivo << "    INT 21H\n";                //INT 21H DE NUEVO

    escribirRutinasImpresion(archivo);       //*******************

    archivo << "\nMSG_RESULTADO DB 'Resultado: ','$'\n"; //SE DECLARA UNA VARIABLE EN EL ARCHIVO. DB es byte. lo cual 
                                                         //es perfecto para valor de 8, es decir un nivel alto o bajo de un registro

    declararVariablesAsm(archivo, simbolos, numSimbolos, temporales, numTemporales); //************************
    archivo << "\nEND\n";
    archivo.close();
    return archivo.good();
}
//declaramos la funcion void traducirTemporal, con sus debidos argumentos
void traducirTemporal(ofstream &archivo, Simbolo simbolos[], int numSimbolos, Temporal temporales[], int numTemporales, int i) {
    Temporal t = temporales[i];
    string destino = "[TMP_" + to_string(i) + "]";
    string op1 = operandoAsm(t.operando1, t.tipo1, simbolos, numSimbolos, temporales, numTemporales);
    string op2 = "";
    if (!t.operando2.empty()) {
        op2 = operandoAsm(t.operando2, t.tipo2, simbolos, numSimbolos, temporales, numTemporales);
    }
    //********************************************SECCION IMPORTANTE EN CASO DE ERROR*********************************************************
    archivo<<"\n; "<<t.nombre<<" - "<< t.operacion<< endl;
    if (t.operacion == "ADD" || t.operacion == "SUB") {        //O ES ADD O ES SUB , EN CASO DE SE COMIENZA A MOVER ENTRE REGISTROS
        if (t.tipo1 == t.tipo2) {
            archivo << "    MOV AX, " << op1 << endl;            
            archivo << "    MOV BX, " << op2 << endl;
            archivo << "    " << t.operacion << " AX, BX\n";    
        }
        else {
            cargarDecimal32(archivo, op1, t.tipo1);
            archivo << "    MOV CX, AX\n";
            archivo << "    MOV SI, DX\n";
            cargarDecimal32(archivo, op2, t.tipo2);
            if (t.operacion == "ADD") {            //****************************CHECKPOINT*****************************
                archivo << "    ADD CX, AX\n";
                archivo << "    ADC SI, DX\n";    //********************************************************************
            }
            else {
                archivo << "    SUB CX, AX\n";
                archivo << "    SBB SI, DX\n";   //La instrucción SBB (Subtract with Borrow) en Emu8086 resta el valor 
                                                //de un operando fuente de un operando destino, restando además el valor del bit de acarreo (CF).
            }
            archivo << "    MOV AX, CX\n";
            archivo << "    MOV DX, SI\n";     //SI es clave, para manejo adecuado de datos 
        }
        archivo << "    MOV " << destino << ", AX\n";
    }
    else if (t.operacion == "MUL") {        //EXCEPCION PARA MULTIPLICACION

        archivo<< "    MOV AX, " <<op1<< endl;
        archivo<< "    MOV BX, " <<op2<< endl;
        archivo << "    IMUL BX\n";
        if (t.tipo1 == "decimal" && t.tipo2 == "decimal") {
            archivo<< "    MOV BX, 100\n";
            archivo<< "    IDIV BX\n";
        }
        archivo << "    MOV " << destino << ", AX\n";
    }
    else if (t.operacion == "DIV") {
        archivo << "    MOV AX, "<<op1<<endl;
        if (t.tipo1 == "entero" && t.tipo2 == "decimal") {
            archivo << "    MOV BX, 10000\n";
            archivo << "    IMUL BX\n";
        }
        else if (t.tipo1 == t.tipo2) {
            archivo<< "    MOV BX, 100\n";
            archivo<< "    IMUL BX\n";
        }
        else {
            archivo<< "    CWD\n";
        }
        archivo<< "    MOV BX, " << op2 << endl;
        archivo<< "    IDIV BX\n";

        archivo << "    MOV " << destino << ", AX\n";
    }
    else if (t.operacion == "NEG") {        //CASO PARA OPERACIONES NEGATIVAS
        archivo<< "    MOV AX, "<<op1<<endl;    //Para manejar datos que queramos volver negativos es necesario usar registros por lo que, dato se mueve al
                                                //registro AX
        archivo<< "    NEG AX\n";               //NEGAMOS LO QUE ESTE EN AX
        archivo<< "    MOV "<<destino<< ", AX\n";    //copiamos a destino. 
    }
    else if (t.operacion == "MOV") {
        archivo << "    MOV AX, " << op2 << endl;
        if (t.tipo1 == "decimal" && t.tipo2 == "entero") {
            archivo << "    MOV BX, 100\n";
            archivo << "    IMUL BX\n";
        }
        archivo << "    MOV " << op1 << ", AX\n";
    }
}
string operandoAsm(string operando, string tipo, Simbolo simbolos[], int numSimbolos, Temporal temporales[], int numTemporales) {
    int pos = buscarSimbolo(simbolos, numSimbolos, operando);
    if (pos != -1) {
        return "[VAR_" + to_string(pos) + "]";
    }
    for (int i = 0; i < numTemporales; i++) {
        if (temporales[i].nombre == operando && temporales[i].operacion != "MOV") {
            return "[TMP_" + to_string(i) + "]";
        }
    }
    return convertirNumero(operando, tipo);
}

string convertirNumero(string valor, string tipo) {
    if (tipo == "decimal") {
        return to_string((int)round(stod(valor) * 100));
    }
    return to_string(stoi(valor));
}

void cargarDecimal32(ofstream &archivo, string operando, string tipo) {
    archivo << "    MOV AX, " << operando << endl;
    if (tipo == "entero") {
        archivo << "    MOV BX, 100\n";
        archivo << "    IMUL BX\n";
    }
    else {
        archivo << "    CWD\n";
    }
}
//***********************************************************************PARTE IMPORTANTE**************************************
void escribirRutinasImpresion(ofstream &archivo) {
    archivo << "\nIMPRIMIR_NUMERO:\n";

    archivo << "    MOV BX, 10\n";
    archivo << "    XOR CX, CX\n";

    archivo << "SEPARAR_DIGITOS:\n";

    archivo << "    XOR DX, DX\n";
    archivo << "    DIV BX\n";
    archivo << "    PUSH DX\n";
    archivo << "    INC CX\n";
    
    archivo << "    CMP AX, 0\n";
    archivo << "    JNE SEPARAR_DIGITOS\n";

    archivo << "MOSTRAR_DIGITOS:\n";

    archivo << "    POP DX\n";
    archivo << "    ADD DL, 30H\n";
    archivo << "    MOV AH, 02H\n";
    archivo << "    INT 21H\n";

    archivo << "    LOOP MOSTRAR_DIGITOS\n";
    archivo << "    RET\n";


    archivo << "\nIMPRIMIR_SIGNO:\n";

    archivo << "    CMP AX, 0\n";
    archivo << "    JGE SIGNO_FIN\n";

    archivo << "    NEG AX\n";
    archivo << "    PUSH AX\n";

    archivo << "    MOV DL, '-'\n";
    archivo << "    MOV AH, 02H\n";
    archivo << "    INT 21H\n";

    archivo << "    POP AX\n";

    archivo << "SIGNO_FIN:\n";
    archivo << "    RET\n";


    archivo << "\nIMPRIMIR_ENTERO:\n";

    archivo << "    CALL IMPRIMIR_SIGNO\n";
    archivo << "    CALL IMPRIMIR_NUMERO\n";

    archivo << "    RET\n";


    archivo << "\nIMPRIMIR_DECIMAL:\n";

    archivo << "    CALL IMPRIMIR_SIGNO\n";

    archivo << "    MOV BX, 100\n";
    archivo << "    XOR DX, DX\n";
    archivo << "    DIV BX\n";

    archivo << "    PUSH DX\n";

    archivo << "    CALL IMPRIMIR_NUMERO\n";

    archivo << "    MOV DL, '.'\n";
    archivo << "    MOV AH, 02H\n";
    archivo << "    INT 21H\n";

    archivo << "    POP AX\n";

    archivo << "    CMP AX, 10\n";
    archivo << "    JAE MOSTRAR_DECIMALES\n";

    archivo << "    PUSH AX\n";

    archivo << "    MOV DL, '0'\n";
    archivo << "    MOV AH, 02H\n";
    archivo << "    INT 21H\n";

    archivo << "    POP AX\n";

    archivo << "MOSTRAR_DECIMALES:\n";

    archivo << "    CALL IMPRIMIR_NUMERO\n";

    archivo << "    RET\n";
}




void declararVariablesAsm(ofstream &archivo, Simbolo simbolos[], int numSimbolos, Temporal temporales[], int numTemporales) {

    archivo << "\n; VARIABLES\n";

    for (int i = 0; i < numSimbolos; i++) {

        string valor = "0";

        if (simbolos[i].inicializado) {

            valor = convertirNumero(simbolos[i].valor, simbolos[i].tipo);
        }

        archivo << "VAR_" << i << " DW " << valor << " ; " << simbolos[i].identificador << endl;
    }

    archivo << "\n; TEMPORALES\n";

    for (int i = 0; i < numTemporales; i++) {

        if (temporales[i].operacion != "MOV") {

            archivo << "TMP_" << i << " DW 0\n";
        }
    }

    archivo << "\nRESULTADO_FINAL DW 0\n";
}


/*
 * NNPP - Nineplus Preprocesador
 *
 * Biblioteca general de preprocesamiento de texto de cabecera unica.
 *
 * Ejemplo de uso:
 *   #define NNPP_IMPL
 *   #include "nnpp.h"
 *
 *   int main()
 *   {
 *     // Leer el contenido del archivo "Archivo.txt" en "buffer"
 *     FILE* archivo = fopen("Archivo.txt", "rb");
 *     fseek(archivo, 0, SEEK_END);
 *     size_t longitud = ftell(archivo);
 *     fseek(archivo, 0, SEEK_SET);
 *
 *     char* buffer = (char*)malloc(longitud + 1);
 *     fread(buffer, 1, longitud, archivo);
 *     fclose(archivo);
 *     buffer[longitud] = '\0';
 *
 *     // Crear un procesador
 *     nnpp::Procesador procesador;
 *
 *     // Agregar definiciones
 *     procesador.agregar_definicion("VERSION_AVANZADA");
 *
 *     // Comenzar el procesamiento
 *     procesador.procesar(buffer, longitud);
 *
 *     // Mostrar el resultado
 *     printf("%s\n", buffer);
 *
 *     free(buffer);
 *     return 0;
 *   }
 *
 * Directivas previstas:
 *   #definir <palabra>
 *   #indefinir <palabra>
 *   #si <condicion>
 *   #sino_si <condicion>
 *   #sino
 *   #fin_si
 *   #incluir <ruta>
 *
 *
 * MIT License
 *
 * Copyright (c) 2018-2026 Nineplus
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#pragma once

#include <vector>
#include <stack>
#include <functional>
#include <cstdint>
#include <cstddef>
#include <string>
#include <string_view>

namespace nnpp
{
    extern char caracter;

    class Procesador
    {
        using CallbackInclusion = std::function<bool(std::string_view ruta)>;
        using CallbackDirectiva = std::function<bool(std::string_view directiva, std::string_view valor)>;

    private:
        /// Puntero a la posicion actual del texto.
        char* puntero;

        /// Puntero al final del texto.
        char* fin;

        /// Linea actual del procesamiento.
        std::size_t linea;

        /// Columna actual del procesamiento.
        std::size_t columna;

        /// Definiciones registradas.
        std::vector<std::string> definiciones;

        /// Pila de condiciones anidadas.
        std::stack<std::uint32_t> pila;

        /// Callback para resolver inclusiones.
        CallbackInclusion callback_inclusion;

        /// Callback para resolver directivas personalizadas.
        CallbackDirectiva callback_directiva;

    public:
        Procesador();
        Procesador(const Procesador& copia);
        ~Procesador();

        void agregar_definicion(std::string_view nombre);
        void eliminar_definicion(std::string_view nombre);
        bool tiene_definicion(std::string_view nombre);

        void establecer_callback_inclusion(const CallbackInclusion& callback);
        void establecer_callback_directiva(const CallbackDirectiva& callback);

        void procesar(char* buffer);
        void procesar(char* buffer, std::size_t longitud);

    private:
        bool evaluar_condicion();

        void esperar_fin_linea();
        void consumir_linea();

        void sobrescribir(char* inicio, std::size_t longitud);

        std::size_t esperar_tipo_token(char* inicio, char* final, int tipo_esperado);
    };
}

#ifdef NNPP_IMPL

// La implementacion de NNPP se desarrollara en esta seccion.

#endif // NNPP_IMPL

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

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <stdexcept>

char nnpp::caracter = '#';

namespace nnpp
{
    namespace
    {
        enum class TipoToken
        {
            Ninguno,
            Espacio,
            SaltoLinea,
            Palabra,
            Operador,
            Cadena
        };

        /// Devuelve el nombre de un tipo de token.
        static const char* nombre_tipo_token(TipoToken tipo)
        {
            switch (tipo)
            {
                case TipoToken::Espacio: return "ESPACIO";
                case TipoToken::SaltoLinea: return "SALTO_LINEA";
                case TipoToken::Palabra: return "PALABRA";
                case TipoToken::Operador: return "OPERADOR";
                case TipoToken::Cadena: return "CADENA";
                case TipoToken::Ninguno: return "NINGUNO";
                default: return "DESCONOCIDO";
            }
        }

        /// Convierte un caracter en una representacion legible.
        static void texto_caracter(char caracter, char* buffer, std::size_t capacidad)
        {
            const unsigned char valor = static_cast<unsigned char>(caracter);
            const bool esAlfanumerico =
                (valor >= 'a' && valor <= 'z') ||
                (valor >= 'A' && valor <= 'Z') ||
                (valor >= '0' && valor <= '9');

            if (esAlfanumerico)
            {
                std::snprintf(buffer, capacidad, "%c", caracter);
                return;
            }

            std::snprintf(buffer, capacidad, "\\x%02X", static_cast<unsigned int>(valor));
        }

        /// Lanza una excepcion con un mensaje formateado.
        [[noreturn]] static void lanzar_error(const char* formato, ...)
        {
            char buffer[255];

            va_list argumentos;
            va_start(argumentos, formato);
            std::vsnprintf(buffer, sizeof(buffer), formato, argumentos);
            va_end(argumentos);

            throw std::runtime_error(buffer);
        }

        /// Reconoce el siguiente token del texto.
        static std::size_t analizar_token(char* inicio, char* final, TipoToken& tipo)
        {
            tipo = TipoToken::Ninguno;

            if (inicio >= final)
                return 0;

            char* posicion = inicio;

            if (*posicion == '"')
            {
                tipo = TipoToken::Cadena;
                ++posicion;

                while (posicion < final)
                {
                    if (*posicion == '\\')
                    {
                        ++posicion;
                        if (posicion < final)
                            ++posicion;
                    }
                    else if (*posicion == '"')
                    {
                        ++posicion;
                        break;
                    }
                    else
                    {
                        ++posicion;
                    }
                }
            }
            else
            {
                bool tieneCR = false;
                bool tieneLF = false;

                while (posicion < final)
                {
                    char caracter = *posicion;

                    bool esEspacio = caracter == ' ' || caracter == '\t';
                    bool esSalto = caracter == '\r' || caracter == '\n';
                    bool esAlfanumerico =
                        (caracter >= 'a' && caracter <= 'z') ||
                        (caracter >= 'A' && caracter <= 'Z') ||
                        (caracter >= '0' && caracter <= '9') ||
                        caracter == '_';
                    bool esOperador =
                        caracter == '!' ||
                        caracter == '&' ||
                        caracter == '|' ||
                        caracter == '(' ||
                        caracter == ')';

                    if (esSalto)
                    {
                        if (caracter == '\r')
                        {
                            if (tieneCR)
                                break;
                            tieneCR = true;
                        }

                        if (caracter == '\n')
                        {
                            if (tieneLF)
                                break;
                            tieneLF = true;
                        }
                    }

                    if (tipo == TipoToken::Ninguno)
                    {
                        if (esEspacio)
                            tipo = TipoToken::Espacio;
                        else if (esSalto)
                            tipo = TipoToken::SaltoLinea;
                        else if (esAlfanumerico)
                            tipo = TipoToken::Palabra;
                        else if (esOperador)
                            tipo = TipoToken::Operador;
                        else
                        {
                            // Un caracter desconocido constituye un token independiente.
                            ++posicion;
                            break;
                        }
                    }
                    else
                    {
                        if (tipo == TipoToken::Espacio && !esEspacio)
                            break;
                        else if (tipo == TipoToken::SaltoLinea && !esSalto)
                            break;
                        else if (tipo == TipoToken::Palabra && !esAlfanumerico)
                            break;
                        else if (tipo == TipoToken::Operador && !esOperador)
                            break;
                    }

                    ++posicion;
                }
            }

            return static_cast<std::size_t>(posicion - inicio);
        }

        /// Reconoce el siguiente token omitiendo los espacios anteriores.
        static std::size_t siguiente_token(char* inicio, char* final, TipoToken& tipo, char** tokenInicio, std::size_t* tokenLongitud)
        {
            TipoToken encontrado;
            std::size_t longitud = analizar_token(inicio, final, encontrado);

            *tokenLongitud = longitud;

            if (encontrado == TipoToken::Espacio)
            {
                inicio += longitud;

                std::size_t siguienteLongitud = analizar_token(inicio, final, encontrado);

                *tokenLongitud = siguienteLongitud;
                longitud += siguienteLongitud;
            }

            tipo = encontrado;
            *tokenInicio = inicio;

            return longitud;
        }

        /// Estados de los bloques condicionales.
        enum : std::uint32_t
        {
            Alcance_Pasando = 1u << 0,
            Alcance_Borrando = 1u << 1,
            Alcance_Sino = 1u << 2,
            Alcance_SinoSi = 1u << 3,
            Alcance_Profundo = 1u << 4
        };

        /// Estados de los términos de una condición.
        enum : std::uint32_t
        {
            Coincidencia_Cumple = 1u << 0,
            Coincidencia_Y = 1u << 1,
            Coincidencia_O = 1u << 2
        };
    }

    /// <summary>Inicializa el estado interno del procesador.</summary>
    Procesador::Procesador()
        : puntero(nullptr), fin(nullptr), linea(1), columna(0)
    {
    }

    /// <summary>Copia las definiciones y los callbacks de otro procesador.</summary>
    Procesador::Procesador(const Procesador& copia)
        : Procesador()
    {
        for (const std::string& definicion : copia.definiciones)
            agregar_definicion(definicion);

        callback_inclusion = copia.callback_inclusion;
        callback_directiva = copia.callback_directiva;
    }

    /// <summary>Destruye el procesador.</summary>
    Procesador::~Procesador()
    {
    }

    /// <summary>Agrega una definicion si todavia no existe.</summary>
    void Procesador::agregar_definicion(std::string_view nombre)
    {
        if (!tiene_definicion(nombre))
            definiciones.emplace_back(nombre);
    }

    /// <summary>Elimina una definicion si esta registrada.</summary>
    void Procesador::eliminar_definicion(std::string_view nombre)
    {
        const auto encontrada = std::find_if(
            definiciones.begin(),
            definiciones.end(),
            [nombre](const std::string& definicion)
            {
                return std::string_view(definicion) == nombre;
            }
        );

        if (encontrada != definiciones.end())
            definiciones.erase(encontrada);
    }

    /// <summary>Comprueba si una definicion esta registrada.</summary>
    bool Procesador::tiene_definicion(std::string_view nombre)
    {
        return std::find_if(
            definiciones.begin(),
            definiciones.end(),
            [nombre](const std::string& definicion)
            {
                return std::string_view(definicion) == nombre;
            }
        ) != definiciones.end();
    }

    /// <summary>Establece el callback encargado de resolver inclusiones.</summary>
    void Procesador::establecer_callback_inclusion(const CallbackInclusion& callback)
    {
        callback_inclusion = callback;
    }

    /// <summary>Establece el callback encargado de resolver directivas personalizadas.</summary>
    void Procesador::establecer_callback_directiva(const CallbackDirectiva& callback)
    {
        callback_directiva = callback;
    }

    /// <summary>Procesa un búfer terminado en nulo.</summary>
    void Procesador::procesar(char* buffer)
    {
        if (buffer == nullptr)
            lanzar_error("No se puede procesar un buffer nulo");

        procesar(buffer, std::strlen(buffer));
    }

    /// <summary>Prepara y procesa un búfer de longitud conocida.</summary>
    void Procesador::procesar(char* buffer, std::size_t longitud)
    {
        if (puntero != nullptr)
            lanzar_error("No se puede iniciar un procesamiento mientras otro sigue activo");

        if (buffer == nullptr)
        {
            if (longitud == 0)
                return;

            lanzar_error("No se puede procesar un búfer nulo con longitud %zu", longitud);
        }

        linea = 1;
        columna = 0;
        puntero = buffer;
        fin = buffer + longitud;

        try
        {
            while (puntero < fin)
            {
                const std::uint32_t alcance = pila.empty() ? 0 : pila.top();
                const bool borrando = (alcance & Alcance_Borrando) != 0;
                const bool profundo = (alcance & Alcance_Profundo) != 0;

                // Los saltos de línea nunca se modifican.
                if (*puntero == '\r' || *puntero == '\n')
                {
                    const char salto = *puntero++;
                    if (salto == '\r' && puntero < fin && *puntero == '\n')
                        ++puntero;

                    ++linea;
                    columna = 0;
                    continue;
                }

                // Las directivas solo se reconocen al principio de una línea.
                if (columna++ > 0 || *puntero != caracter)
                {
                    if (borrando)
                        *puntero = ' ';

                    ++puntero;
                    continue;
                }

                char* inicioDirectiva = puntero++;

                const std::size_t longitudDirectiva = esperar_tipo_token(
                    puntero, fin, static_cast<int>(TipoToken::Palabra)
                );

                const std::string_view directiva(puntero, longitudDirectiva);
                puntero += longitudDirectiva;

                if (directiva == "definir")
                {
                    if (borrando)
                    {
                        consumir_linea();
                    }
                    else
                    {
                        const std::size_t longitudEspacios = esperar_tipo_token(
                            puntero, fin, static_cast<int>(TipoToken::Espacio)
                        );
                        puntero += longitudEspacios;

                        const std::size_t longitudNombre = esperar_tipo_token(
                            puntero, fin, static_cast<int>(TipoToken::Palabra)
                        );
                        const std::string_view nombre(puntero, longitudNombre);
                        puntero += longitudNombre;

                        agregar_definicion(nombre);
                        esperar_fin_linea();
                    }
                }
                else if (directiva == "indefinir")
                {
                    if (borrando)
                    {
                        consumir_linea();
                    }
                    else
                    {
                        const std::size_t longitudEspacios = esperar_tipo_token(
                            puntero, fin, static_cast<int>(TipoToken::Espacio)
                        );
                        puntero += longitudEspacios;

                        const std::size_t longitudNombre = esperar_tipo_token(
                            puntero, fin, static_cast<int>(TipoToken::Palabra)
                        );
                        const std::string_view nombre(puntero, longitudNombre);
                        puntero += longitudNombre;

                        eliminar_definicion(nombre);
                        esperar_fin_linea();
                    }
                }
                else if (directiva == "si")
                {
                    if (borrando)
                    {
                        pila.push(Alcance_Borrando | Alcance_Profundo);
                        consumir_linea();
                    }
                    else
                    {
                        const std::size_t longitudEspacios = esperar_tipo_token(
                            puntero, fin, static_cast<int>(TipoToken::Espacio)
                        );
                        puntero += longitudEspacios;

                        pila.push(evaluar_condicion() ? Alcance_Pasando : Alcance_Borrando);
                    }
                }
                else if (directiva == "sino")
                {
                    if (borrando && profundo)
                    {
                        consumir_linea();
                    }
                    else if (pila.empty())
                    {
                        lanzar_error("Directiva #sino inesperada en la linea %zu", linea);
                    }
                    else
                    {
                        std::uint32_t& superior = pila.top();

                        if (superior & Alcance_Sino)
                            lanzar_error("Directiva #sino duplicada en la linea %zu", linea);

                        if (superior & Alcance_Pasando)
                            superior = Alcance_Borrando | Alcance_Sino;
                        else if (superior & Alcance_Borrando)
                            superior = Alcance_Pasando | Alcance_Sino;

                        esperar_fin_linea();
                    }
                }
                else if (directiva == "sino_si")
                {
                    if (borrando && profundo)
                    {
                        consumir_linea();
                    }
                    else if (pila.empty())
                    {
                        lanzar_error("Directiva #sino_si inesperada en la linea %zu", linea);
                    }
                    else
                    {
                        std::uint32_t& superior = pila.top();

                        if (superior & Alcance_Sino)
                        {
                            lanzar_error("Directiva #sino_si después de #sino en la linea %zu", linea);
                        }
                        else if (superior & Alcance_Pasando)
                        {
                            superior = Alcance_Borrando | Alcance_SinoSi | Alcance_Profundo;
                            consumir_linea();
                        }
                        else
                        {
                            const std::size_t longitudEspacios = esperar_tipo_token(
                                puntero, fin, static_cast<int>(TipoToken::Espacio)
                            );
                            puntero += longitudEspacios;

                            superior = evaluar_condicion()
                                ? Alcance_Pasando | Alcance_SinoSi
                                : Alcance_Borrando | Alcance_SinoSi;
                        }
                    }
                }
                else if (directiva == "fin_si")
                {
                    if (pila.empty())
                        lanzar_error("Directiva #fin_si inesperada en la linea %zu", linea);

                    esperar_fin_linea();
                    pila.pop();
                }
                else if (directiva == "incluir")
                {
                    if (borrando)
                    {
                        consumir_linea();
                    }
                    else
                    {
                        if (!callback_inclusion)
                            lanzar_error("No hay un callback de inclusion para #incluir en la linea %zu", linea);

                        const std::size_t longitudEspacios = esperar_tipo_token(
                            puntero, fin, static_cast<int>(TipoToken::Espacio)
                        );
                        puntero += longitudEspacios;

                        const std::size_t longitudRuta = esperar_tipo_token(
                            puntero, fin, static_cast<int>(TipoToken::Cadena)
                        );

                        if (longitudRuta < 2 || puntero[longitudRuta - 1] != '"')
                            lanzar_error("La ruta de #incluir no contiene comillas de cierre en la linea %zu", linea);

                        const std::string_view ruta(puntero + 1, longitudRuta - 2);
                        puntero += longitudRuta;

                        if (!callback_inclusion(ruta))
                            lanzar_error("No se pudo incluir \"%.*s\" en la linea %zu",
                                static_cast<int>(ruta.size()), ruta.data(), linea);

                        esperar_fin_linea();
                    }
                }
                else
                {
                    char* inicioValor = puntero;
                    const std::size_t lineaDirectiva = linea;

                    consumir_linea();

                    if (!borrando)
                    {
                        bool encontrada = false;

                        if (callback_directiva)
                        {
                            TipoToken tipoValor;
                            std::size_t longitudValor = analizar_token(inicioValor, fin, tipoValor);

                            if (tipoValor == TipoToken::Espacio)
                            {
                                inicioValor += longitudValor;
                                longitudValor = analizar_token(inicioValor, fin, tipoValor);
                            }

                            std::string_view valor;
                            if (tipoValor != TipoToken::SaltoLinea && longitudValor > 0)
                                valor = std::string_view(inicioValor, longitudValor);

                            encontrada = callback_directiva(directiva, valor);
                        }

                        if (!encontrada)
                        {
                            lanzar_error("Directiva desconocida \"%.*s\" en la linea %zu",
                                static_cast<int>(directiva.size()), directiva.data(), lineaDirectiva);
                        }
                    }
                }

                sobrescribir(inicioDirectiva, static_cast<std::size_t>(puntero - inicioDirectiva));
            }

            if (!pila.empty())
                lanzar_error("%zu bloque(s) condicional(es) sin cerrar al final del archivo (falta #fin_si)", pila.size());

            puntero = nullptr;
            fin = nullptr;
        }
        catch (...)
        {
            puntero = nullptr;
            fin = nullptr;
            while (!pila.empty())
                pila.pop();
            throw;
        }
    }

    /// <summary>Evalúa una condición formada por definiciones y operadores lógicos.</summary>
    bool Procesador::evaluar_condicion()
    {
        const std::size_t lineaCondicion = linea;
        std::vector<std::uint32_t> condiciones;
        std::uint32_t operadorPendiente = 0;
        bool esperandoTermino = true;
        bool negarSiguiente = false;

        while (puntero < fin)
        {
            TipoToken tipo;
            char* inicioToken = nullptr;
            std::size_t longitudToken = 0;

            const std::size_t consumidos = siguiente_token(
                puntero, fin, tipo, &inicioToken, &longitudToken
            );

            if (consumidos == 0)
                break;

            puntero += consumidos;

            if (tipo == TipoToken::SaltoLinea)
            {
                ++linea;
                columna = 0;
                break;
            }

            if (tipo == TipoToken::Operador)
            {
                const std::string_view operador(inicioToken, longitudToken);

                if (operador == "!" && esperandoTermino && !negarSiguiente)
                {
                    negarSiguiente = true;
                    continue;
                }

                if (!esperandoTermino && operador == "&&")
                {
                    operadorPendiente = Coincidencia_Y;
                    esperandoTermino = true;
                    continue;
                }

                if (!esperandoTermino && operador == "||")
                {
                    operadorPendiente = Coincidencia_O;
                    esperandoTermino = true;
                    continue;
                }

                lanzar_error("Operador inesperado \"%.*s\" en la condicion de la linea %zu",
                    static_cast<int>(operador.size()), operador.data(), lineaCondicion);
            }

            if (tipo != TipoToken::Palabra)
            {
                lanzar_error("Elemento de tipo %s inesperado en la condicion de la linea %zu",
                    nombre_tipo_token(tipo), lineaCondicion);
            }

            if (!esperandoTermino)
                lanzar_error("Falta un operador entre términos en la condicion de la linea %zu", lineaCondicion);

            const std::string_view nombre(inicioToken, longitudToken);
            bool cumple = tiene_definicion(nombre);

            if (negarSiguiente)
                cumple = !cumple;

            std::uint32_t coincidencia = cumple ? Coincidencia_Cumple : 0;
            coincidencia |= operadorPendiente;
            condiciones.push_back(coincidencia);

            operadorPendiente = 0;
            negarSiguiente = false;
            esperandoTermino = false;
        }

        if (condiciones.empty() || esperandoTermino || negarSiguiente)
            lanzar_error("La condicion de la linea %zu esta incompleta", lineaCondicion);

        // Se resuelven primero los grupos unidos mediante AND.
        bool resultado = false;
        bool grupo = (condiciones.front() & Coincidencia_Cumple) != 0;

        for (std::size_t i = 1; i < condiciones.size(); ++i)
        {
            const std::uint32_t condicion = condiciones[i];
            const bool cumple = (condicion & Coincidencia_Cumple) != 0;

            if (condicion & Coincidencia_Y)
            {
                grupo = grupo && cumple;
            }
            else if (condicion & Coincidencia_O)
            {
                resultado = resultado || grupo;
                grupo = cumple;
            }
            else
            {
                lanzar_error("Falta un operador logico entre términos de la condicion");
            }
        }

        return resultado || grupo;
    }

    /// <summary>Espera el final de la linea actual.</summary>
    void Procesador::esperar_fin_linea()
    {
        if (puntero >= fin)
            return;

        TipoToken tipo;
        const std::size_t longitud = analizar_token(puntero, fin, tipo);

        if (tipo != TipoToken::SaltoLinea)
        {
            char representacion[16];
            texto_caracter(*puntero, representacion, sizeof(representacion));

            lanzar_error(
                "Se encontro '%s' de tipo %s; se esperaba SALTO_LINEA en la linea %zu",
                representacion,
                nombre_tipo_token(tipo),
                linea
            );
        }

        puntero += longitud;
        ++linea;
        columna = 0;
    }

    /// <summary>Consume el contenido restante de la linea actual.</summary>
    void Procesador::consumir_linea()
    {
        while (puntero < fin)
        {
            TipoToken tipo;
            const std::size_t longitud = analizar_token(puntero, fin, tipo);

            if (longitud == 0)
            {
                ++puntero;
                ++columna;
                continue;
            }

            puntero += longitud;

            if (tipo == TipoToken::SaltoLinea)
            {
                ++linea;
                columna = 0;
                return;
            }

            columna += longitud;
        }
    }

    /// <summary>Sustituye el contenido por espacios sin alterar los saltos de linea.</summary>
    void Procesador::sobrescribir(char* inicio, std::size_t longitud)
    {
        char* final = inicio + longitud;

        for (char* posicion = inicio; posicion < final; ++posicion)
        {
            if (*posicion != '\r' && *posicion != '\n')
                *posicion = ' ';
        }
    }

    /// Comprueba que el siguiente elemento sea del tipo esperado.
    std::size_t Procesador::esperar_tipo_token(char* inicio, char* final, int tipo_esperado)
    {
        TipoToken tipo;
        std::size_t longitud = analizar_token(inicio, final, tipo);

        if (static_cast<int>(tipo) != tipo_esperado)
        {
            char representacion[16];

            if (inicio < final)
                texto_caracter(*inicio, representacion, sizeof(representacion));
            else
                std::snprintf(representacion, sizeof(representacion), "<fin>");

            const TipoToken esperado = static_cast<TipoToken>(tipo_esperado);

            lanzar_error(
                "Se encontro '%s' de tipo %s; se esperaba %s en la linea %zu",
                representacion,
                nombre_tipo_token(tipo),
                nombre_tipo_token(esperado),
                linea
            );
        }

        return longitud;
    }
}

#endif // NNPP_IMPL

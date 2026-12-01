#define NNPP_IMPL
#include "../nnpp.h"

#include <algorithm>
#include <cstdlib>
#include <exception>
#include <initializer_list>
#include <iostream>
#include <string>
#include <string_view>

namespace
{
    int pruebasTotales = 0;
    int pruebasCorrectas = 0;
    int pruebasFallidas = 0;

    /// Imprime el resultado de una prueba y acumula su estado.
    void informar(std::string_view nombre, bool correcto, std::string_view motivo = {})
    {
        ++pruebasTotales;

        if (correcto)
        {
            ++pruebasCorrectas;
            std::cout << "[OK] " << nombre << '\n';
            return;
        }

        ++pruebasFallidas;
        std::cout << "[FALLO] " << nombre << '\n';

        if (!motivo.empty())
            std::cout << "       Motivo: " << motivo << '\n';
    }

    /// Comprueba los fragmentos esperados y descartados del resultado.
    bool probar_salida(
        std::string_view nombre,
        const std::string& fuente,
        std::initializer_list<std::string_view> esperados,
        std::initializer_list<std::string_view> descartados)
    {
        std::string texto = fuente;
        nnpp::Procesador procesador;

        try
        {
            procesador.procesar(texto.data(), texto.size());
        }
        catch (const std::exception& error)
        {
            informar(nombre, false, error.what());
            return false;
        }
        catch (...)
        {
            informar(nombre, false, "Excepcion desconocida durante el procesamiento");
            return false;
        }

        for (std::string_view fragmento : esperados)
        {
            if (texto.find(std::string(fragmento)) == std::string::npos)
            {
                informar(nombre, false, std::string("No se encontro: ") + std::string(fragmento));
                return false;
            }
        }

        for (std::string_view fragmento : descartados)
        {
            if (texto.find(std::string(fragmento)) != std::string::npos)
            {
                informar(nombre, false, std::string("Se encontro contenido descartado: ") + std::string(fragmento));
                return false;
            }
        }

        if (std::count(fuente.begin(), fuente.end(), '\n') !=
            std::count(texto.begin(), texto.end(), '\n'))
        {
            informar(nombre, false, "Se modifico el numero de saltos de linea");
            return false;
        }

        informar(nombre, true);
        return true;
    }

    /// Comprueba que el procesador produce una excepcion con el texto esperado.
    bool probar_error(
        std::string_view nombre,
        std::string texto,
        std::string_view errorEsperado)
    {
        nnpp::Procesador procesador;
        std::string mensaje;

        try
        {
            procesador.procesar(texto.data(), texto.size());
        }
        catch (const std::exception& error)
        {
            mensaje = error.what();
        }
        catch (...)
        {
            informar(nombre, false, "Se produjo una excepcion desconocida");
            return false;
        }

        if (mensaje.empty())
        {
            informar(nombre, false, "No se produjo la excepcion esperada");
            return false;
        }

        if (mensaje.find(std::string(errorEsperado)) == std::string::npos)
        {
            informar(nombre, false, std::string("Mensaje inesperado: ") + mensaje);
            return false;
        }

        informar(nombre, true);
        return true;
    }
}

int main()
{
    // 1. Condicion verdadera.
    probar_salida(
        "Condicion verdadera",
        "#definir A\n"
        "#si A\n"
        "RESULTADO_A\n"
        "#sino\n"
        "RESULTADO_B\n"
        "#fin_si\n",
        {"RESULTADO_A"},
        {"RESULTADO_B"}
    );

    // 2. Condicion falsa.
    probar_salida(
        "Condicion falsa",
        "#si A\n"
        "RESULTADO_A\n"
        "#sino\n"
        "RESULTADO_B\n"
        "#fin_si\n",
        {"RESULTADO_B"},
        {"RESULTADO_A"}
    );

    // 3. Operadores logicos y precedencia.
    probar_salida(
        "Operadores logicos",
        "#definir A\n"
        "#definir B\n"
        "#si A && B\n"
        "RESULTADO_Y\n"
        "#fin_si\n"
        "#si A || AUSENTE\n"
        "RESULTADO_O\n"
        "#fin_si\n"
        "#si !A\n"
        "RESULTADO_NO\n"
        "#fin_si\n"
        "#si A && !B\n"
        "RESULTADO_NO_Y\n"
        "#fin_si\n"
        "#si A || B && AUSENTE\n"
        "RESULTADO_PRECEDENCIA\n"
        "#fin_si\n",
        {"RESULTADO_Y", "RESULTADO_O", "RESULTADO_PRECEDENCIA"},
        {"RESULTADO_NO", "RESULTADO_NO_Y"}
    );

    // 4. Condicion #sino_si.
    probar_salida(
        "Condicion #sino_si",
        "#definir B\n"
        "#si A\n"
        "PRIMERA\n"
        "#sino_si B\n"
        "SEGUNDA\n"
        "#sino\n"
        "TERCERA\n"
        "#fin_si\n",
        {"SEGUNDA"},
        {"PRIMERA", "TERCERA"}
    );

    // 5. Condiciones anidadas.
    probar_salida(
        "Condiciones anidadas",
        "#definir A\n"
        "#definir B\n"
        "#si A\n"
        "EXTERIOR_OK\n"
        "#si B\n"
        "INTERIOR_OK\n"
        "#sino\n"
        "INTERIOR_NO\n"
        "#fin_si\n"
        "#sino\n"
        "EXTERIOR_NO\n"
        "#fin_si\n",
        {"EXTERIOR_OK", "INTERIOR_OK"},
        {"INTERIOR_NO", "EXTERIOR_NO"}
    );

    // 6. Bloques anidados descartados.
    probar_salida(
        "Bloques anidados descartados",
        "#si AUSENTE\n"
        "EXTERIOR_NO\n"
        "#si B\n"
        "INTERIOR_NO\n"
        "#sino\n"
        "INTERIOR_ALTERNATIVO_NO\n"
        "#fin_si\n"
        "#sino\n"
        "ALTERNATIVO_OK\n"
        "#fin_si\n",
        {"ALTERNATIVO_OK"},
        {"EXTERIOR_NO", "INTERIOR_NO", "INTERIOR_ALTERNATIVO_NO"}
    );

    // 7. Saltos de linea CRLF.
    probar_salida(
        "Saltos de linea CRLF",
        "#definir A\r\n"
        "#si A\r\n"
        "CRLF_OK\r\n"
        "#fin_si\r\n",
        {"CRLF_OK"},
        {}
    );

    // 8. Callback de inclusion.
    {
        nnpp::Procesador procesador;
        std::string ruta;
        bool ejecutado = false;

        procesador.establecer_callback_inclusion(
            [&](std::string_view valor)
            {
                ruta.assign(valor.data(), valor.size());
                ejecutado = true;
                return true;
            }
        );

        std::string texto = "#incluir \"datos/ejemplo.txt\"\n";

        try
        {
            procesador.procesar(texto.data(), texto.size());
        }
        catch (...)
        {
        }

        informar("Callback de inclusion", ejecutado && ruta == "datos/ejemplo.txt");
    }

    // 9. Callback personalizado.
    {
        nnpp::Procesador procesador;
        std::string nombre;
        std::string valor;
        bool ejecutado = false;

        procesador.establecer_callback_directiva(
            [&](std::string_view directiva, std::string_view contenido)
            {
                nombre.assign(directiva.data(), directiva.size());
                valor.assign(contenido.data(), contenido.size());
                ejecutado = true;
                return directiva == "saludar";
            }
        );

        std::string texto = "#saludar mundo\n";

        try
        {
            procesador.procesar(texto.data(), texto.size());
        }
        catch (...)
        {
        }

        informar("Callback personalizado",
            ejecutado && nombre == "saludar" && valor == "mundo");
    }

    // 10. Recuperacion tras excepcion.
    {
        nnpp::Procesador procesador;
        std::string invalido = "#fin_si\n";
        bool errorDetectado = false;

        try
        {
            procesador.procesar(invalido.data(), invalido.size());
        }
        catch (const std::exception&)
        {
            errorDetectado = true;
        }

        std::string recuperacion =
            "#definir RECUPERADO\n"
            "#si RECUPERADO\n"
            "RECUPERACION_OK\n"
            "#fin_si\n";

        bool recuperado = false;

        try
        {
            procesador.procesar(recuperacion.data(), recuperacion.size());
            recuperado = recuperacion.find("RECUPERACION_OK") != std::string::npos;
        }
        catch (...)
        {
        }

        informar("Recuperacion tras excepcion", errorDetectado && recuperado);
    }

    // 11. Parentesis y precedencia.
    probar_salida(
        "Parentesis y precedencia",
        "#definir A\n"
        "#definir B\n"
        "#si (A || AUSENTE) && B\n"
        "AGRUPACION_OK\n"
        "#fin_si\n"
        "#si !(A && AUSENTE)\n"
        "NEGACION_AGRUPADA_OK\n"
        "#fin_si\n"
        "#si A || B && AUSENTE\n"
        "PRECEDENCIA_OK\n"
        "#fin_si\n"
        "#si (A || B) && !(A && AUSENTE)\n"
        "COMBINACION_OK\n"
        "#fin_si\n",
        {"AGRUPACION_OK", "NEGACION_AGRUPADA_OK", "PRECEDENCIA_OK", "COMBINACION_OK"},
        {}
    );

    // 12. Operador incompleto.
    probar_error("Operador incompleto", "#definir A\n#si A &&\n", "condicion");

    // 13. Caracter desconocido.
    probar_error("Caracter desconocido", "#si A @ B\n", "Caracter desconocido");

    // 14. Parentesis sin cerrar.
    probar_error("Parentesis sin cerrar", "#si (A || B\n", "Falta un parentesis de cierre");

    // 15. #sino fuera de lugar.
    probar_error("#sino fuera de lugar", "#sino\n", "inesperada");

    // 16. #sino duplicado.
    probar_error(
        "#sino duplicado",
        "#si A\n"
        "#sino\n"
        "#sino\n"
        "#fin_si\n",
        "duplicada"
    );

    // 17. Condicion sin cerrar.
    probar_error(
        "Condicion sin cerrar",
        "#si A\n"
        "CONTENIDO\n",
        "sin cerrar"
    );

    // 18. Inclusion con cadena incompleta.
    {
        nnpp::Procesador procesador;
        bool callbackEjecutado = false;

        procesador.establecer_callback_inclusion(
            [&](std::string_view)
            {
                callbackEjecutado = true;
                return true;
            }
        );

        std::string texto = "#incluir \"ruta/incompleta\n";
        bool errorDetectado = false;

        try
        {
            procesador.procesar(texto.data(), texto.size());
        }
        catch (const std::exception& error)
        {
            errorDetectado =
                std::string_view(error.what()).find("comillas de cierre") != std::string_view::npos;
        }

        informar("Inclusion con cadena incompleta", errorDetectado && !callbackEjecutado);
    }

    // 19. Argumentos sobrantes en inclusion.
    {
        nnpp::Procesador procesador;
        bool callbackEjecutado = false;

        procesador.establecer_callback_inclusion(
            [&](std::string_view)
            {
                callbackEjecutado = true;
                return true;
            }
        );

        std::string texto = "#incluir \"ruta.txt\" argumento\n";
        bool errorDetectado = false;

        try
        {
            procesador.procesar(texto.data(), texto.size());
        }
        catch (const std::exception&)
        {
            errorDetectado = true;
        }

        informar("Argumentos sobrantes en inclusion", errorDetectado && !callbackEjecutado);
    }

    // 20. Saltos de linea LFCR.
    probar_salida(
        "Saltos de linea LFCR",
        "#definir A\n\r"
        "#si A\n\r"
        "LFCR_OK\n\r"
        "#fin_si\n\r",
        {"LFCR_OK"},
        {}
    );

    // 21. Archivo sin salto final.
    probar_salida(
        "Archivo sin salto final",
        "CONTENIDO_SIN_SALTO_FINAL",
        {"CONTENIDO_SIN_SALTO_FINAL"},
        {}
    );

    // 22. Espacios finales en condiciones.
    probar_salida(
        "Espacios finales en condiciones",
        "#definir A\n"
        "#si A   \n"
        "ESPACIOS_OK\n"
        "#fin_si\n",
        {"ESPACIOS_OK"},
        {}
    );

    // 23. Definiciones duplicadas.
    {
        nnpp::Procesador procesador;
        procesador.agregar_definicion("A");
        procesador.agregar_definicion("A");
        procesador.eliminar_definicion("A");

        informar("Definiciones duplicadas", !procesador.tiene_definicion("A"));
    }

    // 24. Eliminacion de definiciones.
    {
        nnpp::Procesador procesador;
        procesador.agregar_definicion("A");
        procesador.eliminar_definicion("A");

        informar("Eliminacion de definiciones", !procesador.tiene_definicion("A"));
    }

    // 25. Multiples #sino_si.
    probar_salida(
        "Multiples #sino_si",
        "#definir C\n"
        "#si A\n"
        "PRIMERA\n"
        "#sino_si B\n"
        "SEGUNDA\n"
        "#sino_si C\n"
        "TERCERA\n"
        "#sino\n"
        "CUARTA\n"
        "#fin_si\n",
        {"TERCERA"},
        {"PRIMERA", "SEGUNDA", "CUARTA"}
    );

    // 26. Inclusion con espacios finales.
    {
        nnpp::Procesador procesador;
        bool callbackEjecutado = false;

        procesador.establecer_callback_inclusion(
            [&](std::string_view)
            {
                callbackEjecutado = true;
                return true;
            }
        );

        std::string texto = "#incluir \"ruta.txt\"   \n";
        bool errorDetectado = false;

        try
        {
            procesador.procesar(texto.data(), texto.size());
        }
        catch (const std::exception& error)
        {
            errorDetectado =
                std::string_view(error.what()).find("SALTO_LINEA") != std::string_view::npos;
        }

        informar("Inclusion con espacios finales", errorDetectado && !callbackEjecutado);
    }

    // 27. Caracter configurable.
    {
        const char caracterAnterior = nnpp::caracter;
        nnpp::caracter = '@';

        std::string texto =
            "@definir A\n"
            "@si A\n"
            "MARCADOR_OK\n"
            "@fin_si\n";

        bool correcto = false;

        try
        {
            nnpp::Procesador procesador;
            procesador.procesar(texto.data(), texto.size());
            correcto = texto.find("MARCADOR_OK") != std::string::npos;
        }
        catch (...)
        {
        }

        nnpp::caracter = caracterAnterior;
        informar("Caracter configurable", correcto);
    }

    // 28. Directiva #indefinir.
    {
        nnpp::Procesador procesador;
        procesador.agregar_definicion("A");

        std::string texto =
            "#indefinir A\n"
            "#si A\n"
            "DEFINICION_PRESENTE\n"
            "#sino\n"
            "DEFINICION_ELIMINADA\n"
            "#fin_si\n";

        bool correcto = false;

        try
        {
            procesador.procesar(texto.data(), texto.size());

            correcto =
                !procesador.tiene_definicion("A") &&
                texto.find("DEFINICION_ELIMINADA") != std::string::npos &&
                texto.find("DEFINICION_PRESENTE") == std::string::npos;
        }
        catch (...)
        {
        }

        informar("Directiva #indefinir", correcto);
    }

    // 29. Persistencia entre procesamientos.
    {
        nnpp::Procesador procesador;
        procesador.agregar_definicion("BASE");

        std::string primero = "#definir TEMPORAL\n";
        std::string segundo =
            "#si BASE && TEMPORAL\n"
            "PERSISTENCIA_OK\n"
            "#fin_si\n";

        bool correcto = false;

        try
        {
            procesador.procesar(primero.data(), primero.size());
            procesador.procesar(segundo.data(), segundo.size());

            correcto =
                procesador.tiene_definicion("BASE") &&
                procesador.tiene_definicion("TEMPORAL") &&
                segundo.find("PERSISTENCIA_OK") != std::string::npos;
        }
        catch (...)
        {
        }

        informar("Persistencia entre procesamientos", correcto);
    }

    // 30. Copia de procesador y callbacks.
    {
        nnpp::Procesador original;
        original.agregar_definicion("A");

        bool callbackEjecutado = false;

        original.establecer_callback_directiva(
            [&](std::string_view directiva, std::string_view valor)
            {
                callbackEjecutado = directiva == "marca" && valor == "dato";
                return callbackEjecutado;
            }
        );

        nnpp::Procesador copia(original);

        std::string texto =
            "#si A\n"
            "COPIA_OK\n"
            "#fin_si\n"
            "#marca dato\n";

        bool correcto = false;

        try
        {
            copia.procesar(texto.data(), texto.size());

            correcto =
                callbackEjecutado &&
                texto.find("COPIA_OK") != std::string::npos;
        }
        catch (...)
        {
        }

        informar("Copia de procesador y callbacks", correcto);
    }

    // 31. Callbacks en bloques descartados.
    {
        nnpp::Procesador procesador;
        int inclusiones = 0;
        int directivas = 0;

        procesador.establecer_callback_inclusion(
            [&](std::string_view)
            {
                ++inclusiones;
                return true;
            }
        );

        procesador.establecer_callback_directiva(
            [&](std::string_view, std::string_view)
            {
                ++directivas;
                return true;
            }
        );

        std::string texto =
            "#si AUSENTE\n"
            "#incluir \"oculto.txt\"\n"
            "#personalizada valor\n"
            "#definir OCULTA\n"
            "#sino\n"
            "RAMA_VISIBLE\n"
            "#fin_si\n";

        bool correcto = false;

        try
        {
            procesador.procesar(texto.data(), texto.size());

            correcto =
                inclusiones == 0 &&
                directivas == 0 &&
                !procesador.tiene_definicion("OCULTA") &&
                texto.find("RAMA_VISIBLE") != std::string::npos;
        }
        catch (...)
        {
        }

        informar("Callbacks en bloques descartados", correcto);
    }

    // 32. Recuperacion tras fallo de inclusion.
    {
        nnpp::Procesador procesador;

        procesador.establecer_callback_inclusion(
            [](std::string_view) { return false; }
        );

        std::string invalido = "#incluir \"inexistente.txt\"\n";
        bool errorDetectado = false;

        try
        {
            procesador.procesar(invalido.data(), invalido.size());
        }
        catch (const std::exception&)
        {
            errorDetectado = true;
        }

        procesador.establecer_callback_inclusion(
            [](std::string_view) { return true; }
        );

        std::string recuperacion =
            "#definir RECUPERADO\n"
            "#si RECUPERADO\n"
            "INCLUSION_RECUPERADA\n"
            "#fin_si\n";

        bool recuperado = false;

        try
        {
            procesador.procesar(recuperacion.data(), recuperacion.size());
            recuperado = recuperacion.find("INCLUSION_RECUPERADA") != std::string::npos;
        }
        catch (...)
        {
        }

        informar("Recuperacion tras fallo de inclusion", errorDetectado && recuperado);
    }

    // 33. Comilla escapada al final.
    {
        nnpp::Procesador procesador;
        bool callbackEjecutado = false;

        procesador.establecer_callback_inclusion(
            [&](std::string_view)
            {
                callbackEjecutado = true;
                return true;
            }
        );

        std::string texto = "#incluir \"archivo\\\"\n";
        bool errorDetectado = false;

        try
        {
            procesador.procesar(texto.data(), texto.size());
        }
        catch (const std::exception&)
        {
            errorDetectado = true;
        }

        informar("Comilla escapada al final", errorDetectado && !callbackEjecutado);
    }

    // 34. Inclusion con ruta vacia.
    {
        nnpp::Procesador procesador;
        bool callbackEjecutado = false;

        procesador.establecer_callback_inclusion(
            [&](std::string_view ruta)
            {
                callbackEjecutado = true;
                return ruta.empty();
            }
        );

        std::string texto = "#incluir \"\"\n";
        bool correcto = false;

        try
        {
            procesador.procesar(texto.data(), texto.size());
            correcto = callbackEjecutado;
        }
        catch (...)
        {
        }

        informar("Inclusion con ruta vacia", correcto);
    }

    // 35. Cadena incompleta en directiva personalizada.
    {
        nnpp::Procesador procesador;
        bool callbackEjecutado = false;

        procesador.establecer_callback_directiva(
            [&](std::string_view, std::string_view)
            {
                callbackEjecutado = true;
                return true;
            }
        );

        std::string texto = "#personalizada \"dato\\\"\n";
        bool errorDetectado = false;

        try
        {
            procesador.procesar(texto.data(), texto.size());
        }
        catch (const std::exception&)
        {
            errorDetectado = true;
        }

        informar("Cadena incompleta en directiva personalizada",
            errorDetectado && !callbackEjecutado);
    }

    // 36. Cierre condicional sin salto final.
    probar_salida(
        "Cierre condicional sin salto final",
        "#definir A\n"
        "#si A\n"
        "CIERRE_SIN_SALTO_OK\n"
        "#fin_si",
        {"CIERRE_SIN_SALTO_OK"},
        {}
    );

    std::cout << '\n'
              << "Pruebas ejecutadas: " << pruebasTotales << '\n'
              << "Correctas: " << pruebasCorrectas << '\n'
              << "Fallidas: " << pruebasFallidas << '\n';

    return pruebasFallidas == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

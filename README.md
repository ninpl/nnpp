<div align="center">

```ocaml
NUNCA OMITIR / IGNORAR / EVITAR LEERME
```

</div>

<h1 align="center">
  <br>
  <a href="https://github.com/Nervelink/nvh"><img src="./res/logo.png" alt="LogoRepo" width="100"></a>
  <br>
  nnpp
  <br>
</h1>

<h4 align="center">Biblioteca de <a href="https://en.wikipedia.org/wiki/Graphics_library" target="_blank">preprocesamiento</a> de texto escrita en C++.</h4>

<p align="center">
  <a href="https://cppreference.com/cpp/17">
    <img src="https://img.shields.io/badge/cpp-17-blue"
         alt="cpp">
  </a>
  <a href="https://www.jetbrains.com/es-es/clion/">
    <img src="https://img.shields.io/badge/Clion-2026-blue">
  </a>
</p>

<pre align="center">
  <a href="#configuracion">CONFIGURACION</a> • <a href="#dependencias">DEPENDENCIAS</a> • <a href="#descargar">DESCARGAR</a> • <a href="#colaboradores">COLABORADORES</a> • <a href="#licencia">LICENCIA</a>
</pre>

<p align="center">
  <sup>
      <sup>
            Español,
            <strike>Ingles</strike>,
            <strike>Chino (中文)</strike>
      </sup>
  </sup>
</p>

## :octocat: ‎ <sup><sub><samp>¡HOLA! ¡GRACIAS POR VENIR!</samp></sub></sup>
     
# **NNPP — Nineplus Preprocesador**

NNPP (Nineplus Preprocesador) es una biblioteca de preprocesamiento de texto escrita en C++, diseñada para ofrecer un sistema sencillo, ligero y extensible de procesamiento mediante directivas.
El proyecto está inspirado en la filosofía de los preprocesadores de texto de cabecera única (single-header).

## Objetivos:

- Proporcionar un preprocesador independiente y sin dependencias externas.
- Concentrar toda la implementación en un único archivo de cabecera.
- Permitir definir y evaluar condiciones para controlar el contenido procesado.
- Facilitar la inclusión de otros archivos mediante funciones de retorno (callbacks).
- Permitir registrar directivas personalizadas.
- Mantener una implementación sencilla, eficiente y fácil de integrar.

## Directivas previstas

| Directiva | Descripción |
|---|---|
| `#definir` | Crear una definición. |
| `#indefinir` | Eliminar una definición. |
| `#si` | Evaluar una condición. |
| `#sino_si` | Evaluar una condición alternativa. |
| `#sino` | Ejecutar el bloque alternativo. |
| `#fin_si` | Finalizar un bloque condicional. |
| `#incluir` | Incluir otro archivo mediante un callback. |

También se contempla la posibilidad de registrar directivas personalizadas para ampliar el comportamiento del procesador.

## Ejemplo de sintaxis prevista

```cpp
#definir VERSION_AVANZADA

#si VERSION_AVANZADA
    Caracteristica = "Avanzada"
#sino
    Caracteristica = "Basica"
#fin_si
```

## 📦 Características previstas

- Procesamiento directo de búferes de texto.
- Evaluación de condiciones mediante operadores lógicos.
- Compatibilidad con condiciones anidadas.
- Inclusión de archivos externos.
- Extensibilidad mediante callbacks.
- Control de errores y localización de líneas.
- Implementación de cabecera única.

<div align="center">

```ocaml
CLIC O TOQUE ❲☰❳ PARA VER EL ESPEJO
```

</div>
<p align="right">
  [<a href="https://github.com/ninpl/nnpp">espejo</a>]
</p>

## ⚙️ <samp>Configuracion</samp>

Requisitos

- C++17 o superior.
- No se prevén dependencias externas.

## 👥 Colaboradores

1. ¡Bifurcalo!
2. Crea tu rama de características: `git checkout -b my-new-feature`
3. Confirme sus cambios: `git commit -am 'Add some feature'`
4. Empuje la rama: `git push origin my-new-feature`
5. Envíe una pull request: D

El proyecto ahora es mantenido por [N9+](https://github.com/ninpl) con ayuda de los colaboradores ([lista](https://github.com/ninpl/nnpp/graphs/contributors)).

<!-- ALL-CONTRIBUTORS-LIST:START - Do not remove or modify this section -->
<!-- prettier-ignore -->

| [<img src="https://avatars3.githubusercontent.com/u/7427480?s=460&u=6c19110c744836fd6265dd1b4781e6ddd22dd20a&v=4" width="100px;"/><br /><sub><b>N9+</b></sub>](https://ninpl.com/)<br />  |
 | :-----------------------------------------------------------------------------------------------------------------------------------------------------------: |

<!-- ALL-CONTRIBUTORS-LIST:END -->

## 🙏 <samp>Agradecimientos</samp>

|           |   | Inspiración y Recursos     |         |    Licencia        |
|:---------:|:-:|:-------------------------------|:--------------------|:----------:|
|  Readme | 1 | [Harry Kurn](https://github.com/owl4ce)  |   |   [GPL-3.0](https://github.com/owl4ce/dotfiles/blob/ng/LICENSE)         |
|  contributors-img  | 2 | [Suguru Inatomi](https://github.com/lacolaco)         |   | Sin Licencia |
|  Shields  | 3 | [Thaddée Tyl](https://github.com/espadrine)         |   | [CC0 LICENSE](https://github.com/badges/shields/blob/master/LICENSE) |

## 📜 <samp>Licencia</samp>

<pre align="center">
  <a href="https://github.com/ninpl/nnpp/blob/master/LICENSE">MIT</a> • <a href="https://ninpl.com">ninpl.com</a> • <a href="https://github.com/ninpl">@ninpl</a>
</pre>

<pre align="center">
  <a href="#readme">VOLVER ARRIBA</a>
</pre>

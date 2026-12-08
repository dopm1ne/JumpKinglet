# JumpKinglet 1.0.0

**Reimplementación nativa de Jump King para PlayStation Portable.**

[English](../README.md) · [Instalación](INSTALLATION.md) · [Controles](CONTROLS.md) · [Documentación](README.md)

JumpKinglet lleva la campaña Main Babe a PSP mediante un motor independiente en C++17, diseñado para el hardware de la consola, el juego sin conexión y las plataformas de precisión.

<p align="center">
  <a href="https://github.com/dopm1ne/JumpKinglet/releases/download/v1.0.0/JumpKinglet-1.0.0-PSP.zip"><img alt="Descargar JumpKinglet 1.0.0 para PSP" src="https://img.shields.io/badge/Descargar-JumpKinglet%201.0.0-238636?style=for-the-badge&amp;logo=playstation&amp;logoColor=white"></a>
</p>
<p align="center">Paquete completo para PSP · 62,9 MB · Extraer y jugar<br>
  <a href="https://github.com/dopm1ne/JumpKinglet/releases/tag/v1.0.0">Notas de la versión</a> · <a href="https://github.com/dopm1ne/JumpKinglet/releases/download/v1.0.0/JumpKinglet-1.0.0-PSP.zip.sha256">SHA-256</a>
</p>

## Capturas

| | |
| :---: | :---: |
| ![Título](screenshots/title.png) | ![Menú principal](screenshots/main-menu.png) |
| Título | Menú principal |
| ![Partida](screenshots/gameplay.png) | ![Salto](screenshots/jump.png) |
| Partida | Salto |
| ![Pausa](screenshots/pause-en.png) | ![Controles](screenshots/controls.png) |
| Pausa | Controles |

Capturas nativas de 480 × 272 obtenidas en PPSSPP desde el ejecutable definitivo 1.0.0.

[Galería completa](screenshots/README.md).

## Características

- Campaña Main Babe de 43 pantallas, saltos cargados, superficies especiales, personajes, inventario y final.
- Renderizado GU nativo a 480 × 272 con área de juego 4:3.
- Autoguardado, continuación, configuración persistente y controles reasignables.
- Interfaz en inglés y español; cronómetro, progreso, FPS y batería opcionales.
- Carga de escenarios con memoria acotada, texturas indexadas y audio con búfer.

## Compatibilidad y rendimiento

Funcionamiento comprobado por el mantenedor en PSP-2000 y PSP-3000 reales. La meta es 60 FPS a 222 MHz. Las métricas instrumentadas corresponden a PSP-3000; PSP-1000 no está certificado. Consulta [validación de hardware](VALIDATION.md) para conocer los resultados y sus límites.

## Instalación

1. Descarga **[JumpKinglet-1.0.0-PSP.zip](https://github.com/dopm1ne/JumpKinglet/releases/download/v1.0.0/JumpKinglet-1.0.0-PSP.zip)** desde Releases.
2. Respalda tus partidas y ajustes si estás actualizando.
3. Extrae el ZIP en la raíz de la Memory Stick.
4. Abre JumpKinglet desde **Juego > Memory Stick**.

El paquete completo incluye todos los recursos necesarios. No requiere descargas adicionales, conversiones ni compilación.

[Guía de instalación](INSTALLATION.md) · [Compilación](BUILD.md) · [Recursos](ASSETS.md)

## Controles

| Botón | Acción |
| --- | --- |
| Cruceta izquierda/derecha o L/R | Mover |
| X | Mantener para cargar, soltar para saltar |
| Cuadrado | Interactuar / confirmar |
| Triángulo | Estadísticas |
| START | Pausa |

En Opciones puedes configurar los controles, el idioma y el HUD.

## Desarrollo y créditos

[Arquitectura](ARCHITECTURE.md) · [Pruebas](TESTING.md) · [Extender el motor](EXTENDING.md) · [Contribuir](../CONTRIBUTING.md)

Reimplementación PSP: **dopm1ne**. Juego original: **Nexile**.

Proyecto independiente y no oficial. Se conserva la atribución al juego original. Los recursos originales mantienen sus derechos. El código propio del motor se distribuye bajo [licencia MIT](../LICENSE). Los recursos originales están excluidos de la licencia MIT. Consulta los [avisos de terceros](../THIRD_PARTY_NOTICES.md).

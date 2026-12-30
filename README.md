# Pac-Dimension

Proyecto final de la asignatura. Una versión en 3D del clásico Pac-Man, hecha con **PhysX** y con efectos físicos añadidos: plataformas de salto, viento, ráfagas, bloques que caen y explosiones.

**Autor:** Sergio Valiente Urueña
**Release del proyecto final:** `[TAG]` (completar con el nombre del release en GitHub)

## Objetivo

Come todas las píldoras del laberinto y evita que los fantasmas te atrapen. Si un fantasma te toca, Pac-Man explota y reaparece en su punto de inicio.

Además del laberinto clásico, hay tres elementos que cambian el juego:

- **Plataformas de salto (naranjas):** te lanzan por encima de los muros.
- **Viento:** el viento cambia de dirección de forma aleatoria y, si saltas por encima de los muros, una ráfaga te arrastra en esa dirección. Las partículas azul claro indican hacia dónde sopla.
- **Bloques que caen:** cada pocos segundos cae un bloque gris sobre el laberinto. Al aterrizar se queda fijo y corta el paso, y si te cae encima, mueres.

## Cómo jugar

### Controles

| Tecla | Acción |
|---|---|
| `i` | Mover hacia delante |
| `k` | Mover hacia atrás |
| `j` | Mover a la izquierda |
| `l` | Mover a la derecha |
| `c` | Cambiar de cámara (tercera persona / cenital) |

El movimiento depende de la cámara:

- **Cenital:** absoluto. `i` sube, `k` baja, `j` va a la izquierda y `l` a la derecha del mapa.
- **Tercera persona:** relativo a hacia dónde mira Pac-Man. `i` sigue recto, `k` da media vuelta, y `j` y `l` giran a su izquierda y a su derecha.

Pac-Man cambia de dirección en las intersecciones: pulsa la tecla con antelación y girará al llegar al centro de la celda.

### Elementos del juego

| Elemento | Aspecto | Qué hace |
|---|---|---|
| Muros | Azul | Bloquean el paso |
| Píldoras | Amarillas, pequeñas | Se comen al tocarlas |
| Píldoras grandes | Amarillas, grandes | Se comen igual que las normales |
| Fantasmas | Rojos | Se mueven solos eligiendo una dirección al azar en cada intersección. Si te tocan, mueres |
| Plataformas de salto | Naranjas | Te impulsan hacia arriba cuando pasas por encima |
| Bloques | Grises, grandes | Caen del cielo, se quedan fijos y cortan el paso |
| Viento | Partículas azul claro | Indican la dirección del viento |

Consejos:

- Si un bloque te corta el camino, puedes saltarlo con una plataforma de salto.
- Mientras vuelas por encima de los muros apenas puedes controlar a Pac-Man: el viento decide hacia dónde caes.
- Los fantasmas también usan las plataformas si pasan por encima.

## Mapa (`map.txt`)

El laberinto se lee de `map.txt`. La primera línea indica el número de **columnas y filas**, y el resto son los caracteres de cada celda:

| Carácter | Significado |
|---|---|
| `x` | Muro |
| `-` | Celda vacía |
| `o` | Píldora |
| `O` | Píldora grande |
| `P` | Posición inicial de Pac-Man |
| `g` | Fantasma |
| `J` | Plataforma de salto |
| `n` | Casa de los fantasmas (no transitable) |

Se puede modificar el mapa y volver a entrar en la escena para probarlo, sin recompilar.

## Estructura del proyecto

| Carpeta | Contenido |
|---|---|
| `FinalProject/` | Clases del proyecto: `FinalScene` (la escena), `Character`, `PacMan`, `Ghost`, `Map`, `JumpPlatform` y `GameEvents` |
| `Particle/` y `Forces/` | Sistema de partículas, generadores de partículas y generadores de fuerzas (viento, explosión, etc.) |
| `Practica5/` | Sistema de sólidos rígidos (`SistemaSolidoRigido`) y sus generadores de fuerza (gravedad, viento, muelle) |
| `Scenes/` | Clase base `Scene`, gestor de escenas y las escenas de las prácticas |
| `Utils/` | Vectores y distribuciones de probabilidad |
| `map.txt` | Mapa del laberinto |

La memoria del proyecto describe los modelos físicos y los ficheros y líneas donde se implementa cada requisito.

## Físicas empleadas

- Sólidos rígidos de PhysX: personajes dinámicos, muros estáticos y triggers (píldoras y plataformas).
- Movimiento por fuerzas, con una fuerza de dirección que lleva a cada personaje a su velocidad de marcha.
- Dos sistemas de partículas, uno de viento y otro de explosión, con distribuciones de probabilidad, vida limitada y masas distintas.
- Generadores de fuerzas: arrastre del viento, explosión con frente de onda y ráfaga.
- Muelle en las plataformas de salto.
- Sistema de sólidos rígidos que genera los bloques que caen.
- Orientación de los personajes con un cuaternión calculado a mano.
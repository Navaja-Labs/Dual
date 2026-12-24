# DUAL Universal Semantics
## Diccionario normativo de caracteres, tokens, palabras, tipos y operadores

**Estado:** borrador de diseño normativo (propuesto; pendiente de ratificación).  
**Lenguaje:** DUAL  
**Archivo fuente:** `.dual`  
**Implementación de referencia:** compilador `dual` / alias temporal `dualc`  
**Última revisión:** 2026-12-24

> Este documento define cómo debe interpretarse cada categoría del lenguaje. No afirma que el compilador actual implemente estas reglas. Las decisiones marcadas como **Propuesta** necesitan aprobación antes de convertirse en contrato estable. Las capacidades no implementadas no deben anunciarse como disponibles.

## 1. Propósito y alcance

DUAL tendrá un solo lenguaje, un solo modelo semántico y un único frontend compartido. Español e inglés son dos vocabularios equivalentes para las mismas construcciones; no son dialectos ni lenguajes distintos. Un archivo puede mezclar ambos idiomas.

El modelo debe servir al lenguaje general y a sus perfiles de destino: aplicaciones, servicios, videojuegos, ciencia, sistemas, redes, IA, automatización, microcontroladores y circuitos digitales. Un perfil puede restringir operaciones por razones de seguridad o capacidad del destino, pero no debe inventar una segunda semántica incompatible.

### 1.1 Palabras de estado

| Etiqueta | Significado |
|---|---|
| **Requisito** | Decisión expresamente solicitada para DUAL. |
| **Propuesta** | Regla concreta sugerida aquí; requiere ratificación. |
| **Especificado** | La regla ya tiene definición escrita, pero puede no estar implementada. |
| **Implementado** | Existe código que la implementa en el compilador. |
| **Probado** | Hay pruebas automatizadas que verifican la regla. |
| **Futuro** | Idea reservada; no forma parte del lenguaje disponible. |

Una regla solo puede marcarse **Probado** si existe una prueba reproducible. Una prueba del lexer no demuestra que la semántica completa esté implementada.

## 2. Modelo de caracteres

### 2.1 Codificación

**Requisito:** los archivos DUAL usan UTF-8.

**Propuesta normativa:**
- La versión Unicode se fija por versión publicada del lenguaje. La primera versión objetivo propone Unicode 17.0.0.
- Solo se aceptan Unicode scalar values: U+0000..U+D7FF y U+E000..U+10FFFF.
- Se rechazan UTF-8 inválido, secuencias overlong, sustitutos UTF-16 codificados como UTF-8 y valores superiores a U+10FFFF.
- El compilador conserva los bytes originales para diagnósticos y rangos de fuente.
- Las posiciones visibles se cuentan en escalares Unicode, no en bytes UTF-8.
- No se depende de la configuración regional del sistema operativo para clasificar caracteres.

### 2.2 Categorías

| Categoría | Ejemplos | Uso propuesto |
|---|---|---|
| Letras | `A-Z`, `a-z`, `ñ`, `Ω`, `Ж`, letras CJK | Identificadores según UAX #31. |
| Marcas combinantes | U+0301 (acento combinante) | Continuación de identificador cuando lo permita XID_Continue; también texto. |
| Dígitos decimales | `0-9` | Literales numéricos ASCII en la primera versión. |
| Dígitos de otros sistemas | `٠١٢`, `१२३`, `１２３` | Texto Unicode; no forman números en la primera versión. |
| Espacio ASCII | espacio, tabulador | Separación; tabulador no permitido para sangría. |
| Saltos de línea | LF, CRLF, CR | Separación de instrucciones y líneas. |
| Símbolos ASCII | `+`, `-`, `*`, `/`, `=` | Operadores o puntuación definidos en este documento. |
| Símbolos Unicode equivalentes | `×`, `÷`, `≠`, `≤`, `≥`, `¬`, `∧`, `∨` | Alias explícitos propuestos; nunca equivalencia por parecido visual. |
| Emoji | `😀`, `🧠` | Permitidos dentro de cadenas y comentarios; no son identificadores u operadores automáticamente. |
| Controles de formato | bidi controls, zero-width controls | Rechazados en identificadores y código activo, salvo excepciones documentadas en cadenas. |
| Símbolos desconocidos | cualquier símbolo sin definición | Error léxico; nunca se ignora silenciosamente. |

Las categorías Unicode se determinan con tablas Unicode versionadas y vendorizadas en el repositorio. No se permite asumir que cualquier byte no ASCII es una letra.

### 2.3 Identificadores

**Propuesta:**
1. Un identificador comienza con `XID_Start` o `_`.
2. Los caracteres siguientes deben ser `XID_Continue`.
3. Los identificadores distinguen mayúsculas y minúsculas: `dato` y `Dato` son distintos.
4. La identidad se compara en NFC. El compilador conserva el texto fuente original.
5. Dos declaraciones que colisionen tras normalización NFC producen error.
6. Los controles bidi y los caracteres default-ignorable no se permiten en identificadores.
7. Se advierte sobre mezcla sospechosa de escrituras y caracteres confusables.
8. No se convierten letras visualmente parecidas de distintos alfabetos en la misma letra.
9. Los nombres de palabras reservadas no pueden usarse como identificadores sin un mecanismo de escape que se especifique posteriormente.

Ejemplos propuestos:

```dual
tarea calcular_total()
    sea año := 2026
    sea señal = "listo"
    imprimir(año)
```

Los siguientes casos deben producir diagnóstico:
- identificador que comienza con un dígito;
- identificador con espacio o puntuación no permitida;
- identificadores distintos en bytes pero iguales tras NFC;
- identificador que contiene controles bidi;
- símbolo Unicode no admitido como parte de identificador.

### 2.4 Espacios y líneas

- El espacio ASCII separa tokens.
- LF, CRLF y CR representan un salto de línea lógico.
- Los tabuladores no se permiten en la sangría del código.
- La primera versión propone rechazar espacios Unicode fuera de cadenas y comentarios para evitar diferencias invisibles.
- Los comentarios y cadenas pueden contener Unicode válido.
- Los caracteres invisibles de control se diagnostican; no deben cambiar silenciosamente el orden visual del código.

### 2.5 Comentarios

**Propuesta:** `//` inicia un comentario hasta el final de la línea. El contenido se trata como texto y no produce tokens, pero debe contener UTF-8 válido. Los comentarios multilínea quedan reservados hasta definir su sintaxis.

## 3. Tokens y reglas léxicas

El lexer transforma caracteres en tokens. No decide por sí solo si una operación es válida para un tipo o destino.

### 3.1 Clases de token

| Token | Función |
|---|---|
| Identificador | Nombre de variable, tarea, tipo o miembro. |
| Número | Literal entero o de punto flotante. |
| Cadena | Secuencia de escalares Unicode. |
| Carácter | Un único Unicode scalar value. |
| Operador | Operación o asignación. |
| Puntuación | Separadores, agrupadores y terminadores. |
| Nueva línea | Límite lógico de línea. |
| EOF | Fin del archivo. |
| Error | Entrada inválida; incluye rango de fuente. |

Cada token debe conservar tipo, lexema original, offset inicial/final y posición de línea/columna. El lexer debe avanzar incluso ante entrada inválida para evitar bucles infinitos.

### 3.2 Coincidencia

Cuando varios tokens puedan comenzar en el mismo punto, se aplica **maximal munch**: se elige el token válido más largo. Por ejemplo, `...` se reconoce antes que `..` y `.`; `>=` antes que `>`.

Los símbolos desconocidos generan error con ubicación. No se descartan ni se reinterpretan como espacios.

## 4. Literales numéricos

### 4.1 Bases enteras

**Propuesta de sintaxis:**

| Base | Prefijo | Ejemplo |
|---|---|---|
| Decimal | ninguno | `42` |
| Binaria | `0b` o `0B` | `0b101010` |
| Octal | `0o` o `0O` | `0o52` |
| Hexadecimal | `0x` o `0X` | `0x2A` |

Los guiones bajos separan dígitos: `1_000_000`, `0xFF_A0`. No pueden aparecer al inicio o final del número, junto al prefijo, repetidos ni inmediatamente antes del punto o exponente.

Un dígito no válido para la base produce error. Por ejemplo, `0b102` es inválido; no se interpreta como dos números.

### 4.2 Punto flotante

**Propuesta:**
- `3.14`
- `0.5`
- `1e6`
- `1.25e-3`

El punto decimal requiere dígitos en al menos uno de sus lados, y el exponente requiere al menos un dígito. La forma exacta de exponentes hexadecimales queda pendiente.

### 4.3 Sufijos

Sufijos propuestos:

- Enteros con signo: `i8`, `i16`, `i32`, `i64`, `i128`.
- Enteros sin signo: `u8`, `u16`, `u32`, `u64`, `u128`.
- Punto flotante: `f16`, `f32`, `f64`; `f128` solo si el destino define soporte real.

Ejemplos: `255u8`, `-12i32`, `0xFFu16`, `1.5f32`.

El signo menos es un operador unario, no parte del token numérico. Por eso `-12` equivale a aplicar negación unaria al literal `12`.

### 4.4 Conversión y rango

**Propuesta:**
- Los literales se analizan sin truncamiento.
- Un literal tipado debe caber exactamente en el tipo declarado.
- Un valor fuera de rango produce error de compilación cuando es constante.
- No se permite truncamiento, wraparound ni cambio de signo implícito.
- Las conversiones entre anchuras requieren conversión explícita y validación del rango.
- El tipo por defecto de un entero sin sufijo y las reglas de inferencia contextual deben fijarse antes de estabilizar la versión 1.0.

### 4.5 Tipos numéricos futuros

Big integers de compilación, fixed-point, decimal exacto, racionales, complejos, vectores y matrices son extensiones futuras. No se deben aceptar como tipos existentes hasta especificar representación, precisión, operaciones y comportamiento por destino.

## 5. Cadenas y caracteres

### 5.1 Cadenas

**Propuesta:** las cadenas se delimitan con comillas dobles: `"Hola, mundo"`. Contienen Unicode válido y no pueden cruzar líneas en la primera versión, salvo que se apruebe una sintaxis multilínea.

Escapes propuestos:

| Escape | Significado |
|---|---|
| `\\n` | salto de línea |
| `\\r` | retorno de carro |
| `\\t` | tabulador |
| `\\0` | U+0000 |
| `\\\\` | barra inversa |
| `\\"` | comilla doble |
| `\\'` | comilla simple |
| `\\u{HEX}` | Unicode scalar indicado en hexadecimal |

Un escape Unicode debe representar un scalar válido. Se rechazan sustitutos y valores fuera del rango Unicode. Un escape desconocido es error, no texto literal silencioso.

### 5.2 Caracteres

**Propuesta:** los literales de carácter usan comillas simples y representan exactamente un Unicode scalar value: `'A'`, `'ñ'`, `'😀'`. Una secuencia de varios escalares es error. Un carácter no es lo mismo que un byte UTF-8.

La representación en memoria de `caracter/char` y sus conversiones a bytes deben definirse explícitamente para cada ABI.

## 6. Palabras reservadas y bilingüismo

### 6.1 Regla bilingüe

Cada pareja español/inglés de esta tabla representa exactamente el mismo token semántico. Se pueden mezclar dentro de un archivo. El idioma de una palabra no cambia precedencia, tipos, errores ni comportamiento.

| Español | Inglés | Significado |
|---|---|---|
| `tarea` | `task` | Declaración de tarea/función. |
| `si` | `if` | Condicional. |
| `sino` | `else` | Rama alternativa. |
| `repetir` | `repeat` | Construcción de repetición; forma exacta pendiente. |
| `mientras` | `while` | Bucle condicionado. |
| `imprimir` | `print` | Operación de salida de texto. |
| `devolver` | `return` | Retorno desde una tarea. |
| `o_si_falla` | `or_fail` | Propagación/manejo de fallo; contrato pendiente. |
| `sea` | `let` | Declaración de binding local en el bootstrap actual; mutabilidad final pendiente. |
| `variable` | `var` | Declaración mutable propuesta en LANGUAGE-SPEC; no implementada. |
| `para` | `for` | Iteración propuesta en LANGUAGE-SPEC; no implementada. |
| `en` | `in` | Membresía/iteración propuesta en LANGUAGE-SPEC; no implementada. |
| `retornar` | `return` | Alias ya propuesto en LANGUAGE-SPEC; relación con `devolver` pendiente de unificar. |
| `romper` | `break` | Salida de bucle propuesta; no implementada. |
| `continuar` | `continue` | Continuación de bucle propuesta; no implementada. |
| `verdadero` | `true` | Literal lógico propuesto en LANGUAGE-SPEC; no implementado. |
| `falso` | `false` | Literal lógico propuesto en LANGUAGE-SPEC; no implementado. |
| `nulo` | `null` | Literal de ausencia propuesto en LANGUAGE-SPEC; tipo/reglas pendientes. |
| `usar` | `use` | Declaración de importación propuesta; gramática pendiente. |
| `publico` | `public` | Visibilidad propuesta; no implementada. |
| `privado` | `private` | Visibilidad propuesta; no implementada. |
| `estructura` | `struct` | Declaración de estructura propuesta; no implementada. |
| `enumeracion` | `enum` | Declaración de enumeración propuesta; no implementada. |
| `seguro` | `safe` | Vocabulario reservado propuesto; forma exacta pendiente. |
| `inseguro` | `unsafe` | Límite inseguro propuesto; gramática pendiente. |
| `y` | `and` | Conjunción lógica. |
| `o` | `or` | Disyunción lógica. |
| `no` | `not` | Negación lógica. |

Las palabras `sea/let` se documentan porque ya aparecen en el compilador bootstrap, pero su semántica completa aún requiere especificación.

### 6.2 Palabras de hardware

| Español | Inglés | Significado previsto |
|---|---|---|
| `entrada` | `input` | Declara/configura una señal como entrada. |
| `salida` | `output` | Declara/configura una señal como salida. |
| `encender` | `on` | Establece señal digital activa. |
| `apagar` | `off` | Establece señal digital inactiva. |
| `esperar` | `wait` | Espera duración o evento; sobrecargas pendientes. |
| `al_cambiar` | `on_change` | Rutina activada por cambio de señal. |
| `leer_analogico` | `read_analog` | Lee una entrada analógica. |
| `filtro` | `debounce` | Filtrado/antirrebote de una señal. |
| `circuito` | `circuit` | Declara un bloque de circuito digital. |
| `reloj` | `clock` | Señal de reloj. |
| `reiniciar` | `reset` | Señal o acción de reinicio. |
| `al_subir` | `on_rise` | Evento de flanco ascendente. |
| `al_bajar` | `on_fall` | Evento de flanco descendente. |

La palabra `pin` es un término común de hardware, sin traducción alternativa obligatoria. Estas palabras describen construcciones previstas; su gramática y ejecución dependen del perfil correspondiente.

### 6.3 Palabras reservadas no decididas

La especificación `LANGUAGE-SPEC.md` ya enumera otras parejas propuestas, incluidas `verdadero/true`, `falso/false`, `nulo/null`, `variable/var`, `para/for`, `usar/use`, `estructura/struct` e `inseguro/unsafe`; se reflejan arriba para mantener un inventario común. Su presencia en una tabla de diseño no implica que el compilador las reconozca. La relación definitiva entre `devolver/return` (requisito solicitado) y `retornar/return` (forma usada en LANGUAGE-SPEC) debe resolverse antes de congelar el vocabulario. Otras palabras como `async/await` y `none` no se reservan hasta especificarlas.

## 7. Tipos

### 7.1 Tipos solicitados

| Tipo DUAL | Equivalente inglés | Dominio previsto |
|---|---|---|
| `texto` | `text` | Texto Unicode. |
| `numero` | `number` | Tipo numérico general; definición concreta pendiente. |
| `bit` | — | Valor lógico binario. |
| `bits[N]` | — | Vector de N bits. |
| `u8`, `u16`, `u32` | — | Enteros sin signo de anchura fija. |

También se proponen `i8/i16/i32/i64/i128`, `u64/u128`, `f16/f32/f64` y `caracter/char`. Su disponibilidad debe depender de la especificación y capacidades verificadas del destino.

### 7.2 Reglas generales propuestas

- Tipado estático y estricto como base.
- No hay conversión implícita que pierda información.
- No hay reinterpretación silenciosa entre enteros con signo y sin signo.
- Operaciones incompatibles producen diagnóstico en compilación.
- `bits[N]` tiene anchura N conocida en compilación; N debe ser mayor que cero y estar dentro de límites del destino.
- La representación, alineación y ABI de cada tipo se documentan por target.
- `texto` no equivale a una secuencia de bytes arbitraria.
- `numero` no debe usarse para ocultar precisión, anchura o signo ambiguos; su definición final debe elegir reglas deterministas.

### 7.3 Memoria y seguridad

En el perfil inicial de hardware/circuitos:
- no se permite asignación dinámica;
- el tamaño de almacenamiento debe poder determinarse antes de generar el diseño;
- los accesos a registros y memoria mapeada deben tener semántica observable definida;
- el compilador aplica las propiedades de acceso necesarias (incluido `volatile` al generar C embebido cuando corresponda), sin exigir al usuario escribir detalles accidentales del backend;
- los accesos fuera de rango y conversiones inválidas son errores o fallos controlados, nunca comportamiento silenciosamente indefinido.

La política exacta de memoria dinámica para otros perfiles queda separada y pendiente.

## 8. Operadores

### 8.1 Inventario

| Operador | Nombre | Significado previsto |
|---|---|---|
| `+` | suma | Suma numérica; concatenación solo si se define explícitamente para texto. |
| `-` | resta/negación | Resta binaria o negación unaria. |
| `*` | multiplicación | Producto numérico. |
| `/` | división | División según tipo; división por cero es error/fallo. |
| `%` | módulo | Resto para enteros; regla de signo pendiente de fijar. |
| `=` | igualdad | Comparación; no asigna. |
| `!=` | desigualdad | Negación de igualdad. |
| `<`, `<=` | menor | Comparación ordenada. |
| `>`, `>=` | mayor | Comparación ordenada. |
| `y/and` | conjunción | AND lógico con cortocircuito propuesto. |
| `o/or` | disyunción | OR lógico con cortocircuito propuesto. |
| `no/not` | negación | NOT lógico. |
| `&` | AND bit a bit | Operación por bit. |
| `|` | OR bit a bit | Operación por bit. |
| `^` | XOR bit a bit | Operación por bit. |
| `~` | complemento | Invierte bits. |
| `<<` | desplazamiento izq. | Desplaza bits. |
| `>>` | desplazamiento der. | Desplaza bits; extensión de signo pendiente por tipo. |
| `:=` | inicialización/asignación | Sintaxis de binding/asignación propuesta; no es igualdad. |
| `<- ` | flecha | Reservada para sintaxis contextual; sin semántica general aprobada. |

Alias Unicode propuestos:

| Unicode | Alias ASCII | Semántica |
|---|---|---|
| `×` | `*` | Multiplicación. |
| `÷` | `/` | División. |
| `≠` | `!=` | Desigualdad. |
| `≤` | `<=` | Menor o igual. |
| `≥` | `>=` | Mayor o igual. |
| `¬` | `not` | Negación lógica. |
| `∧` | `and` | Conjunción lógica. |
| `∨` | `or` | Disyunción lógica. |

Los alias Unicode son explícitos y no autorizan a aceptar cualquier símbolo parecido.

### 8.2 Diferencia entre `:=` y `=`

**Propuesta fundamental:**
- `=` compara dos valores y produce un resultado lógico.
- `:=` introduce o asigna un valor según las reglas de binding.
- Nunca se intercambian automáticamente.

Ejemplo conceptual:

```dual
sea resultado := 20 + 22
si resultado = 42
    imprimir("correcto")
```

La forma definitiva de declaración y reasignación debe armonizarse con `sea/let` antes de estabilizar la gramática.

### 8.3 Precedencia propuesta

De mayor a menor:

| Nivel | Operadores | Asociatividad |
|---:|---|---|
| 1 | llamada `()`, índice `[]`, miembro `.` | izquierda |
| 2 | unarios `-`, `+`, `!`, `~`, `no/not` | derecha |
| 3 | `*`, `/`, `%` | izquierda |
| 4 | `+`, `-` | izquierda |
| 5 | `<<`, `>>` | izquierda |
| 6 | `<`, `<=`, `>`, `>=` | no asociativos |
| 7 | `=`, `!=` | no asociativos |
| 8 | `&` | izquierda |
| 9 | `^` | izquierda |
| 10 | `|` | izquierda |
| 11 | `and/y` | izquierda, cortocircuito |
| 12 | `or/o` | izquierda, cortocircuito |
| 13 | asignación `:=` | derecha, sujeto a gramática |

Esta tabla es una propuesta para revisión, no una garantía del parser actual.

### 8.4 Aritmética segura

**Propuesta:**
- El desbordamiento de enteros detectado en operaciones ordinarias produce un error/fallo controlado.
- No se permite que el backend cambie silenciosamente la semántica de overflow.
- División por cero produce fallo controlado.
- El caso mínimo entero dividido por `-1` debe producir overflow controlado cuando el resultado no quepa.
- Los desplazamientos con cantidad negativa o mayor/igual a la anchura del operando son inválidos.
- Las operaciones de punto flotante siguen una política IEEE-754 explícita por tipo y target; NaN, infinitos y redondeo se especificarán por separado.
- Los casts con pérdida requieren sintaxis explícita y una política definida (comprobar, saturar o truncar); no se elige una silenciosamente.

## 9. Puntuación y delimitadores

| Símbolo | Función propuesta |
|---|---|
| `()` | Agrupación y argumentos de llamada. |
| `[]` | Índices y tipos de anchura fija como `bits[N]`. |
| `{}` | Bloques explícitos, si se aprueban; la sangría significativa sigue siendo el modelo base. |
| `.` | Acceso a miembro. |
| `..` | Rango abierto/cerrado según gramática futura. |
| `...` | Elipsis; reservado hasta definir contexto. |
| `,` | Separador de elementos/argumentos. |
| `:` | Introducción de bloque o anotación contextual. |
| `::` | Calificación de nombre, reservada. |
| `;` | No requerido como terminador en el estilo de sangría; uso futuro reservado. |
| `?` | Reservado para sintaxis opcional/condicional. |
| `??` | Reservado para coalescencia. |
| `?.` | Reservado para acceso opcional. |
| `->` | Reservado para tipos/retornos o interfaces. |
| `=>` | Reservado para funciones lambda/armas de patrón. |
| `@` | Reservado para atributos/anotaciones. |
| `#` | Reservado para directivas/metadatos. |

Un símbolo reservado no tiene semántica ejecutable hasta que se documente su gramática y comportamiento.

## 10. Sangría y bloques

**Requisito de diseño:** DUAL usa sangría significativa.

**Propuesta:**
- La sangría se mide en espacios ASCII.
- Un nivel de sangría debe ser consistente dentro de un bloque.
- No se mezclan tabuladores y espacios.
- Una sangría inesperada o una dedentación que no coincida con un nivel previo es error.
- La cantidad de espacios por nivel se configura por convención del proyecto; no debe cambiar la semántica.
- Las líneas en blanco y comentarios no abren ni cierran bloques.
- La gramática define qué construcciones requieren bloque.

El compilador bootstrap todavía trata la sangría como decorativa; no debe afirmarse que valida estas reglas.

## 11. Semántica de tareas y control de flujo

### 11.1 `tarea/task`

Declara una unidad invocable de código. Antes de cerrar su semántica se deben definir:
- parámetros y argumentos;
- tipos de parámetros y retorno;
- sobrecarga y resolución de nombres;
- alcance y visibilidad;
- recursión;
- efectos y acceso a hardware;
- convenciones ABI y exportación/importación.

### 11.2 `si/if` y `sino/else`

Evalúan una condición lógica. La condición debe tener tipo lógico, no un número convertido implícitamente. Las ramas deben respetar el alcance de bloque. La sintaxis exacta se fija en la gramática.

### 11.3 `mientras/while`

Repite un bloque mientras la condición sea verdadera. Se debe definir el comportamiento de `break` y `continue` antes de introducir esas palabras.

### 11.4 `repetir/repeat`

Su forma y significado aún no están aprobados: podría ser repetición por cantidad, repetición hasta condición u otra construcción. No debe implementarse con semántica supuesta.

### 11.5 `devolver/return`

Termina la ejecución de la tarea actual y devuelve un valor cuando la firma lo requiere. Una tarea sin valor de retorno no puede devolver un valor. El análisis de rutas debe comprobar que todas las rutas de una tarea con retorno entregan un valor.

### 11.6 `imprimir/print`

Operación de salida de alto nivel. El formato, separación de argumentos, conversión de tipos, codificación y disponibilidad en targets sin consola deben especificarse por perfil. No debe asumirse que imprimir existe en un circuito digital.

### 11.7 `o_si_falla/or_fail`

**Pendiente crítico:** se solicitó esta construcción, pero falta decidir si propaga errores, aplica un valor alternativo, ejecuta un bloque de recuperación o combina esos comportamientos. No se le atribuye aquí una semántica definitiva.

## 12. Perfil de microcontroladores

El perfil de hardware conserva el sistema de tipos y frontend comunes, y agrega restricciones y operaciones verificables.

- `pin` identifica un pin o recurso de E/S declarado para un target.
- `entrada/input` configura el modo de entrada.
- `salida/output` configura el modo de salida.
- `encender/on` y `apagar/off` escriben el estado lógico activo/inactivo definido por la placa.
- `leer_analogico/read_analog` produce un valor con resolución y rango definidos por el target.
- `esperar/wait` debe indicar unidad y precisión; no se permite asumir que una espera bloqueante es segura dentro de una interrupción.
- `al_cambiar/on_change` declara una reacción a cambio de señal.
- `filtro/debounce` define filtrado temporal o lógico con parámetros explícitos.

Cada placa debe proporcionar un manifiesto de capacidades: pines disponibles, ADC, PWM, temporizadores, interrupciones, reloj, memoria y limitaciones. Un pin inexistente o una operación no soportada es error de compilación para ese target.

El compilador no debe inventar números de pin ni asumir que dos placas comparten el mismo mapa.

## 13. Perfil de circuitos digitales

### 13.1 Construcciones

- `circuito/circuit` declara una unidad de hardware sintetizable.
- `reloj/clock` identifica una señal de reloj.
- `reiniciar/reset` identifica una señal/acción de reinicio con polaridad y sincronía explícitas.
- `al_subir/on_rise` y `al_bajar/on_fall` describen eventos de flanco.

La sintaxis de puertos, anchuras, temporización, asignaciones concurrentes y módulos debe definirse antes de generar Verilog.

### 13.2 Lógica de bits

`bit` representa un valor binario 0 o 1 en lógica de dos estados. `bits[N]` representa N bits, con anchura conocida en compilación.

La lógica de cuatro estados `0/1/X/Z` es una extensión futura para simulación y modelado de hardware. No se debe confundir con `bit` binario ni introducir conversiones implícitas.

### 13.3 Restricciones

- No hay asignación dinámica en el perfil inicial de circuitos.
- No hay operaciones de tamaño no acotado.
- La anchura de señales debe ser estática.
- Los ciclos combinacionales deben detectarse o diagnosticarse según reglas de síntesis.
- Los dominios de reloj y cruces entre ellos deben declararse y verificarse.
- La simulación y la síntesis deben compartir la semántica definida, con diferencias de capacidades claramente documentadas.

## 14. Errores, diagnósticos y comportamiento indefinido

DUAL debe preferir errores detectados en compilación o fallos controlados en ejecución frente a comportamiento indefinido.

Clases mínimas:
1. Error de codificación: UTF-8 inválido.
2. Error léxico: símbolo, literal o escape inválido.
3. Error sintáctico: tokens en orden no permitido.
4. Error de nombre: identificador no declarado o duplicado.
5. Error de tipo: operación incompatible.
6. Error de rango: valor fuera de límites.
7. Error de destino: recurso/operación no soportado.
8. Error de seguridad: acceso inválido o efecto no permitido.
9. Error de ejecución: overflow comprobado, división por cero u otra condición definida como fallo.

Cada diagnóstico debe incluir código estable, mensaje claro, ubicación y, cuando sea posible, sugerencia. El texto del diagnóstico puede localizarse; el código de error y el significado no cambian entre idiomas.

No se permite que un backend convierta un error definido en comportamiento arbitrario. Cualquier operación deliberadamente insegura requerirá una propuesta separada, límites explícitos y revisión de seguridad; todavía no se define una palabra `unsafe`.

## 15. Interoperabilidad y backends

El frontend produce una representación semántica independiente del destino. Los backends pueden generar código nativo, C de interoperabilidad, bytecode, Verilog u otros formatos aprobados.

Reglas:
- La misma expresión válida conserva su significado en todos los destinos compatibles.
- Si un target no soporta una característica, el compilador emite error explícito o requiere una alternativa declarada.
- No se degradan silenciosamente anchuras, precisión, concurrencia ni garantías de memoria.
- Las conversiones ABI se documentan por plataforma.
- El uso de una herramienta externa local no cambia la semántica del lenguaje.
- La disponibilidad de un backend no implica que todos los perfiles o bibliotecas estén implementados.

## 16. Matriz de estado real

Esta tabla separa diseño y código conocido a la fecha de esta revisión.

| Área | Diseño en este documento | Implementación conocida |
|---|---|---|
| UTF-8 estricto | Propuesto en detalle | Módulo source y decoder experimental separados |
| Identificadores Unicode | Reglas propuestas | Lexer experimental solo reconoce identificadores ASCII |
| Normalización NFC | Propuesta | No implementada |
| Tablas Unicode vendorizadas | Requisito propuesto | No implementadas |
| Números binarios/octales/hexadecimales | Gramática propuesta | Lexer experimental reconoce prefijos; sin semántica completa |
| Sufijos numéricos | Inventario propuesto | Lexer conserva sufijo; no valida tipos/rangos |
| Strings y chars | Reglas propuestas | Lexer experimental reconoce comillas; parser bootstrap no los soporta |
| Keywords bilingües | Inventario propuesto | Bootstrap solo implementa un subconjunto |
| Tipado estricto | Reglas propuestas | No hay type checker completo |
| Precedencia completa | Tabla propuesta | Bootstrap soporta solo subset aritmético/comparativo |
| Sangría significativa | Reglas propuestas | Bootstrap no valida scopes por sangría |
| Hardware MCU | Contrato propuesto | No implementado |
| Circuitos/Verilog | Contrato propuesto | No implementado |
| Simulador de circuitos | Contrato propuesto | No implementado |
| CLI `dual` general | Objetivo | Bootstrap CLI actual se llama `dualc` |
| Integración del lexer nuevo | Objetivo | Lexer experimental independiente; no conectado al parser |

**Importante:** el lexer experimental y sus pruebas todavía requieren compilación y ejecución en el entorno del proyecto. No se declara que el build o los tests estén pasando.

## 17. Criterios de conformidad

Una implementación DUAL no puede declararse conforme con el lenguaje completo por reconocer unas cuantas palabras.

### Nivel L1 — Léxico
- UTF-8 válido/inválido y límites Unicode.
- Identificadores y normalización.
- Números en todas las bases admitidas.
- Cadenas, caracteres y escapes.
- Operadores, puntuación, comentarios y spans.
- Rechazo de símbolos desconocidos y controles prohibidos.

### Nivel L2 — Semántica del núcleo
- Equivalencia español/inglés.
- Alcance y nombres.
- Tipos, conversiones y rangos.
- Precedencia y asociatividad.
- Control de flujo.
- Errores y comportamiento aritmético.
- Pruebas positivas y negativas para cada regla.

### Nivel L3 — Perfiles de destino
- Pruebas específicas por arquitectura/placa.
- Validación de ABI, memoria y periféricos.
- Simulación y/o ejecución en hardware real cuando aplique.
- Verificación de que las restricciones del target se diagnostican correctamente.

Cada release debe publicar qué niveles y perfiles superó. Una característica marcada como propuesta no es requisito de conformidad hasta ser ratificada.

## 18. Decisiones pendientes para cerrar DUAL 1.0

1. Tipo por defecto para literales enteros sin sufijo.
2. Significado final y mutabilidad de `sea/let`; relación con `:=`.
3. Semántica de `repetir/repeat`.
4. Semántica exacta de `o_si_falla/or_fail`.
5. Valores lógicos y palabras literales (`true/false`, `verdadero/falso`).
6. Tipo de retorno de comparaciones y operadores lógicos.
7. Reglas de overflow para cada tipo y perfil.
8. Regla de módulo para operandos negativos.
9. Semántica de desplazamiento derecho.
10. Formato y comportamiento de `imprimir/print`.
11. Parámetros, retorno y errores de tareas.
12. Modelo de errores/excepciones y propagación.
13. Sintaxis de bloques y tamaño oficial de sangría.
14. Tipos de texto, propiedad, mutabilidad y codificación en memoria.
15. Sintaxis formal de pines, circuitos, relojes y reinicio.
16. Modelo de concurrencia, interrupciones y sincronización.
17. Política de memoria dinámica por perfil.
18. ABI y modelo de interoperabilidad por target.

Estas decisiones deben resolverse explícitamente; no se deben cerrar por accidente mediante el comportamiento provisional del compilador.

## 19. Regla final

Todo carácter aceptado debe pertenecer a una categoría definida. Todo token debe tener una función léxica. Toda palabra reservada debe tener gramática y semántica. Todo operador debe tener aridad, precedencia, tipos válidos y reglas de error. Todo tipo debe tener rango, representación y conversiones definidas. Toda característica específica de hardware debe declarar el destino y sus límites.

Si una regla no está escrita, está pendiente: el compilador debe rechazarla o marcarla como experimental, nunca inventar una interpretación silenciosa.

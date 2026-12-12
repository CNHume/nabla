#!/usr/bin/env python3
"""Import es_ES (Spanish) translations into the l10n store.

Surgical by design: it touches only the reference messages that are stale,
stale-literal, or missing (per status.py), and only where the ES table below
supplies a translation (literal messages always copy).  Messages that are
already current are left untouched, and a stale/missing message with no
translation is left flagged rather than masked with an English fallback.
"""

from __future__ import annotations

import json

from common import REFERENCE_LOCALE, STORE, fmt_path, path_key, utcnow, write_store
from status import classify

# en_US message -> es_ES message.  Keys are the exact reference strings (with
# B<>/I<>/E<> markup preserved); literal messages are not listed (they copy).
ES: dict[str, str] = {
    # .TH fields
    "December 2026": "Diciembre de 2026",
    "User Commands": "Órdenes de usuario",
    # section headings
    "NAME": "NOMBRE",
    "SYNOPSIS": "SINOPSIS",
    "DESCRIPTION": "DESCRIPCIÓN",
    "VARIANTS": "VARIANTES",
    "OPTIONS": "OPCIONES",
    "ALGORITHM": "ALGORITMO",
    "EXIT STATUS": "ESTADO DE SALIDA",
    "ENVIRONMENT": "ENTORNO",
    "NOTES": "NOTAS",
    "EXAMPLES": "EJEMPLOS",
    "SEE ALSO": "VÉASE TAMBIÉN",
    # name
    "nabla - find the Longest Common Subsequence of two files":
        "nabla: halla la subsecuencia común más larga de dos archivos",
    # synopsis
    "B<nabla> [I<options>] [--] I<file1 file2>":
        "B<nabla> [I<opciones>] [--] I<archivo1 archivo2>",
    # description
    "B<nabla> computes the Longest Common Subsequence (LCS) of I<file1> and I<file2>.  By default, it prints their differences as a sequence of edits.  Given the B<-C> option it prints the sequence of common (matching) records.  Only the length, i.e., the number of matching pairs contained in the LCS, is printed if the B<-l> option is specified.":
        "B<nabla> calcula la subsecuencia común más larga (LCS) de I<archivo1> e I<archivo2>.  De forma predeterminada, imprime sus diferencias como una secuencia de ediciones.  Con la opción B<-C>, imprime la secuencia de registros comunes (coincidentes).  Con la opción B<-l>, solo se imprime la longitud, es decir, el número de pares coincidentes contenidos en la LCS.",
    "In the default, sequential output format, differences are preceded by header lines, as follows:":
        "En el formato de salida secuencial predeterminado, las diferencias van precedidas de líneas de cabecera, como sigue:",
    "B<E<lt>E<lt>E<lt>E<lt>E<lt>> n I<file1> [I<begin>:I<end>] B<E<lt>E<lt>E<lt>E<lt>E<lt>>\n        (records present only in I<file1>)\nB<E<gt>E<gt>E<gt>E<gt>E<gt>> n I<file2> [I<begin>:I<end>] B<E<gt>E<gt>E<gt>E<gt>E<gt>>\n        (records present only in I<file2>)\n":
        "B<E<lt>E<lt>E<lt>E<lt>E<lt>> n I<archivo1> [I<inicio>:I<fin>] B<E<lt>E<lt>E<lt>E<lt>E<lt>>\n        (registros presentes solo en I<archivo1>)\nB<E<gt>E<gt>E<gt>E<gt>E<gt>> n I<archivo2> [I<inicio>:I<fin>] B<E<gt>E<gt>E<gt>E<gt>E<gt>>\n        (registros presentes solo en I<archivo2>)\n",
    "where I<n> is the one-based difference number and I<[begin:end]> the semi-open range of records involved.  If the B<-v> option is specified, additional performance metrics are reported, such as:":
        "donde I<n> es el número de diferencia en base uno e I<[inicio:fin]> el intervalo semiabierto de registros implicados.  Si se especifica la opción B<-v>, se muestran métricas de rendimiento adicionales, como:",
    "I<RickSpace: 28 operations in 9 \\[u00B5]s @3.111 MHz>\n":
        "I<RickSpace: 28 operaciones en 9 \\[u00B5]s @3,111 MHz>\n",
    "The two input files are read, and compared in one of three processing modes:":
        "Los dos archivos de entrada se leen y se comparan en uno de tres modos de procesamiento:",
    "(the default) input files are processed as a sequence of records;":
        "(predeterminado) los archivos de entrada se procesan como una secuencia de registros;",
    "(B<-T>)  the whole file is processed as a sequence of Unicode code points;":
        "(B<-T>)  todo el archivo se procesa como una secuencia de puntos de código Unicode;",
    "(B<-w>)  Each whitespace-delimited word is processed as a single record.":
        "(B<-w>)  Cada palabra delimitada por espacios en blanco se procesa como un registro único.",
    "The B<-A> option selects automatic dispatch, or one of four LCS algorithms, as follows:":
        "La opción B<-A> selecciona el despacho automático o uno de los cuatro algoritmos LCS, como sigue:",
    "Automatic, the default: A heuristic that selects the most efficient comparison algorithm based on the edit distance, match count, and alphabet size for the two inputs.":
        "Automático, el predeterminado: heurística que selecciona el algoritmo de comparación más eficiente según la distancia de edición, el número de coincidencias y el tamaño del alfabeto de las dos entradas.",
    "Myers (1986): The O(ND) minimum edit-distance algorithm (where N is the sum of the two input lengths, and I<D> is the edit distance); Fastest for near-identical inputs.":
        "Myers (1986): el algoritmo de distancia de edición mínima O(ND) (donde N es la suma de las longitudes de las dos entradas e I<D> es la distancia de edición); el más rápido para entradas casi idénticas.",
    "Hunt-Szymanski (1977): Update of candidate LCS thresholds over match lists in O((r+n) log n) time, where r is the number of matches.":
        "Hunt-Szymanski (1977): actualización de umbrales LCS candidatos sobre listas de coincidencias en tiempo O((r+n) log n), donde r es el número de coincidencias.",
    "RickSpace (Rick 2000): Forward/Backward contours plus Hirschberg recursion within O(ns) space.":
        "RickSpace (Rick 2000): contornos directo e inverso más recursión de Hirschberg en espacio O(ns).",
    "RickTime (Rick 1995): A forward-only pass that finds the dominant matches of successive contours, in O(ns + d) space.":
        "RickTime (Rick 1995): pasada solo hacia delante que halla las coincidencias dominantes de contornos sucesivos, en espacio O(ns + d).",
    "Automatic dispatch selects Myers when the edit distance is small, Hunt-Szymanski when the matches are sparse, RickTime when its match recording will fit in available memory, and RickSpace otherwise.":
        "El despacho automático elige Myers cuando la distancia de edición es pequeña, Hunt-Szymanski cuando las coincidencias son dispersas, RickTime cuando su registro de coincidencias cabe en la memoria disponible y RickSpace en caso contrario.",
    # variants
    "The default 32-bit position variant handles inputs up to 4GB in length, including the \\[ti]3.1 billion base-pairs in the human genome, storing each position in 4 bytes to maximize cache locality.":
        "La variante de posiciones de 32 bits predeterminada admite entradas de hasta 4 GB de longitud, incluidos los \\[ti]3,1 mil millones de pares de bases del genoma humano, almacenando cada posición en 4 bytes para maximizar la localidad de caché.",
    "A 64-bit position variant to be used when the length of one or both inputs exceeds nabla's 32-bit (4GB) limit.":
        "Una variante de posiciones de 64 bits para usar cuando la longitud de una o ambas entradas supera el límite de 32 bits (4 GB) de nabla.",
    "Both variants accept the same options and produce identical results for inputs that fit the 32-bit range.  Building from source, the default B<make -C cli> produces B<nabla>, and B<make -C cli LENGTH_SIZE=64 BUILD_DIR=build64> produces B<nabla64>.":
        "Ambas variantes aceptan las mismas opciones y producen resultados idénticos para entradas que caben en el rango de 32 bits.  Al compilar desde el código fuente, el B<make -C cli> predeterminado produce B<nabla>, y B<make -C cli LENGTH_SIZE=64 BUILD_DIR=build64> produce B<nabla64>.",
    # options
    "Set the context before and after each difference to I<affix> lines, shorthand for specifying both B<-p> and B<-s> with the same value.  With B<-u>, this reproduces the B<-U> option of B<diff>(1).":
        "Establece el contexto antes y después de cada diferencia en I<afijo> líneas; es una abreviatura para especificar tanto B<-p> como B<-s> con el mismo valor.  Con B<-u>, reproduce la opción B<-U> de B<diff>(1).",
    "Specify the LCS algorithm: B<a> Automatic (the default), B<d> Myers (1986), B<m> Hunt-Szymanski (1977), B<s> RickSpace (2000), or B<t> RickTime (1995).  Either B<-Ad> or B<-A d> can be specified.":
        "Especifica el algoritmo LCS: B<a> Automático (el predeterminado), B<d> Myers (1986), B<m> Hunt-Szymanski (1977), B<s> RickSpace (2000) o B<t> RickTime (1995).  Se puede especificar B<-Ad> o B<-A d>.",
    "Ignore standard (C-locale) whitespace: space, tab, line feed, vertical tab, form feed, and carriage return: Condense whitespace runs to single spaces before the comparison.  Restore spans to their original positions for reporting afterwards.":
        "Ignora los espacios en blanco estándar (localización C): espacio, tabulador, avance de línea, tabulador vertical, avance de página y retorno de carro: condensa las secuencias de espacios en blanco a espacios únicos antes de la comparación.  Restaura los intervalos a sus posiciones originales para el informe posterior.",
    "Ignore the 25 Unicode White_Space code points.  Condense runs to single spaces as with B<-b>, which this option implies.  Requires text mode (-T, -F, or -Q).":
        "Ignora los 25 puntos de código White_Space de Unicode.  Condensa las secuencias a espacios únicos, igual que B<-b>, opción que esta implica.  Requiere el modo texto (-T, -F o -Q).",
    "Print the (the common, matching record) correspondence instead of differences.":
        "Imprime la correspondencia (el registro común coincidente) en lugar de las diferencias.",
    "Specify the input encoding, disabling byte-order-mark (BOM) detection for both inputs: no leading BOM is stripped.  The name is case-insensitive and may use hyphens or underscores.  Use this when a text file begins with BOM-like bytes that are real content, or for UTF-16/UTF-32 files without a BOM.  Supported encodings:":
        "Especifica la codificación de entrada, desactivando la detección de marca de orden de bytes (BOM) para ambas entradas: no se elimina ninguna BOM inicial.  El nombre no distingue mayúsculas de minúsculas y admite guiones o guiones bajos.  Úselo cuando un archivo de texto empiece con bytes similares a una BOM que sean contenido real, o para archivos UTF-16/UTF-32 sin BOM.  Codificaciones admitidas:",
    "Encoding    Byte order\nUTF-8       n/a\nUTF-16LE    little-endian\nUTF-16BE    big-endian\nUTF-32LE    little-endian\nUTF-32BE    big-endian\n":
        "Codificación    Orden de bytes\nUTF-8       n/a\nUTF-16LE    little-endian\nUTF-16BE    big-endian\nUTF-32LE    little-endian\nUTF-32BE    big-endian\n",
    "Interpret the input files as FASTA, parsing FASTA headers if present.  Implies B<-T>.  Only one FASTA record of each file is used (either the first, or the record selected by the I<record_id> specified via B<-q> for the query file, or via B<-r> for the reference file).  Any other FASTA records will be ignored.  When no I<record_id> is given for a file, each ignored record of that file is reported with a warning.":
        "Interpreta los archivos de entrada como FASTA, analizando las cabeceras FASTA si están presentes.  Implica B<-T>.  Solo se usa un registro FASTA de cada archivo (el primero o el seleccionado por el I<record_id> especificado con B<-q> para el archivo de consulta o con B<-r> para el archivo de referencia).  Los demás registros FASTA se ignoran.  Cuando no se indica un I<record_id> para un archivo, cada registro ignorado de ese archivo se notifica con una advertencia.",
    "Emit the (gapped) CIGAR alignment string; file1 is the I<reference> and file2 is the I<query.> Incompatible with B<-C>, B<-u>, or B<-y>.":
        "Emite la cadena de alineamiento CIGAR (con huecos); archivo1 es la I<referencia> y archivo2 la I<consulta.> Incompatible con B<-C>, B<-u> o B<-y>.",
    "Print the usage synopsis; then exit.":
        "Imprime la sinopsis de uso y luego termina.",
    "Print information describing the host environment: hostname, locale, processor type, and memory; then exit.":
        "Imprime información que describe el entorno del equipo: nombre de host, localización, tipo de procesador y memoria; luego termina.",
    "Ignore case when comparing elements of the input sequences.":
        "Ignora las mayúsculas y minúsculas al comparar los elementos de las secuencias de entrada.",
    "Coalesce nearby differences that lie within I<join> elements of each other.":
        "Fusiona diferencias cercanas que disten entre sí I<unión> elementos.",
    "Report only the LCS length.  Skip reconstruction and formatting of the differences.":
        "Informa solo de la longitud de la LCS.  Omite la reconstrucción y el formateo de las diferencias.",
    "Print I<prefix> lines of context before each difference.  See B<-a> to set both prefix and suffix at once.":
        "Imprime I<prefijo> líneas de contexto antes de cada diferencia.  Véase B<-a> para fijar a la vez prefijo y sufijo.",
    "Draw a bar to standard error to monitor progress while the LCS is being computed.  The progress bar is shown only when standard error is a terminal.":
        "Dibuja una barra en la salida de error estándar para supervisar el progreso mientras se calcula la LCS.  La barra de progreso solo se muestra cuando la salida de error estándar es un terminal.",
    "Select a specific FASTA record of I<file2> to be used as the I<query>; implies B<-F>.  A I<record_id> names a FASTA record, as detailed below.  If the B<-q> option is not specified, the first record of file2 will be used by default.":
        "Selecciona un registro FASTA concreto de I<archivo2> para usarlo como I<consulta>; implica B<-F>.  Un I<record_id> nombra un registro FASTA, como se detalla más abajo.  Si no se especifica la opción B<-q>, se usa por defecto el primer registro de archivo2.",
    "Treats the I<file1> and I<file2> command line arguments as literal strings rather than as filenames; implies B<-T>.  Incompatible with B<-F>, B<-q>, and B<-r>.":
        "Trata los argumentos I<archivo1> e I<archivo2> de la línea de órdenes como cadenas literales en lugar de nombres de archivo; implica B<-T>.  Incompatible con B<-F>, B<-q> y B<-r>.",
    "Select a specific FASTA record of I<file1> to be used as the I<reference>; implies B<-F>.  A I<record_id> names a FASTA record, as detailed below.  If the B<-r> option is not specified, the first record of file1 will be used by default.":
        "Selecciona un registro FASTA concreto de I<archivo1> para usarlo como I<referencia>; implica B<-F>.  Un I<record_id> nombra un registro FASTA, como se detalla más abajo.  Si no se especifica la opción B<-r>, se usa por defecto el primer registro de archivo1.",
    "A FASTA I<record_id> identifies a record in one of two ways: If it is a numeric string, it is interpreted as a 1-based record index.  Otherwise it will be interpreted as a record name.":
        "Un I<record_id> FASTA identifica un registro de una de dos maneras: si es una cadena numérica, se interpreta como un índice de registro en base uno.  En caso contrario, se interpreta como un nombre de registro.",
    "Record names may be preceded by an equal sign B<(=)> to indicate that the subsequent string is to be interpreted as a record name, even if it may appear to be a numeric string.  So a record whose name is all digits is written B<-q> =42 or B<-r> =42B<,> distinct from the 42nd record, B<-q> 42 or B<-r> 42B<.>":
        "Los nombres de registro pueden ir precedidos de un signo igual B<(=)> para indicar que la cadena siguiente debe interpretarse como nombre de registro, aunque parezca una cadena numérica.  Así, un registro cuyo nombre son solo dígitos se escribe B<-q> =42 o B<-r> =42B<,> a diferencia del registro número 42, B<-q> 42 o B<-r> 42B<.>",
    "A valid record name must be an exact, case-sensitive match on the identifier, the first whitespace-delimited token of the 'E<gt>' definition line (defline).  A I<record_id> that matches no record is an error.  Under B<-v>, the filename, name, and description of those records actually processed are listed to standard error.":
        "Un nombre de registro válido debe coincidir de forma exacta y con distinción de mayúsculas y minúsculas con el identificador, el primer token delimitado por espacios en blanco de la línea de definición (defline) 'E<gt>'.  Un I<record_id> que no coincida con ningún registro es un error.  Con B<-v>, el nombre de archivo, el nombre y la descripción de los registros efectivamente procesados se listan en la salida de error estándar.",
    "Print I<suffix> lines of context after each difference.  See B<-a> to set both prefix and suffix at once.":
        "Imprime I<sufijo> líneas de contexto después de cada diferencia.  Véase B<-a> para fijar a la vez prefijo y sufijo.",
    "Set the (default 8) tab size used to expand tab characters in record mode output.":
        "Establece el tamaño de tabulación (8 por defecto) usado para expandir los caracteres de tabulación en la salida del modo registro.",
    "Compare the whole file in text mode, as a sequence of Unicode code points rather than line-by-line records.":
        "Compara todo el archivo en modo texto, como una secuencia de puntos de código Unicode en lugar de registros línea a línea.",
    "Emit a GNU unified diff patch of the two files (the Edit format) instead of the default differences view.  Context lines come from B<-p> (prefix) and B<-s> (suffix), defaulting to 3 for whichever is not given explicitly.  Differences within I<prefix>+I<suffix> records of each other are merged into a single hunk; B<-j> increases this distance by its I<join> value.  B<-u> is incompatible with B<-C>, B<-F>, B<-G>, B<-l>, B<-Q>, B<-T>, and B<-y>.  B<-u> does not support word mode.":
        "Emite un parche diff unificado de GNU de los dos archivos (el formato Edit) en lugar de la vista de diferencias predeterminada.  Las líneas de contexto provienen de B<-p> (prefijo) y B<-s> (sufijo), con 3 por defecto para el que no se indique explícitamente.  Las diferencias que disten entre sí I<prefijo>+I<sufijo> registros se fusionan en un solo bloque; B<-j> aumenta esta distancia en su valor I<unión>.  B<-u> es incompatible con B<-C>, B<-F>, B<-G>, B<-l>, B<-Q>, B<-T> y B<-y>.  B<-u> no admite el modo palabra.",
    "Enable verbose output: Print the LCS length, the start and finish wall-clock times, and a timing summary; by default, only the differences are shown.  With B<-F>, the name and description of processed FASTA records are reported.":
        "Activa la salida detallada: imprime la longitud de la LCS, las horas de inicio y fin de reloj y un resumen de tiempos; por defecto, solo se muestran las diferencias.  Con B<-F>, se informa del nombre y la descripción de los registros FASTA procesados.",
    "Print the version; then exit.":
        "Imprime la versión y luego termina.",
    "Split every line into whitespace-delimited words; and compare the entire sequence of words in record mode.":
        "Divide cada línea en palabras delimitadas por espacios en blanco y compara la secuencia completa de palabras en modo registro.",
    "Skip Affix Trimming.  By default, nabla strips affixes (both prefixes and suffixes) common to the inputs.  It then determines the LCS on whatever remains in between.  Common affixes are then restored to reconstruct the result.  The B<-X> option can be used to determine the performance benefit of Affix Trimming.":
        "Omite el recorte de afijos.  De forma predeterminada, nabla elimina los afijos (prefijos y sufijos) comunes a las entradas, determina la LCS sobre lo que queda en medio y luego restaura los afijos comunes para reconstruir el resultado.  La opción B<-X> sirve para determinar el beneficio de rendimiento del recorte de afijos.",
    "Emit side-by-side (parallel) output, in a manner similar to that of B<diff>(1).":
        "Emite salida en paralelo (lado a lado), de forma similar a la de B<diff>(1).",
    "Set the per-side content width used by the parallel B<-y> format (default 80, minimum 7).  Content is truncated to this width, so the total output line is 1 + 2 x width characters; implies B<-y>.":
        "Establece el ancho de contenido por lado usado por el formato paralelo B<-y> (80 por defecto, 7 como mínimo).  El contenido se trunca a este ancho, de modo que la línea de salida total es 1 + 2 x ancho caracteres; implica B<-y>.",
    "The B<-h>, B<-H>, and B<-V> switches are early-exit switches: They each print their report, then terminate without processing input files.":
        "Las opciones B<-h>, B<-H> y B<-V> son de salida temprana: cada una imprime su informe y termina sin procesar los archivos de entrada.",
    "A double hyphen B<--> can be used to end command line options.  Remaining arguments are assumed to be operands, so a file whose name begins with a hyphen can follow a double hyphen.":
        "Un doble guion B<--> sirve para terminar las opciones de la línea de órdenes.  Los argumentos restantes se consideran operandos, de modo que un archivo cuyo nombre empiece por un guion puede ir después de un doble guion.",
    # algorithm
    "The B<-A> option chooses among four algorithms, each fastest in its own regime.  Three independent properties of the input decide which regime applies:":
        "La opción B<-A> elige entre cuatro algoritmos, cada uno el más rápido en su propio régimen.  Tres propiedades independientes de la entrada deciden qué régimen se aplica:",
    "Edit distance":
        "Distancia de edición",
    "Match count":
        "Número de coincidencias",
    "Alphabet size":
        "Tamaño del alfabeto",
    "I<D>: insertions plus deletions of the minimal edit script.":
        "I<D>: inserciones más eliminaciones del guion de edición mínimo.",
    "I<r>: the number of matched position pairs; low for sparse matches, high for small alphabets.":
        "I<r>: el número de pares de posiciones coincidentes; bajo para coincidencias dispersas, alto para alfabetos pequeños.",
    "I<s>: number of distinct symbols, which sizes the Rick table builds.":
        "I<s>: número de símbolos distintos, que dimensiona las tablas que construye Rick.",
    "The algorithms and their regimes:":
        "Los algoritmos y sus regímenes:",
    "Myers (edit distance); Fastest on near-identical input (where I<D> is small).  The O(ND) minimal edit-distance algorithm (B<N> the sum of the two input lengths).  Its reconstruction history grows with the square of I<D>, so it is bounded by a memory-based budget.":
        "Myers (distancia de edición); el más rápido en entradas casi idénticas (donde I<D> es pequeña).  El algoritmo de distancia de edición mínima O(ND) (B<N> la suma de las longitudes de las dos entradas).  Su historial de reconstrucción crece con el cuadrado de I<D>, por lo que está limitado por un presupuesto basado en memoria.",
    "Hunt-Szymanski (matches); Fastest when the matches are sparse (low I<r>, large alphabet), the regime its threshold array is built for.":
        "Hunt-Szymanski (coincidencias); el más rápido cuando las coincidencias son dispersas (I<r> bajo, alfabeto grande), el régimen para el que está pensada su matriz de umbrales.",
    "RickSpace (space): the linear-memory fallback; O(ns) space via Hirschberg recursion, so it never exhausts memory and completes when no other algorithm does.":
        "RickSpace (espacio): el respaldo de memoria lineal; espacio O(ns) mediante la recursión de Hirschberg, de modo que nunca agota la memoria y termina cuando ningún otro algoritmo lo hace.",
    "RickTime (time); Fastest when the matches are dense (high I<r>), as long as its dominant-match recording fits in memory.":
        "RickTime (tiempo); el más rápido cuando las coincidencias son densas (I<r> alto), siempre que su registro de coincidencias dominantes quepa en memoria.",
    "Automatic dispatch ( B<-Aa>, the default) estimates I<D> and I<r> from the symbol counts and selects in order:":
        "El despacho automático ( B<-Aa>, el predeterminado) estima I<D> e I<r> a partir de los recuentos de símbolos y selecciona en orden:",
    "Myers when the edit distance lower bound is at most 2000;":
        "Myers cuando la cota inferior de la distancia de edición es como máximo 2000;",
    "Hunt-Szymanski when the match count is at most 100 times the shorter input length, i.e., when the matches are sparse;":
        "Hunt-Szymanski cuando el número de coincidencias es como máximo 100 veces la longitud de la entrada más corta, es decir, cuando las coincidencias son dispersas;",
    "RickTime when only the LCS length is wanted (-l);":
        "RickTime cuando solo se desea la longitud de la LCS (-l);",
    "RickSpace otherwise, for reconstruction.":
        "RickSpace en caso contrario, para la reconstrucción.",
    "B<-v> reports which algorithm is selected by automatic dispatch, and explains the reason for this selection.":
        "B<-v> informa de qué algoritmo selecciona el despacho automático y explica el motivo de esa selección.",
    "Note: Every algorithm is preceded by an Affix Trimming pass that strips common prefixes and suffixes.  The benefit scales in proportion to the length of the affix for every algorithm.  Trimming shrinks the input length for Myers, the match count for Hunt-Szymanski, and occurrence table sizes for the Rick engines.  The B<-X> option bypasses Affix Trimming.":
        "Nota: todo algoritmo va precedido de una pasada de recorte de afijos que elimina los prefijos y sufijos comunes.  El beneficio crece en proporción a la longitud del afijo en todos los algoritmos.  El recorte reduce la longitud de entrada para Myers, el número de coincidencias para Hunt-Szymanski y el tamaño de las tablas de ocurrencias para los motores de Rick.  La opción B<-X> omite el recorte de afijos.",
    # exit status
    "Success (including B<-h>, B<-V>, and B<-H>).":
        "Éxito (incluidos B<-h>, B<-V> y B<-H>).",
    "Error: a command-line parse failure, a missing file, or an algorithm failure.":
        "Error: fallo al analizar la línea de órdenes, archivo no encontrado o fallo del algoritmo.",
    # environment
    "The locale (in particular B<LANG>, B<LC_ALL>, and B<LC_NUMERIC>)  controls the thousands separator used in the reported counts and the locale name shown by B<-H>.  On a system whose locale defines digit grouping, counts are printed with comma separators (for example B<LCS Length = 4,591,960>); otherwise they are printed ungrouped.":
        "La localización (en particular B<LANG>, B<LC_ALL> y B<LC_NUMERIC>) controla el separador de millares usado en los recuentos mostrados y el nombre de localización que muestra B<-H>.  En un sistema cuya localización define la agrupación de dígitos, los recuentos se imprimen con separadores de coma (por ejemplo B<LCS Length = 4.591.960>); en caso contrario, se imprimen sin agrupar.",
    # notes
    "Input encoding is detected from a byte-order mark (BOM); UTF-8, UTF-16, and UTF-32 inputs are decoded to Unicode code points.  The B<-E> option overrides this detection, declaring the encoding explicitly.":
        "La codificación de entrada se detecta a partir de una marca de orden de bytes (BOM); las entradas UTF-8, UTF-16 y UTF-32 se decodifican a puntos de código Unicode.  La opción B<-E> anula esta detección, declarando la codificación explícitamente.",
    # examples
    "Compare two files, showing their differences in the default, line-by-line (sequential) format:":
        "Compara dos archivos, mostrando sus diferencias en el formato predeterminado, línea a línea (secuencial):",
    "nabla old.txt new.txt\n":
        "nabla old.txt new.txt\n",
    "Compare two files, ignoring case, showing their differences in the side-by-side (parallel) format with 40-character sides and a 2-space tab size:":
        "Compara dos archivos, ignorando mayúsculas y minúsculas, mostrando sus diferencias en el formato en paralelo (lado a lado) con lados de 40 caracteres y tamaño de tabulación de 2 espacios:",
    "nabla -i -y -Y 40 -t 2 old.txt new.txt\n":
        "nabla -i -y -Y 40 -t 2 old.txt new.txt\n",
    "Compare as text (code points), showing only the length:":
        "Compara como texto (puntos de código), mostrando solo la longitud:",
    "nabla -l -T a.fa b.fa\n":
        "nabla -l -T a.fa b.fa\n",
    "Compare two FASTA .seq files:":
        "Compara dos archivos FASTA .seq:",
    "nabla -F -G ecoli_mg1655_400K.seq ecoli_mg1655.seq\n":
        "nabla -F -G ecoli_mg1655_400K.seq ecoli_mg1655.seq\n",
    "Compare one record from the variants .fna archive: the \"100\" reference vs a FASTA .seq query,":
        "Compara un registro del archivo .fna de variantes: la referencia \"100\" frente a una consulta FASTA .seq,",
    "writing the CIGAR alignment to a file:":
        "escribiendo el alineamiento CIGAR a un archivo:",
    "nabla -G -r =100 ecoli_mg1655_variants.fna ecoli_mg1655.seq E<gt> output.txt\n":
        "nabla -G -r =100 ecoli_mg1655_variants.fna ecoli_mg1655.seq E<gt> output.txt\n",
    "Compare two records of the variants .fna archive: the \"100\" reference vs the \"10000\" query,":
        "Compara dos registros del archivo .fna de variantes: la referencia \"100\" frente a la consulta \"10000\",",
    "reporting progress and timing, writing the CIGAR alignment to a file:":
        "informando del progreso y los tiempos y escribiendo el alineamiento CIGAR a un archivo:",
    "nabla -G -P -q =10000 -r =100 -v ecoli_mg1655_variants.fna ecoli_mg1655_variants.fna E<gt> output.txt\n":
        "nabla -G -P -q =10000 -r =100 -v ecoli_mg1655_variants.fna ecoli_mg1655_variants.fna E<gt> output.txt\n",
    "With -v, nabla reports the FASTA records read, the number of affix characters trimmed, the algorithm chosen by automatic dispatch and the reason why, the LCS length, and a timing summary.":
        "Con -v, nabla informa de los registros FASTA leídos, el número de caracteres de afijo recortados, el algoritmo elegido por el despacho automático y el motivo, la longitud de la LCS y un resumen de tiempos.",
    "Compare two single-word literals (rather than files):":
        "Compara dos literales de una sola palabra (en lugar de archivos):",
    "nabla -Q interrogated kindergarten\n":
        "nabla -Q interrogated kindergarten\n",
    "Compare two literal strings:":
        "Compara dos cadenas literales:",
    "nabla -Q \"the quick sly fox jumped\" \"over the lazy brown dog\"\n":
        "nabla -Q \"the quick sly fox jumped\" \"over the lazy brown dog\"\n",
    # see also
    "B<diff>(1), B<cmp>(1)":
        "B<diff>(1), B<cmp>(1)",
    "The LCS algorithms and their performance bounds are described in I<LCS Algorithms.md> and I<LCS Performance.md> in the project documentation.":
        "Los algoritmos LCS y sus cotas de rendimiento se describen en I<LCS Algorithms.md> e I<LCS Performance.md> en la documentación del proyecto.",
    "The authoritative list of the 25 Unicode White_Space code points ignored by B<-B> is the White_Space property of the Unicode Character Database: E<.UR https://www.unicode.org/Public/UCD/latest/ucd/PropList.txt> E<.UE>":
        "La lista autorizada de los 25 puntos de código White_Space de Unicode que ignora B<-B> es la propiedad White_Space de la base de datos de caracteres Unicode: E<.UR https://www.unicode.org/Public/UCD/latest/ucd/PropList.txt> E<.UE>",
}


def main() -> None:
    doc = json.load(open(STORE, encoding="utf-8"))
    now = utcnow()
    records = doc["messages"]
    en = {path_key(r["id"]["path"]): r
          for r in records if r["locale"] == REFERENCE_LOCALE}

    refreshed: list[dict] = []
    still: list[tuple] = []           # (kind, ref) needing a translation we lack
    n_ok = n_orphan = 0
    for kind, rec in classify(en, records, "es_ES"):
        if kind == "ok":
            n_ok += 1
            continue
        if kind == "orphan":
            n_orphan += 1
            continue
        # stale, stale-literal, or missing
        msg = rec["message"] if rec["isLiteral"] else ES.get(rec["message"])
        if msg is None:
            still.append((kind, rec))
            continue
        refreshed.append(dict(rec, locale="es_ES", message=msg,
                              updated=now, updatedBy="agent"))

    refreshed_keys = {path_key(r["id"]["path"]) for r in refreshed}
    kept = [r for r in records
            if r["locale"] == "es_ES" and path_key(r["id"]["path"]) not in refreshed_keys]
    doc["messages"] = [r for r in records if r["locale"] != "es_ES"] + kept + refreshed
    doc["locales"] = sorted(set(doc["locales"] + ["es_ES"]))
    write_store(doc)

    print(f"es_ES: refreshed {len(refreshed)}, {n_ok} already current, "
          f"{n_orphan} orphan(s) left, {len(still)} still need a translation")
    for kind, ref in sorted(still, key=lambda kv: fmt_path(kv[1]["id"]["path"])):
        print(f"  {kind:<13} {fmt_path(ref['id']['path'])}: {ref['message'][:60]!r}")


if __name__ == "__main__":
    main()

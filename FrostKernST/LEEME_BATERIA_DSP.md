# FrostKern — batería PA6 y filtro DSP de temperatura

Este paquete integra los cambios sobre `FrostKernST(2).zip` y actualiza el receptor Arduino de la XIAO ESP32-C5. Es código fuente para compilar y programar; no contiene binarios nuevos ni acredita una prueba física de las PCB.

## 1. Qué se implementó

- Lectura de la batería en **PA6 / ADC4_IN3**, segundo rango de la secuencia ADC existente.
- Conversión del divisor **2 MΩ arriba / 1 MΩ abajo** a milivoltios del paquete, antes del regulador.
- Estimación de porcentaje para **cuatro pilas AA alcalinas en serie por Slave**, confirmadas por la usuaria. Las seis piezas de la caja comercial no son la cantidad instalada.
- Reporte de voltaje y porcentaje desde cada Slave por Zigbee, almacenamiento independiente en el Master y nueva trama UART hacia la ESP32.
- Decodificación e impresión `[BATTERY]` en el sketch Arduino, con estados válido, antiguo y sin reporte.
- Filtro IIR de primer orden, coeficiente **0.25**, en la temperatura NTC del YF-B7. Cada Slave conserva su propio acumulador `float` en RAM.
- Log con temperatura medida y filtrada en una sola línea, más un extractor a CSV para graficarlas.
- Alineación del destino de control AUTO con el Slave 1 actual `0x0080E1FFFE32FD70`, que sustituyó a la placa `…FC18`.

La temperatura Zigbee conserva su atributo y sus unidades. El caudal conserva su trama. La versión del protocolo UART sigue siendo 1; se añadió un tipo de mensaje, sin cambiar el contenido de los tipos existentes. El contrato de estructuras internas pasa a versión 3 por el nuevo timestamp de batería.

## 2. Contenido e instalación

| Ruta | Contenido |
| --- | --- |
| `FrostKernST/` | Proyecto STM32 actualizado, con las configuraciones existentes Master y Slave |
| `ESP32/FrostKern_UART_Receiver/` | Sketch Arduino y copias del codec UART actualizado |
| `ESP32/tests/` | Prueba del sketch real con servicios Arduino simulados |
| `CAMBIOS_BATERIA_DSP.patch` | Diferencias de código respecto de los dos archivos ZIP de origen |
| `ARCHIVOS_CAMBIADOS.md` | Lista exacta de archivos nuevos o modificados |
| `VALIDACION_HOST.txt` | Salida de la última ejecución de las pruebas en PC |

1. Conserva tu proyecto original. Descomprime el paquete en otra carpeta, fuera del proyecto que ya tienes abierto.
2. En STM32CubeIDE importa `FrostKernST` como proyecto existente; si ya está importado un proyecto del mismo nombre, usa otro workspace para revisar esta copia. También puedes copiar únicamente los archivos STM32 enumerados en `ARCHIVOS_CAMBIADOS.md` sobre una copia de tu proyecto actual, respetando las rutas.
3. Utiliza las dependencias ST y FreeRTOS que ya requiere el proyecto. El ZIP original usa recursos enlazados a una instalación externa; este paquete no agrega esos SDK ni cambia sus rutas locales.
4. Ejecuta Clean/Build con la configuración **Master** y programa la placa Master. Ejecuta Clean/Build con **Slave** y programa **ambas placas Slave** con ese mismo firmware.
5. En Arduino IDE abre `ESP32/FrostKern_UART_Receiver/FrostKern_UART_Receiver.ino`. Selecciona **XIAO_ESP32C5**, activa **USB CDC On Boot** y programa la ESP32. Conserva juntos `.ino`, `.c` y `.h` de esa carpeta.
6. La configuración de ejemplo deja Wi-Fi apagado. Si ya utilizas `wifi_config.h`, conserva tu archivo privado en la carpeta del sketch. No contiene credenciales nuevas ni una integración de batería con Firebase: el dato llega y se decodifica localmente en la ESP32.

Es necesario actualizar Master, los dos Slaves y ESP32 para tener el recorrido completo. Un receptor antiguo puede mostrar `tipo=0x15 (sin decodificar)`; un Slave antiguo no publica el nuevo cluster.

No hace falta regenerar el `.ioc`: PA6 ya estaba configurado y su conversión se descartaba. Los archivos `.ioc`, `main.c`, linker y configuración de persistencia se conservan. No se incluyen las carpetas de salida antiguas `Master/`, `Slave/`, `Debug/` ni `Release/`, para evitar confundir binarios anteriores con este código.

El código Zigbee activo está en **`STM32_WPAN/App` de la raíz**. La copia `System/STM32_WPAN` sigue excluida en `.cproject`; no copies los cambios a esa carpeta duplicada. Las nuevas fuentes de la raíz quedan dentro de los directorios fuente existentes.

## 3. Conexiones relevantes

| Función | Conexión |
| --- | --- |
| Batería de cada Slave | 4 AA alcalinas en serie; 6 V nominales |
| Divisor | Positivo del paquete → 2 MΩ → PA6 → 1 MΩ → GND |
| Punto medido | Antes del regulador; no la salida regulada de 3.3 V |
| NTC del YF-B7 | PA5 / ADC4_IN4, rango 1 |
| Batería | PA6 / ADC4_IN3, rango 2 |
| UART Master → ESP32 | PA12/TX → D7/GPIO12/RX |
| UART ESP32 → Master, comandos existentes | D6/GPIO11/TX → PA11/RX |
| Referencia UART | GND compartido |
| Formato UART | 115200 baudios, 8N1 |

Con 6.4 V de paquete, PA6 debe tener aproximadamente **2.133 V**. Con 6.0 V debe tener **2.000 V**. Con 3.6 V debe tener **1.200 V**. Estas relaciones sirven para comprobar el divisor con un multímetro.

## 4. ADC y cálculo de batería

Archivo de configuración y funciones: `FrostKernST/Core/Inc/app_battery.h`.

```c
#define APP_BATTERY_ADC_VREF_MV 3300U
#define APP_BATTERY_SERIES_CELLS 4U
#define APP_BATTERY_CELL_EMPTY_MV 900U
#define APP_BATTERY_CELL_FULL_MV 1600U
```

El ADC usa 12 bits y referencia VDDA. El valor 3300 mV es una referencia configurable asumida para la alimentación analógica regulada: **no se mide automáticamente VDDA con VREFINT** en este cambio. Si la alimentación real difiere, calibra esta constante con la medición de VDDA de la placa.

La conversión es:

```text
V_PA6_mV = raw × VDDA_mV / 4095
V_bateria_mV = raw × VDDA_mV × (2 MΩ + 1 MΩ) / (4095 × 1 MΩ)
             = raw × VDDA_mV × 3 / 4095
```

Se calcula con enteros de 64 bits y redondeo final. Con VDDA=3300 mV, un raw de 2730 corresponde a 6600 mV del paquete. El ADC saturado, `raw >= 4095`, se marca no válido: ya no permite saber cuánto supera el paquete el rango de medición. Un raw de cero se informa como 0 mV; por sí solo no distingue una batería agotada de un fallo de cableado.

### Porcentaje estimado

Para las cuatro pilas confirmadas:

- 0 %: **4 × 0.9 V = 3.6 V**.
- 100 %: **4 × 1.6 V = 6.4 V**.
- Entre ambos: interpolación lineal con redondeo al entero más próximo.
- Por debajo o por encima: se limita a 0 % o 100 %.

```text
porcentaje_estimado = limitar(redondear((V_bateria_mV - 3600) × 100 / 2800), 0, 100)
```

| Voltaje del paquete | Estimación |
| --- | --- |
| 3.6 V o menos | 0 % |
| 4.3 V | 25 % |
| 5.0 V | 50 % |
| 5.7 V | 75 % |
| 6.4 V o más | 100 % |

**Es una escala de voltaje configurable, no una curva calibrada de capacidad restante.** Las alcalinas cambian de voltaje con la carga, temperatura y reposo; su descarga no es lineal. Los extremos son una decisión de esta implementación basada en los valores por celda que proporcionó la usuaria. El 0 % no ordena apagar el sistema ni demuestra que el regulador siga funcionando hasta 3.6 V. La capacidad en mAh y la autonomía no se calculan.

`battery_percent=255` significa estimación desconocida; nunca se muestra como 255 %. La lectura de voltaje puede ser válida aunque no haya una estimación de porcentaje.

### Impedancia del divisor

La resistencia equivalente vista desde PA6 es **2 MΩ || 1 MΩ ≈ 667 kΩ**. Esto requiere validar la entrada analógica en la PCB: el ADC toma carga de la fuente y las fugas pueden producir error. La secuencia existente ya usa `ADC_SAMPLETIME_814CYCLES_5`, el tiempo de adquisición más largo configurado; mantenerlo no garantiza por sí solo precisión con ese divisor.

Compara `V_bateria_mV` y PA6 con un multímetro, con el sistema trabajando. Si hay error o inestabilidad, revisa el acondicionamiento de la entrada; un condensador de reserva en PA6 a GND, un buffer o un divisor de menor impedancia son opciones para evaluar en hardware. Por ejemplo, 100 nF con 667 kΩ tiene una constante de tiempo de unos 67 ms y necesita asentarse después de conectar la batería. Esta sugerencia no indica que se haya instalado un capacitor ni corrige fugas estáticas. La validación eléctrica sigue pendiente.

Referencia técnica: [datasheet STM32WBA55CG, características ADC4 y resistencia de la fuente](https://www.st.com/resource/en/datasheet/stm32wba55cg.pdf), tablas 83–85.

## 5. Muestreo y validez independiente

En `Core/Src/sensor_task.c`, la adquisición ahora guarda los dos rangos ADC:

1. Rango 1: NTC PA5.
2. Rango 2: batería PA6.

El modo AutoWait existente permite leer el primer resultado antes de que se sobrescriba. Cada rango tiene su propio indicador de éxito. Si falla la conversión de batería después de haber leído correctamente el NTC, esa temperatura sigue siendo utilizable. Un NTC abierto/cortocircuitado no elimina una lectura correcta de batería. Si falla la parada del ADC, se invalidan ambos resultados de esa adquisición.

La muestra publica `APP_SAMPLE_VALID_TEMP`, `APP_SAMPLE_VALID_FLOW` y `APP_SAMPLE_VALID_BATTERY` de manera independiente. Los campos de `AppSample` ya incluían `battery_mv` y `battery_percent`; ahora se completan y transportan. No se transmiten estructuras C crudas.

El periodo programado se conserva: espera habitual de **1000 ms**, estabilización de NTC de **20 ms** y tiempo de ejecución de la tarea. En la simulación determinista el intervalo entre muestras fue 1020 ms; en hardware depende también del planificador y las conversiones. La petición de muestra posterior al rejoin sigue utilizando una ventana nueva y completa de un segundo para el caudal.

## 6. DSP: filtro IIR sobre la temperatura YF-B7

Solo se filtra la temperatura NTC medida por los Slaves. El DS18B20 de aire conectado localmente al Master no pasa por este filtro.

Dentro de `SensorTask`, antes del bucle, se conservan:

```c
float filteredTemperature = 0.0f;
bool temperatureFilterInitialized = false;
```

Después de calcular y validar `centiC`:

```c
if (!temperatureFilterInitialized) {
    filteredTemperature = (float)centiC;
    temperatureFilterInitialized = true;
} else {
    filteredTemperature += 0.25f * ((float)centiC - filteredTemperature);
}
sample.temperature_centi_c = (int16_t)lroundf(filteredTemperature);
sample.valid |= APP_SAMPLE_VALID_TEMP;
```

- La primera lectura válida inicializa el filtro sin arrancar desde 0 °C.
- El acumulador conserva su parte fraccionaria. Solo la publicación se redondea.
- Una lectura inválida no actualiza ni reinicia el acumulador; esa muestra no tiene temperatura válida.
- La siguiente lectura válida continúa desde el último estado del filtro.
- Cada MCU tiene su propio estado de RAM aunque ambos Slaves usen el mismo binario.
- Al reiniciar la placa, el filtro vuelve a inicializarse con su primera temperatura válida. No se escribe este estado en Flash.

La ecuación es `y[n] = 0.75 y[n−1] + 0.25 x[n]`; por tanto `H(z) = 0.25 / (1 − 0.75 z⁻¹)`. Ante un escalón, incorpora el 25 % del cambio en la primera actualización y alcanza aproximadamente el 95 % después de 11 actualizaciones válidas. Si hay lecturas inválidas, la respuesta tarda más tiempo real porque no avanza durante ellas.

El atributo de temperatura sigue siendo cluster **0x0402**, atributo **0x0000**, tipo **0x29**, en centésimas de °C. El Master recibe la temperatura filtrada como antes recibía la medida. No se agregó otra variable Zigbee de temperatura cruda.

### Log para graficar

Ejemplo ilustrativo de una línea del Slave:

```text
NTC_DSP: t_ms=123456 raw=2844 measured_cC=2499 filtered_cC=2508
```

Los dos últimos valores equivalen a 24.99 °C y 25.08 °C. Guarda el log de cada Slave por separado en PuTTY y ejecuta:

```bash
python FrostKernST/tools/extract_ntc_dsp.py slave1.log slave1_dsp.csv
```

El CSV contiene timestamp, ADC, temperatura medida y filtrada, tanto en centésimas como en °C. Grafica `measured_c` y `filtered_c` contra `timestamp_ms / 1000` en Excel, MATLAB o Python. No mezcles timestamps de dos placas que arrancaron en momentos distintos.

## 7. Ruta Zigbee de batería

Se añade `STM32_WPAN/App/app_zigbee_battery.c`, usando los mismos servicios ZCL y la política de reintentos que el reporte de caudal existente.

| Campo | Valor |
| --- | --- |
| Endpoint | 17 |
| Cluster privado FrostKern | **0xFC11** |
| Atributo | **0x0000** |
| Tipo ZCL | **uint32 / 0x23** |
| Bits 0–15 | Voltaje de batería en mV |
| Bits 16–23 | Porcentaje estimado 0–100, o 255 desconocido |
| Bits 24–31 | Cero |
| Valor completo `0xFFFFFFFF` | Voltaje no disponible |

Es un cluster privado; **no** es el cluster estándar Power Configuration. Los dos datos se empacan juntos para que el Master no combine voltaje de una muestra con porcentaje de otra. El receptor rechaza porcentajes 101–254, bits reservados no nulos y voltaje reservado 65535 mV.

Los valores multibyte ZCL se decodifican little-endian. Se conserva la corrección de reportes multiatributo: la longitud puede incluir registros posteriores, por eso se exigen al menos cuatro bytes sin imponer una longitud exactamente igual a cuatro. El atributo de metadatos 0xFFFE no se procesa como batería.

El Master configura batería con mínimo **2 s**, máximo **10 s** y cambio mínimo de 1 unidad del valor empacado. El máximo produce reportes incluso si el voltaje no cambia, mientras red y binding funcionen. Un cambio de porcentaje también cambia el valor empacado. La espera y los reintentos de configuración son independientes de temperatura y caudal: primer intento programado a 20 s, hasta tres intentos con la política existente.

Las lecturas locales mayores a 5 s o inválidas se publican como desconocidas. Tras un join/rejoin se invalidan los tres atributos mientras se solicita una muestra nueva; cada flujo termina su refresco independientemente cuando tiene un binding. La recuperación del Master también considera batería ausente o sin reportes recientes. La configuración se solicita mediante `ZbZclAttrReportConfigReq`, siguiendo el mecanismo existente de la pila ST. No se borra NVM para añadir este reporte.

El callback solo encola `APP_ZB_COMMAND_BATTERY_RECEIVED`; la tarea Zigbee resuelve la dirección corta a IEEE y llama a `AppIpc_SaveSlaveBattery`. El Master guarda para cada Slave `battery_mv`, `battery_percent`, validez y `battery_report_at_ms`. Una temperatura reciente no rejuvenece el timestamp de batería.

## 8. Nueva trama UART para la ESP32

Tipo **`APP_UART_TELEMETRY_BATTERY = 0x15`**, payload de **22 bytes**. Se envía una vez por ciclo de publicación UART, aproximadamente cada segundo, para cada Slave registrado. Repetir la trama no significa que el Slave haya adquirido o enviado una muestra nueva: revisa `updated_at_ms` y `age_ms`.

| Offset del payload | Tamaño | Campo |
| --- | --- | --- |
| 0 | 1 | Versión del protocolo, 1 |
| 1 | 1 | Node ID, 1 o 2 |
| 2 | 8 | IEEE, byte más significativo primero |
| 10 | 1 | Flags: válido=0x01, antiguo=0x02, reporte visto=0x04 |
| 11 | 2 | Batería en mV, little-endian |
| 13 | 1 | Porcentaje estimado; 255 desconocido |
| 14 | 4 | Momento de recepción en el Master, ms, little-endian |
| 18 | 4 | Antigüedad en el Master, ms; `0xFFFFFFFF` sin reporte |

La envoltura continúa siendo `A5 | longitud | tipo | secuencia | payload | CRC16_L | CRC16_H`. CRC-16/CCITT con polinomio 0x1021 e inicial 0xFFFF sobre longitud, tipo, secuencia y payload. La secuencia es de ocho bits y puede regresar a cero.

El Master marca batería antigua al superar **180000 ms**, el mismo límite de visualización existente de telemetría. Al quedar antigua envía valor no utilizable y porcentaje desconocido. Un rejoin observado borra inmediatamente el estado anterior de ese Slave hasta recibir una medición nueva. El timestamp es de recepción en el Master, no un reloj sincronizado del sensor.

Ejemplo ilustrativo en la consola de la ESP32:

```text
[BATTERY] Slave 1 IEEE=0x0080E1FFFE32FD70 V=5000 mV (5.000 V) remaining_est=50% valid=1 stale=0 report_seen=1 updated_at_ms=123000 age_ms=2000
```

Sin reporte:

```text
[BATTERY] Slave 2 IEEE=0x0080E1FFFE32FC28 V=NO DISPONIBLE remaining_est=NO DISPONIBLE valid=0 stale=0 report_seen=0 updated_at_ms=0 age_ms=sin reporte
```

El mismo sketch conserva la lectura de temperatura, caudal, aire del Master, estado de ventiladores y comandos que tenía el archivo de origen. `tools/uart_probe.py` también reconoce 0x15 y lo convierte a JSON. Wi-Fi/Firebase siguen con el comportamiento previo de prueba; no se sube automáticamente la batería al servidor.

## 9. Target 1 y Target 2

| Función | IEEE conocido |
| --- | --- |
| Target 1 / placa que sustituyó a la retirada | `0x0080E1FFFE32FD70` |
| Target 2 / temperatura de salida | `0x0080E1FFFE32FC28` |
| Placa retirada | `0x0080E1FFFE32FC18` |

La migración de persistencia que transforma FC18 en FD70 ya estaba en el proyecto y se conserva. Se actualizó el IEEE por defecto de AUTO en `Core/Inc/app_fan_policy.h` y el destino del comando `AUTO` del sketch, que aún usaban la placa retirada.

La política del Master selecciona el sensor por **IEEE**, no por el orden de registro de los slots. El Target 2 sigue reportando su temperatura y no se usa como sustituto automático del Target 1. No se cambiaron frecuencia PWM, umbrales ni política por falta de temperatura. Si se sustituyen más PCB, estos IEEE deben revisarse nuevamente.

## 10. Pruebas realizadas y límites

Desde `FrostKernST`:

```bash
python3 tests/run_all_tests.py
```

Incluye GCC/G++ con advertencias tratadas como error, simulaciones HAL/FreeRTOS/SDK y las comprobaciones con sanitizadores que ejecutan los runners. Para compilar la prueba del sketch, conserva `ESP32` como carpeta hermana de `FrostKernST`, como viene en el ZIP. Las pruebas no abren puertos serie ni mandan comandos a placas físicas.

Se verificó:

- Ejecución de la función real de SensorTask con varios pasos de temperatura, invalidaciones entre pasos y reinicio independiente del estado.
- Acumulación IIR con parte fraccionaria y redondeo de salida.
- Lectura de ambos rangos, conversión del divisor, saturación ADC y fallos parciales independientes.
- Extremos e interpolación para cuatro alcalinas: 3600 mV=0 %, 5000 mV=50 %, 6400 mV=100 %.
- Cluster batería: creación, atributo desconocido inicial, actualización, configuración y reintentos por Slave.
- Callback real → despacho real del Master → IPC real → codificador UART real → decodificador Python y sketch Arduino real con servicios simulados.
- IEEE de ambos Slaves, porcentaje cero válido, porcentaje desconocido, datos malformados, antigüedad e invalidación tras rejoin.
- Regresiones de temperatura, caudal, reconexión, persistencia, recuperación de red, control PWM y codec UART.
- Destino AUTO FD70 aunque los slots se registren en orden inverso.

Se corrigió una expectativa antigua de la prueba de persistencia: todavía esperaba FC18 aunque el código entregado ya migraba a FD70. Se mantiene la migración existente; no se cambió el formato de Flash para acomodar la prueba.

**No se realizó una compilación completa con STM32CubeIDE/SDK ST ni Arduino-ESP32**, porque esos toolchains y dependencias externos no están instalados en este entorno. Tampoco se programaron placas ni se verificó la transmisión RF o la precisión del ADC en la PCB. El archivo `VALIDACION_HOST.txt` registra lo efectivamente ejecutado.

## 11. Prueba recomendada en las placas

1. Mide el paquete y PA6 con un multímetro. Comprueba la relación aproximada de 3:1 y la alimentación VDDA.
2. En la consola del Slave verifica `BATTERY: raw=... V=... mV` y `NTC_DSP: ... measured_cC=... filtered_cC=...`.
3. En PuTTY del Master busca el registro de ambos IEEE, la aceptación de configuración de batería y `Battery report from ...`. Si no hay reportes, revisa `[ZB-BATTERY SLAVE] ... bindings=...`, el resultado APS/ZCL y el estado de red. Crear o actualizar el atributo local no demuestra recepción por radio.
4. En la ESP32 revisa las dos líneas `[BATTERY]`. `updated_at_ms` debe avanzar cuando recibe un reporte el Master; `age_ms` aumenta entre reportes y disminuye al llegar el siguiente.
5. Produce un cambio gradual de temperatura en el YF-B7 y guarda las dos curvas. La filtrada debe comenzar en la primera lectura válida y seguir más suavemente los cambios posteriores.
6. Si falla el NTC, su temperatura debe quedar no disponible y la batería debe seguir reportando si su adquisición funciona. Al volver el NTC, el filtro debe continuar desde su estado previo, sin reinicializarse a cero.

## 12. Contexto para otra IA que continúe el trabajo

- Fuente base: `FrostKernST(2).zip`; no confundir con un ZIP anterior de FrostKern.
- MCU STM32WBA55CGUx; firmware por roles Master/Slave; ambos Slaves comparten SensorTask. No hay un archivo distinto por placa.
- Temperatura YF-B7 es NTC en PA5; batería en PA6; DS18B20 de aire es una ruta local del Master y distinta del DSP aquí añadido.
- Canal Zigbee 14, endpoint 17; cluster estándar de temperatura 0x0402; caudal privado 0xFC10, batería privada 0xFC11.
- Usar exclusivamente `STM32_WPAN` raíz. No habilitar la copia excluida `System/STM32_WPAN`.
- La frescura se controla por variable y por Slave. No reemplazarla con `updated_at_ms` global del estado.
- Datos desconocidos, ausencia de reporte y lectura física igual a cero son estados diferentes. No inventar porcentajes a partir de ceros de inicialización.
- UART y Zigbee serializan campos explícitamente; no enviar `sizeof(AppSample)` ni `sizeof(AppStatus)` por la red.
- El porcentaje implementado es una escala de voltaje para 4S alcalinas; no un contador de carga ni una tabla calibrada del fabricante.
- No cambiar el intervalo del sensor para demostrar el IIR; el coeficiente solicitado es 0.25 y el estado debe seguir siendo `float`.
- Los datos de prueba en PC son simulados. No presentarlos como mediciones físicas ni como confirmación de compilación con el SDK real.

# FrostKern — instalación e integración de Batería + DSP

Esta guía explica cómo organizar los directorios, integrar el código, ajustar las rutas de STM32CubeIDE y programar Master, los dos Slaves y la ESP32.

**Versión de referencia:** `FrostKern_Bateria_DSP (1).zip`, proporcionado en esta conversación. La decisión actual es volver a Batería + DSP y dejar pendiente el trabajo de bajo consumo. Esta guía documenta esa versión; no certifica que un firmware se haya probado físicamente sin fallos.

## 1. Qué debe quedar funcionando

Cada Slave mide temperatura del NTC del YF-B7, caudal y voltaje de sus cuatro pilas AA alcalinas en serie. Filtra su propia temperatura mediante un IIR de primer orden y envía los datos por Zigbee. El Master conserva los valores de cada IEEE y los transmite por UART a la XIAO ESP32-C5, donde se decodifican.

| Elemento | Comportamiento de esta versión |
| --- | --- |
| Temperatura local de ambos Slaves | Espera habitual de 1000 ms, más estabilización del NTC de 20 ms y ejecución |
| Filtro DSP | `y += 0.25f * (x - y)`; primera lectura válida inicializa el acumulador |
| Caudal local | Ventanas sucesivas de aproximadamente un segundo, normalizadas por tiempo real |
| Alimentación YF-B7 | BOOST y YFB7_EN permanecen habilitados después de la inicialización correcta |
| Batería local | Se lee junto con el NTC en cada ciclo habitual |
| Slaves Zigbee | Siguen siendo Sleepy End Devices / RFD; ese rol por sí solo no significa que los sensores se apaguen entre medidas |
| UART del Master | Publica el estado disponible aproximadamente cada segundo |

No corresponden a esta versión los intervalos de caudal de 30 s y batería de 60 s del trabajo de bajo consumo. No mezcles `sensor_task.c`, estructuras de muestra o archivos Zigbee de ambos paquetes.

## 2. Respaldo antes de sustituir una versión

1. Conserva una copia del proyecto actual fuera de su carpeta de trabajo.
2. Si ya tienes una compilación que comprobaste en las placas, guarda fuera del proyecto sus archivos `Master/FrostKern.elf` y `Slave/FrostKern.elf`, junto con el código y la fecha de prueba. Los dos Slaves usan el mismo firmware.
3. Si utilizas Git, revisa `git status` y guarda el estado actual en un commit antes de integrar cambios.

Un ELF antiguo que quedó en una carpeta no demuestra que sea exactamente el firmware actualmente grabado. La compilación o un Clean pueden sustituir esos archivos. El ZIP de fuentes tampoco es una copia de la memoria Flash de las placas.

## 3. Organización de directorios

Descomprime el paquete completo en una carpeta nueva. Por ejemplo, usa `C:/Proyectos/FrostKern_Bateria_DSP/` como carpeta contenedora. En ella deben quedar estas rutas relativas:

| Ruta | Uso |
| --- | --- |
| `FrostKernST/.project` | Identidad del proyecto Eclipse/STM32CubeIDE: `FrostKern` |
| `FrostKernST/.cproject` | Configuraciones, símbolos, fuentes, includes y bibliotecas |
| `FrostKernST/Core/Inc/` | Contratos, configuración de batería, IPC y protocolo UART |
| `FrostKernST/Core/Src/` | Tarea de sensores, IPC, puente UART y aplicación |
| `FrostKernST/STM32_WPAN/App/` | Implementación Zigbee activa |
| `FrostKernST/STM32_WPAN/Target/` | Integración Zigbee con la plataforma |
| `FrostKernST/System/` | Configuración e interfaces del sistema; contiene además copias excluidas |
| `FrostKernST/tests/` | Pruebas de PC; no se compilan dentro del firmware |
| `FrostKernST/tools/` | Herramientas de análisis de logs y UART |
| `ESP32/FrostKern_UART_Receiver/` | Sketch Arduino, codec C y cabeceras |
| `ESP32/tests/` | Prueba del receptor con servicios simulados |
| `ARCHIVOS_CAMBIADOS.md` | Inventario original de cambios del paquete |
| `README_BATERIA_DSP.md` | Explicación técnica de batería, DSP y transporte |

Mantén `ESP32/` y `FrostKernST/` como carpetas hermanas si vas a ejecutar las pruebas completas del paquete.

**El código que debes editar es `FrostKernST/STM32_WPAN/App/`, no `FrostKernST/System/STM32_WPAN/App/`.** La copia bajo `System/STM32_WPAN` y `System/tests` está excluida en `.cproject`. Tampoco uses la copia de proyecto que aparece bajo `System/tools` como raíz de importación.

Las carpetas `Master/`, `Slave/`, `Debug/` y `Release/` dentro del proyecto son salidas de compilación cuando existen; no son las carpetas donde se implementan los roles. Este paquete omite las salidas antiguas. CubeIDE las vuelve a generar al compilar.

## 4. Elegir cómo integrar

### Opción A: importar el paquete completo en otro workspace

Es la opción recomendada para regresar desde la variante de bajo consumo, porque evita dejar archivos de las dos versiones mezclados.

1. Descomprime Batería + DSP fuera del proyecto anterior.
2. Abre otro workspace en STM32CubeIDE, por ejemplo mediante `File > Switch Workspace > Other…`.
3. Usa `File > Import… > General > Existing Projects into Workspace`.
4. En `Select root directory`, selecciona la carpeta **`FrostKernST` que contiene `.project` y `.cproject`**.
5. Selecciona el proyecto `FrostKern` y termina la importación.
6. Mantén una sola copia activa con ese nombre en el workspace. Cambiar el nombre de la carpeta física no cambia automáticamente el nombre interno del proyecto ni las referencias de los `.launch`.
7. Ajusta las dependencias de la sección 5 y compila según la sección 7.

No importes la carpeta `STM32_WPAN` por separado ni una carpeta de salida `Master`/`Slave` como proyecto.

### Opción B: integrar en una copia del proyecto anterior a bajo consumo

Esta opción sirve si necesitas conservar ajustes locales y sabes que tu base corresponde al proyecto previo a bajo consumo. Compara y copia **todos** los archivos de integración de la siguiente tabla, respetando la ruta relativa a `FrostKernST/`. Los nombres iguales de carpetas significan combinar sus contenidos, no introducir otra carpeta `FrostKernST` dentro de la existente.

| Archivo relativo al proyecto | Estado en el paquete |
| --- | --- |
| `Core/Inc/app_battery.h` | nuevo |
| `Core/Inc/app_fan_policy.h` | modificado |
| `Core/Inc/app_ipc.h` | modificado |
| `Core/Inc/app_types.h` | modificado |
| `Core/Inc/app_uart_protocol.h` | modificado |
| `Core/Src/app_ipc.c` | modificado |
| `Core/Src/app_uart_bridge.c` | modificado |
| `Core/Src/sensor_task.c` | modificado |
| `STM32_WPAN/App/app_zigbee.c` | modificado |
| `STM32_WPAN/App/app_zigbee.h` | modificado |
| `STM32_WPAN/App/app_zigbee_battery.c` | nuevo |
| `STM32_WPAN/App/app_zigbee_endpoint.c` | modificado |
| `STM32_WPAN/App/app_zigbee_flow.c` | modificado |
| `STM32_WPAN/App/app_zigbee_refresh.c` | modificado |

Actualiza también la carpeta **completa** `ESP32/FrostKern_UART_Receiver/`, conservando tu `wifi_config.h` privado si lo utilizas. Copia las herramientas, pruebas y documentación indicadas en `ARCHIVOS_CAMBIADOS.md` si necesitas reproducir la validación en PC.

No basta con agregar `app_zigbee_battery.c`: IPC, estructuras, publicación del Master y receptor Arduino deben coincidir. No apliques esta lista parcial como procedimiento de reversión de bajo consumo: esa variante cambia también otros contratos y temporizaciones. Para esa reversión usa la opción A o restaura una revisión completa y coherente en Git.

No es necesario regenerar el `.ioc`: PA6 ya está configurado en el proyecto de referencia. La regeneración puede sustituir código generado y ajustes manuales; si posteriormente cambias el `.ioc`, revisa las diferencias de los archivos antes de aceptar el resultado.

## 5. Ajustar los directorios del SDK en STM32CubeIDE

El ZIP contiene código de aplicación y referencias a dependencias instaladas externamente. Requiere **STM32Cube FW WBA V1.10.0** y **X-CUBE-FREERTOS 1.3.1**. No incluye esos paquetes completos.

### 5.1 Rutas de includes y bibliotecas en `.cproject`

La configuración original contiene rutas absolutas del equipo donde se preparó el proyecto. Deben apuntar a la instalación real de tu computadora.

| Prefijo original | Sustituir por |
| --- | --- |
| `C:/Users/ximef/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0` | Ruta real a esa versión del firmware WBA |
| `C:/Users/ximef/STM32Cube/Repository/Packs/STMicroelectronics/X-CUBE-FREERTOS/1.3.1` | Ruta real al pack FreeRTOS 1.3.1 |

Ejemplo: si el SDK está en `D:/ST/Repository/STM32Cube_FW_WBA_V1.10.0`, cambia solo el prefijo correspondiente, manteniendo sus subcarpetas `Drivers/`, `Middlewares/`, `Utilities/`, etc. Usa rutas que existan; el ejemplo no supone que tu instalación esté allí.

Puedes hacerlo desde las propiedades del proyecto:

1. Abre `Properties > C/C++ Build > Settings`.
2. Selecciona la configuración **Master** y revisa los includes del compilador y las rutas de bibliotecas del linker.
3. Haz lo mismo para **Slave**. Si editas con la opción de todas las configuraciones, revisa después cada rol por separado.
4. Conserva los includes relativos de la aplicación, como `../Core/Inc` y `../STM32_WPAN/App`.

Otra posibilidad es cerrar el proyecto en CubeIDE, respaldar `.cproject` y reemplazar esos prefijos en el archivo XML con un editor. Mantén intactos los demás valores, vuelve a abrir el proyecto y comprueba las propiedades de ambos roles. No edites la configuración desde el IDE y el XML al mismo tiempo.

### 5.2 Fuentes enlazadas en `.project`

Cambiar includes no arregla por sí solo los archivos fuente enlazados. `.project` contiene entradas `locationURI` que comienzan por:

```text
PARENT-5-PROJECT_LOC/STM32Cube/Repository/...
```

Ese prefijo depende de dónde esté guardado físicamente el proyecto. Moverlo a otra carpeta puede romper los enlaces aunque el SDK siga instalado.

Para cada recurso enlazado que no se encuentre, revisa su ubicación en las propiedades de recursos/enlaces del IDE y haz que apunte al archivo real del SDK. Si corriges el XML manualmente con el proyecto cerrado, una entrada puede quedar así, usando una ruta absoluta de ejemplo:

```xml
<locationURI>file:/C:/Users/TU_USUARIO/STM32Cube/Repository/STM32Cube_FW_WBA_V1.10.0/Drivers/STM32WBAxx_HAL_Driver/Src/stm32wbaxx_hal_adc.c</locationURI>
```

Para los enlaces al pack FreeRTOS utiliza su raíz real bajo `Packs/STMicroelectronics/X-CUBE-FREERTOS/1.3.1`. No reemplaces solo el usuario en `.cproject` y dejes los enlaces de `.project` apuntando a otro lugar.

Después, ejecuta **Refresh/F5**. Comprueba que un archivo enlazado HAL y uno de FreeRTOS se puedan abrir desde Project Explorer. Si los archivos se abren pero aparecen `fatal error: … No such file or directory`, revisa también las rutas de includes. Si falla el linker buscando una `.a`, revisa las rutas de bibliotecas.

### 5.3 Fuentes incluidas y excluidas

En ambos roles, `.cproject` incluye las raíces `Core`, `STM32_WPAN`, `System`, `Drivers`, `Middlewares`, `RTOS2`, `Common` y `Utilities`. Para la entrada `System` conserva la exclusión `STM32_WPAN|tests`.

Verifica que `STM32_WPAN/App/app_zigbee_battery.c` de la raíz **no esté excluido** en Master ni Slave. No agregues `tests/` como directorio fuente del microcontrolador ni incluyas las copias de Zigbee bajo `System` para corregir un marcador rojo.

## 6. Hardware y parámetros que usa el código

| Función | Conexión/configuración |
| --- | --- |
| MCU | STM32WBA55CGUx |
| NTC del YF-B7 | PA5 / ADC4_IN4, rango 1 |
| Excitación del NTC | NTC_BIAS, PB15 |
| Batería | PA6 / ADC4_IN3, rango 2 |
| Divisor de batería | Positivo antes del regulador → 2 MΩ → PA6 → 1 MΩ → GND |
| Pilas instaladas | Cuatro AA alcalinas en serie por Slave; 6 V nominales |
| Pulsos del caudalímetro | PA0 / LPTIM1_IN1 |
| Habilitación BOOST | PB5 |
| Habilitación alimentación YF-B7 | PB6 |
| UART Master TX hacia ESP32 RX | PA12 → D7 / GPIO12 |
| UART ESP32 TX hacia Master RX | D6 / GPIO11 → PA11 |
| Consola WBA | USART1: PB12 TX / PA8 RX; adaptador compatible con lógica de 3.3 V |
| Serial | 115200 baudios, 8N1; tierra común |

El esquemático compartido incluye **C34 de 100 nF** en la entrada de batería y alimentación del NTC independiente del YF-B7. Esta guía no requiere modificar la PCB. No conectes los 6 V del paquete directamente a PA6: el punto ADC es el centro del divisor.

### Batería

Edita `Core/Inc/app_battery.h` si necesitas calibrar o cambiar los parámetros:

```c
#define APP_BATTERY_ADC_VREF_MV 3300U
#define APP_BATTERY_SERIES_CELLS 4U
#define APP_BATTERY_CELL_EMPTY_MV 900U
#define APP_BATTERY_CELL_FULL_MV 1600U
```

El cálculo usa ADC de 12 bits y `V_bateria_mV = raw * VDDA_mV * 3 / 4095`, con redondeo. La referencia de 3300 mV es un supuesto configurable; no hay medición automática de VDDA con VREFINT. Comprueba la escala con un multímetro.

| Paquete | PA6 ideal | Porcentaje estimado |
| --- | --- | --- |
| 3.6 V | 1.200 V | 0 % |
| 5.0 V | 1.667 V | 50 % |
| 6.0 V | 2.000 V | 86 % |
| 6.4 V | 2.133 V | 100 % |

El porcentaje es una interpolación lineal entre 3.6 V y 6.4 V, limitada a 0–100. No es una estimación calibrada de capacidad en mAh ni de autonomía. `255` significa porcentaje desconocido. El ADC saturado se invalida. La impedancia elevada del divisor y el valor real de VDDA pueden afectar la precisión.

### DSP

La implementación está en `Core/Src/sensor_task.c`. El acumulador `float` y su indicador de inicialización viven fuera del bucle de muestreo de la tarea. Cada placa conserva un estado independiente en RAM.

```c
if (!temperatureFilterInitialized) {
    filteredTemperature = (float)centiC;
    temperatureFilterInitialized = true;
} else {
    filteredTemperature += 0.25f * ((float)centiC - filteredTemperature);
}
sample.temperature_centi_c = (int16_t)lroundf(filteredTemperature);
```

El bloque se ejecuta cuando la lectura supera la validación del código. Una lectura inválida no cambia el acumulador y no publica temperatura válida en esa muestra. El filtro se reinicia al reiniciar la placa. No se filtra el DS18B20 de aire del Master.

Un NTC desconectado puede dar un ADC cercano al límite y una temperatura extrema aunque el cálculo matemático produzca un entero. El filtro no detecta por sí mismo la desconexión ni convierte ese valor en una medición física correcta; los límites Zigbee también pueden impedir que se publique.

## 7. Compilar y programar las tres WBA

Usa las configuraciones existentes **Master** y **Slave**, no `Debug` como sustituto del rol.

| Placa | Configuración | Símbolo de compilación | Biblioteca Zigbee | ELF esperado |
| --- | --- | --- | --- | --- |
| Master | Master | `ROLE_MASTER=1` | `ZigBeeProR23_FFD.a` | `Master/FrostKern.elf` |
| Slave 1 | Slave | `ROLE_SLAVE=1` | `ZigBeeProR23_RFD.a` | `Slave/FrostKern.elf` |
| Slave 2 | Slave | `ROLE_SLAVE=1` | `ZigBeeProR23_RFD.a` | El mismo `Slave/FrostKern.elf` |

1. Selecciona el proyecto `FrostKern` y activa `Build Configurations > Set Active > Master`.
2. Ejecuta Clean y Build. Revisa el final de la consola; no programes una compilación fallida usando sin darte cuenta un ELF viejo.
3. Abre `Run/Debug Configurations` y revisa la configuración `FrostKern Master`: proyecto `FrostKern`, ejecutable `Master/FrostKern.elf` y configuración de build Master.
4. Selecciona el ST-LINK de la placa Master si tienes varios conectados y programa esa placa. Déjala ejecutándose.
5. Activa la configuración **Slave**, ejecuta Clean/Build y comprueba el resultado.
6. Revisa `FrostKern Slave`: ejecutable `Slave/FrostKern.elf`, configuración Slave y ST-LINK de la placa que vas a programar.
7. Programa Slave 1 y luego Slave 2 con ese mismo ELF.
8. Si iniciaste en Debug y está detenido en `main`, usa Resume para que la aplicación se ejecute. Estar detenido en un breakpoint impide medir y comunicar normalmente.

No definas los dos roles simultáneamente. No cambies manualmente el IEEE de fábrica para distinguir las placas: el firmware compartido sigue leyendo la identidad de cada MCU.

Conserva la reserva de persistencia del linker: 24 KiB al final de Flash para NVM Zigbee, a partir de `0x080FA000`. Una programación de aplicación que preserve esa región puede mantener la red; un borrado completo puede eliminarla. Esta guía no pide un Mass Erase ni restaurar una imagen antigua completa de NVM.

## 8. Cargar el receptor ESP32

1. Abre `ESP32/FrostKern_UART_Receiver/FrostKern_UART_Receiver.ino` en Arduino IDE.
2. Mantén juntos el `.ino`, `app_uart_protocol.c`, `app_uart_protocol.h` y `wifi_config.example.h` de ese paquete. No combines el sketch nuevo con una cabecera UART antigua.
3. Selecciona la placa **XIAO_ESP32C5** y el puerto correcto. Activa **USB CDC On Boot > Enabled**.
4. Si solo necesitas UART, conserva Wi-Fi deshabilitado. El sketch puede usar `wifi_config.example.h` cuando no existe `wifi_config.h`.
5. Si utilizas Wi-Fi, conserva tus credenciales en `wifi_config.h`, sin publicarlas en Git. La recepción de batería no implica que ya exista su envío automático a Firebase.
6. Compila, carga y abre el monitor a 115200.
7. Conecta PA12 del Master a D7 de la ESP32 y comparte GND. D6 → PA11 se utiliza para los comandos del receptor; para una prueba solo de recepción puedes dejar ese TX desconectado.

Master, los dos Slaves y ESP32 deben tener versiones compatibles para completar el recorrido de batería.

## 9. IEEE, red y compatibilidad

| Función prevista | IEEE |
| --- | --- |
| Target 1 / Slave 1 actual, referencia de control AUTO | `0x0080E1FFFE32FD70` |
| Target 2 / Slave 2, temperatura de salida | `0x0080E1FFFE32FC28` |
| Placa retirada | `0x0080E1FFFE32FC18` |

El proyecto conserva la migración de la placa retirada FC18 a FD70. El destino AUTO por defecto en `Core/Inc/app_fan_policy.h` y en el comando Arduino corresponde a FD70. La selección de control usa IEEE; no debe depender de qué placa se registró primero. Confirma siempre la identidad impresa en el arranque si cambias una PCB.

Se conserva endpoint **17**, canal configurado **14**, temperatura estándar en cluster **0x0402**, caudal privado **0xFC10** y batería privada **0xFC11**. Batería usa atributo `0x0000`, tipo uint32, con mV en bits 0–15 y porcentaje en 16–23. La nueva trama UART de batería es **0x15**, payload de **22 bytes**, protocolo versión 1.

La versión de contrato interno de Batería + DSP es 3. No copies sobre ella estructuras de la variante de bajo consumo, que añadió otros metadatos. La permanencia de las direcciones IEEE no garantiza por sí sola que existan bindings, reportes o una red restaurada correctamente.

## 10. Qué debes ver y cuánto esperar

### En PuTTY de cada Slave

Con el programa ejecutándose, deben seguir apareciendo ciclos de medición. Ejemplos ilustrativos, no capturas de una prueba real:

```text
FLOW: pulsos=0, Q=0 mL/min
BATTERY: raw=2482, V=6000 mV, remaining_est=86 percent
NTC_DSP: t_ms=123456 raw=2844 measured_cC=2499 filtered_cC=2508
```

`measured_cC=2499` equivale a 24.99 °C; `filtered_cC=2508`, a 25.08 °C. Que el caudal sea 0 con un contador funcionando no demuestra que el sensor esté conectado: puede significar simplemente que no llegaron pulsos. La batería se evalúa de forma independiente.

### En PuTTY del Master

Busca recepción con el IEEE de **cada** placa, por ejemplo:

```text
Temperature report from 0x0080E1FFFE32FD70: 2500 centi-C
Flow report from 0x0080E1FFFE32FD70: 0 mL/min
Battery report from 0x0080E1FFFE32FD70: 6000 mV percent_code=86 (255=unknown)
```

El registro del reporte de batería está en `STM32_WPAN/App/app_zigbee.c`; el almacenamiento por Slave se realiza mediante IPC. El Master también puede imprimir su DS18B20 local; una línea `DS18B20 aire` no es un reporte de un Slave.

El registro/rejoin y la recepción de mediciones son pasos distintos. La programación inicial de reportes se agenda unos 20 s después del evento de red correspondiente; puede haber reintentos. Cuando la configuración y el binding ya funcionan, estos son los parámetros solicitados por el Master:

| Reporte Zigbee | Mínimo | Máximo | Cambio mínimo |
| --- | --- | --- | --- |
| Temperatura | 10 s | 60 s | 50 centésimas de °C |
| Caudal | 2 s | 10 s | 100 mL/min |
| Batería | 2 s | 10 s | 1 unidad del valor uint32 empacado |

Muestrear cada segundo no significa transmitir una temperatura por Zigbee cada segundo. Los máximos de reporte presuponen red, binding y configuración funcionales; no son un tiempo garantizado para que una placa consiga conectarse.

### En el monitor de la ESP32

Deben aparecer `[TEMP]`, `[FLOW]` y `[BATTERY]` asociados a cada Slave. Un reporte utilizable normalmente muestra:

```text
valid=1 stale=0 report_seen=1
```

Al principio puede aparecer `NO DISPONIBLE`. Interpreta el estado:

| Campo/estado | Significado |
| --- | --- |
| `report_seen=0`, `age_ms=sin reporte` | El Master todavía no tiene un reporte de ese tipo desde la inicialización/invalidation correspondiente |
| `updated_at_ms` cambia | El Master registró otra recepción de ese tipo |
| `age_ms` aumenta con `updated_at_ms` fijo | Se está repitiendo el valor almacenado; no acredita una nueva recepción |
| `stale=1` | El valor superó el límite de antigüedad del Master |
| `[UART] tipo=0x15 ... sin decodificar` | Receptor antiguo o incompleto para batería |

El Master utiliza un límite de antigüedad de **180000 ms**. Apagar un Slave no obliga a que desaparezca inmediatamente su último valor: puede seguir visible hasta quedar vencido. Un rejoin observado invalida el estado anterior hasta que lleguen reportes nuevos. `updated_at_ms` corresponde a recepción en el Master, no a un reloj de adquisición sincronizado entre placas.

## 11. Diagnóstico si falta algo

| Síntoma | Comprobación siguiente |
| --- | --- |
| Marcador rojo en `app_zigbee.c` | Lee el primer error real de Build Console; el marcador solo no identifica la causa |
| Error con `ZB_NWK_NIB_ID_SlowPollPeriod` | Quedó código de la variante inicial de bajo consumo; no pertenece a esta instalación coherente de Batería + DSP |
| `undefined reference` a funciones de batería | Comprueba que `app_zigbee_battery.c` de la raíz se compile en el rol activo y que hayas integrado todos los archivos |
| Faltan HAL/FreeRTOS o `.a` | Revisa tanto enlaces de `.project` como includes y rutas de linker de `.cproject` |
| `multiple definition` | Busca fuentes duplicadas, especialmente la copia `System/STM32_WPAN` o pruebas añadidas al firmware |
| Lectura NTC extrema con raw cercano a 4095 | Comprueba conexión del NTC, PA5, bias y divisor; el DSP no corrige una entrada desconectada |
| Flow siempre 0 | Comprueba flujo físico, alimentación del YF-B7 y pulsos que llegan a PA0; distingue ausencia de pulsos de fallo de radio |
| Sensor local lee, pero Master no recibe ese IEEE | Revisa join/rejoin, dirección, endpoint, bindings y mensajes de configuración/reintento de ese Slave |
| Master recibe, pero ESP32 no | Revisa firmware receptor, codec, PA12→D7, GND y los contadores UART |
| No aparece batería, pero sí temperatura | Comprueba el nuevo cluster en Slave y Master, el archivo de batería compilado y la actualización completa del receptor |
| Consola queda totalmente quieta varios segundos | Comprueba si el depurador está detenido o si la CPU cayó en un fault; no lo atribuyas automáticamente a un sensor desconectado |

En la prueba anterior de bajo consumo se observó un **HardFault** con una pila que incluía `ucHeap` y `_free_r`. Su causa no quedó determinada. Volver a esta versión es una forma de comparar comportamiento, no una corrección demostrada de ese fallo. Si reaparece, conserva el log y captura la pila de llamadas y los registros de fault mientras está detenido; evita cambiar varias cosas a la vez.

Si el texto de PuTTY avanza en diagonal, revisa su opción de retorno de carro implícito al recibir LF. Ese formato no demuestra un fallo Zigbee.

## 12. Graficar el DSP y validar cambios posteriores

Activa el guardado del log de PuTTY para cada Slave por separado. Desde la carpeta contenedora del paquete, ejecuta:

```bash
python FrostKernST/tools/extract_ntc_dsp.py slave1.log slave1_dsp.csv
```

Grafica las columnas de temperatura medida y filtrada contra el tiempo. No combines timestamps de placas que arrancaron en momentos distintos sin alinear sus relojes.

Para las pruebas de PC, desde `FrostKernST`:

```bash
python3 tests/run_all_tests.py
```

Requieren Python y las herramientas de compilación de PC que utilizan los runners. Conserva la carpeta hermana `ESP32`. Las pruebas del paquete usan servicios HAL, RTOS y SDK simulados: no sustituyen compilar con STM32Cube WBA 1.10.0, programar las placas y comprobar la comunicación real. Este README se ha contrastado con los archivos del ZIP; crear esta guía no ha ejecutado una nueva prueba de hardware ni reparado el HardFault.

## 13. Criterios para guardar esta versión como referencia

Antes de etiquetarla como funcional, comprueba que:

- Master y Slave compilan y los `.launch` apuntan a los ELF del rol correcto.
- Ambos Slaves continúan imprimiendo mediciones durante varios minutos.
- El Master recibe temperatura, caudal y batería de ambos IEEE.
- La ESP32 decodifica los tres tipos y sus timestamps de recepción cambian cuando llegan reportes nuevos.
- La tensión de batería concuerda razonablemente con el multímetro y las temperaturas corresponden a sensores conectados.
- Puedes reiniciar un Slave y volver a recibir mediciones sin dar por nueva una muestra antigua.

Después guarda el código en Git y una copia identificada de los ELF que probaste. Registra qué placa y qué fecha corresponden a cada prueba. Conserva como pendiente cualquier comprobación que aún no hayas realizado.

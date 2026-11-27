# Monitor ambiental con ESP32, control de LED y ThingSpeak

Proyecto simulado en [Wokwi](https://wokwi.com) que mide **temperatura**, **humedad** y **luminosidad**, controla un **LED** según las condiciones del ambiente y envía los datos a la nube mediante **ThingSpeak**.

---

## 1. Objetivo del proyecto

Construir un sistema IoT básico basado en un ESP32 que:

- Mida temperatura y humedad con un sensor DHT22 y luminosidad con un sensor LDR.
- Active automáticamente un actuador (LED) cuando el ambiente está **caluroso** o **oscuro**.
- Publique las mediciones y el estado del actuador en un canal de ThingSpeak, para visualizarlos de forma remota.

---

## 2. Componentes utilizados

| Componente | Función | Pin del ESP32 |
|---|---|---|
| ESP32 (DevKit) | Microcontrolador con WiFi integrado | — |
| Sensor DHT22 | Mide temperatura (°C) y humedad (%) | GPIO 15 |
| Sensor de luz LDR | Mide la luminosidad (se convierte a lux) | GPIO 34 (entrada analógica) |
| LED | Actuador que indica calor u oscuridad | GPIO 13 |

El circuito completo está definido en el archivo [`diagram.json`](diagram.json), que se puede abrir directamente en Wokwi.

### Servicios y librerías

- **WiFi:** red `Wokwi-GUEST` (canal 6), que ofrece el simulador.
- **ThingSpeak:** plataforma en la nube donde se guardan y grafican los datos.
- **Librerías:**
  - `WiFi.h` (incluida en el núcleo del ESP32)
  - `ThingSpeak`
  - `DHT sensor library` (y `Adafruit Unified Sensor`)

Las librerías se declaran en el archivo `libraries.txt` para que Wokwi las instale automáticamente:

```
ThingSpeak
DHT sensor library
Adafruit Unified Sensor
```

---

## 3. Funcionamiento general

El programa usa `millis()` en lugar de `delay()` para ejecutar dos tareas independientes sin bloquearse:

| Tarea | Intervalo | Qué hace |
|---|---|---|
| Lectura y control | Cada **2 segundos** | Lee los sensores, decide el estado del LED y muestra los valores en el Monitor Serie. |
| Envío a la nube | Cada **30 segundos** | Envía los datos a ThingSpeak. |

### Flujo del programa

1. **`setup()`**: inicia el puerto serie (115200 baudios), el DHT22, configura el LED como salida (apagado), fija la resolución del ADC en 12 bits, se conecta al WiFi e inicia ThingSpeak.
2. **`loop()`**: comprueba el tiempo transcurrido y ejecuta las tareas cuando corresponde.
3. **`leerSensores()`**: lee humedad y temperatura del DHT22. Si la lectura falla, conserva los últimos valores válidos. También calcula la luminosidad.
4. **`leerLux()`**: convierte el valor analógico del LDR a tensión, luego a resistencia y finalmente a lux.
5. **`controlarLED()`**: aplica las condiciones de activación (ver sección 4).
6. **`mostrarEstado()`**: imprime temperatura, humedad, luz y estado del LED en el Monitor Serie.
7. **`enviarThingSpeak()`**: si hay WiFi y lecturas válidas, envía los campos al canal. Si el WiFi se cayó, intenta reconectarse.

### Campos enviados a ThingSpeak

| Campo | Variable |
|---|---|
| Field 1 | Temperatura (°C) |
| Field 2 | Humedad (%) |
| Field 3 | Luminosidad (lux) |
| Field 4 | Estado del LED (1 = encendido, 0 = apagado) |

---

## 4. Condiciones de activación del actuador

El LED se enciende cuando se cumple **al menos una** de las dos condiciones: hace **calor** o hay **poca luz**.

```
LED encendido = calor OR oscuro
```

Para evitar que el LED parpadee cuando el valor medido está cerca del límite, se usa **histéresis**: el umbral para encender es distinto del umbral para apagar.

| Condición | Se activa cuando | Se desactiva cuando |
|---|---|---|
| **Calor** | Temperatura **≥ 30 °C** | Temperatura **≤ 28 °C** |
| **Oscuridad** | Luminosidad **≤ 100 lux** | Luminosidad **≥ 150 lux** |

Entre los umbrales (por ejemplo, entre 28 °C y 30 °C) la condición mantiene su estado anterior.

### Ejemplos

| Temperatura | Luz | LED |
|---|---|---|
| 25 °C | 300 lux | Apagado |
| 31 °C | 300 lux | **Encendido** (calor) |
| 25 °C | 80 lux | **Encendido** (oscuridad) |
| 31 °C | 80 lux | **Encendido** (ambas) |
| 29 °C (venía de 31 °C) | 300 lux | **Encendido** (la histéresis mantiene el estado) |
| 27 °C | 300 lux | Apagado |

---

## 5. Estructura del repositorio

```
.
├── sketch.ino            # Código fuente principal
├── diagram.json          # Circuito de Wokwi
├── libraries.txt         # Dependencias para Wokwi
├── credenciales.h        # Credenciales privadas (NO se sube a GitHub)
├── .gitignore            # Excluye credenciales.h
└── README.md
```

---

## 6. Configuración de credenciales

Los datos privados se guardan en `credenciales.h`, que **no se versiona** gracias al `.gitignore`. Para ejecutar el proyecto, crear ese archivo junto al código con este contenido:

```cpp
#ifndef CREDENCIALES_H
#define CREDENCIALES_H

const char* ssid     = "Wokwi-GUEST";
const char* password = "";

unsigned long channelID = 0000000;          // ID de tu canal de ThingSpeak
const char*   apiKey    = "TU_WRITE_API_KEY"; // Write API Key del canal

#endif
```

Y el `.gitignore`:

```
credenciales.h
```

> **Importante:** nunca subas tu Write API Key de ThingSpeak a un repositorio público.

---

## 7. Cómo ejecutarlo

1. Crear un canal en [ThingSpeak](https://thingspeak.com) con 4 campos (temperatura, humedad, luz y LED) y copiar el **Channel ID** y la **Write API Key**.
2. Abrir un proyecto ESP32 en Wokwi e importar `sketch.ino`, `diagram.json` y `libraries.txt`.
3. Crear el archivo `credenciales.h` con los datos del paso anterior.
4. Iniciar la simulación y abrir el Monitor Serie.
5. Modificar la temperatura del DHT22 y la luz del LDR en el simulador para ver cómo cambia el LED.
6. Revisar en ThingSpeak que los datos llegan cada 30 segundos.

### Ejemplo de salida del Monitor Serie

```
Conectando.... Conectado!
IP: 10.13.37.2
Temperatura: 24.00 C | Humedad: 40.00 % | Luz: 250.30 lux | LED: OFF
Temperatura: 31.00 C | Humedad: 40.00 % | Luz: 250.30 lux | LED: ON
Enviado OK
```

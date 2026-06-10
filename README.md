Práctica SPI - Lector RFID RC522 con ESP32-S3
Descripción

Práctica de comunicación SPI con ESP32-S3 y lector RFID RC522 para detectar tarjetas, mostrar su UID, identificar el tipo de tarjeta y leer información almacenada en memoria.

Objetivo

El objetivo de esta práctica es utilizar el bus SPI del ESP32-S3 para comunicarse con un módulo lector RFID RC522. El programa detecta tarjetas o llaveros RFID, muestra su identificador único y obtiene información básica de la tarjeta mediante el monitor serie.

Material utilizado
ESP32-S3
Módulo RFID RC522
Tarjeta o llavero RFID
Cables Dupont
Cable USB
Visual Studio Code
PlatformIO
Framework Arduino
Conexiones
RC522	ESP32-S3
SDA / SS	GPIO 10
SCK	GPIO 12
MOSI	GPIO 11
MISO	GPIO 13
RST	GPIO 9
3.3V	3.3V
GND	GND

El módulo RC522 debe alimentarse a 3.3V.

Librerías utilizadas
Arduino.h
SPI.h
MFRC522.h
Funcionamiento

Al iniciar el programa, el ESP32-S3 configura el bus SPI y comprueba si el módulo RC522 responde correctamente.

Cuando se acerca una tarjeta o llavero RFID al lector, el programa muestra por el monitor serie:

UID de la tarjeta
Tamaño del UID
SAK
Tipo de tarjeta PICC
Mensaje guardado en el bloque 4, si existe
Dump de memoria accesible de la tarjeta

Para evitar lecturas repetidas, el programa ignora la misma tarjeta durante 2 segundos.

Configuración de pines

SS_PIN = GPIO 10
SCK_PIN = GPIO 12
MOSI_PIN = GPIO 11
MISO_PIN = GPIO 13
RST_PIN = GPIO 9

Bloque de memoria leído

El programa intenta leer el bloque 4 de tarjetas MIFARE Classic.

MESSAGE_BLOCK = 4

Se utiliza la clave por defecto:

FF FF FF FF FF FF

Velocidad del monitor serie

SERIAL_BAUD = 115200

Abrir el monitor serie a 115200 baudios.

Comandos de PlatformIO

Compilar el proyecto:

pio run

Subir el programa a la placa:

pio run --target upload

Abrir el monitor serie:

pio device monitor

Ejemplo de salida
========================================
PRACTICA SPI - LECTOR RFID RC522
ESP32-S3 + PlatformIO + Arduino

[OK] Bus SPI inicializado
[OK] Modulo RC522 inicializado
Version RC522 detectada: 0x92
[OK] RC522 responde correctamente.

Acerca una tarjeta o llavero RFID al lector...

========================================
NUEVA TARJETA O LLAVERO DETECTADO
----- INFORMACION BASICA -----
UID: 04 A1 B2 C3 D4
Tamano UID: 5 bytes
SAK: 0x08
Tipo de tarjeta PICC: MIFARE 1KB
Resultado

La práctica permite comprobar la comunicación SPI entre el ESP32-S3 y el módulo RFID RC522. Al acercar una tarjeta RFID, el sistema detecta su UID, identifica el tipo de tarjeta y muestra información de memoria accesible mediante el monitor serie.

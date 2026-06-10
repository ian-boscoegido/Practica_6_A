#include <Arduino.h>
#include <SPI.h>
#include <MFRC522.h>

// =====================================================
// CONFIGURACIÓN GENERAL
// =====================================================

constexpr uint32_t SERIAL_BAUD = 115200;

// =====================================================
// PINES SPI PARA ESP32-S3 + RC522
// =====================================================
//
// RC522 SDA/SS -> GPIO 10
// RC522 SCK    -> GPIO 12
// RC522 MOSI   -> GPIO 11
// RC522 MISO   -> GPIO 13
// RC522 RST    -> GPIO 9
//

constexpr uint8_t SS_PIN   = 10;
constexpr uint8_t SCK_PIN  = 12;
constexpr uint8_t MOSI_PIN = 11;
constexpr uint8_t MISO_PIN = 13;
constexpr uint8_t RST_PIN  = 9;

// Creamos el objeto del lector RFID.
MFRC522 rfid(SS_PIN, RST_PIN);

// Clave por defecto para tarjetas MIFARE Classic.
MFRC522::MIFARE_Key key;

// Bloque donde buscaremos si hay un mensaje guardado.
constexpr byte MESSAGE_BLOCK = 4;

// Variable para evitar imprimir la misma tarjeta infinitamente.
String lastUID = "";
unsigned long lastReadTime = 0;
constexpr unsigned long SAME_CARD_DELAY_MS = 2000;

// =====================================================
// FUNCIONES
// =====================================================

void initSerial() {
    Serial.begin(SERIAL_BAUD);
    delay(1500);

    Serial.println();
    Serial.println("========================================");
    Serial.println(" PRACTICA SPI - LECTOR RFID RC522");
    Serial.println(" ESP32-S3 + PlatformIO + Arduino");
    Serial.println("========================================");
}

void initSPI() {
    SPI.begin(SCK_PIN, MISO_PIN, MOSI_PIN, SS_PIN);

    Serial.println("[OK] Bus SPI inicializado");
    Serial.print("SCK  -> GPIO ");
    Serial.println(SCK_PIN);
    Serial.print("MISO -> GPIO ");
    Serial.println(MISO_PIN);
    Serial.print("MOSI -> GPIO ");
    Serial.println(MOSI_PIN);
    Serial.print("SS   -> GPIO ");
    Serial.println(SS_PIN);
}

void initRFID() {
    rfid.PCD_Init();
    delay(100);

    Serial.println("[OK] Modulo RC522 inicializado");

    byte version = rfid.PCD_ReadRegister(rfid.VersionReg);

    Serial.print("Version RC522 detectada: 0x");
    Serial.println(version, HEX);

    if (version == 0x00 || version == 0xFF) {
        Serial.println("[ERROR] El RC522 no responde correctamente.");
        Serial.println("Revisa cableado, alimentacion 3.3V, GND, SS, SCK, MOSI, MISO y RST.");
    } else {
        Serial.println("[OK] RC522 responde correctamente.");
    }

    // Configuramos la clave por defecto para intentar leer bloques MIFARE.
    for (byte i = 0; i < 6; i++) {
        key.keyByte[i] = 0xFF;
    }

    Serial.println();
    Serial.println("Acerca una tarjeta o llavero RFID al lector...");
}

bool isNewCardAvailable() {
    if (!rfid.PICC_IsNewCardPresent()) {
        return false;
    }

    if (!rfid.PICC_ReadCardSerial()) {
        return false;
    }

    return true;
}

String getUIDString() {
    String uidString = "";

    for (byte i = 0; i < rfid.uid.size; i++) {
        if (rfid.uid.uidByte[i] < 0x10) {
            uidString += "0";
        }

        uidString += String(rfid.uid.uidByte[i], HEX);

        if (i < rfid.uid.size - 1) {
            uidString += " ";
        }
    }

    uidString.toUpperCase();
    return uidString;
}

void printUID() {
    Serial.print("UID: ");

    for (byte i = 0; i < rfid.uid.size; i++) {
        if (rfid.uid.uidByte[i] < 0x10) {
            Serial.print("0");
        }

        Serial.print(rfid.uid.uidByte[i], HEX);

        if (i < rfid.uid.size - 1) {
            Serial.print(" ");
        }
    }

    Serial.println();
}

void printCardBasicInfo() {
    Serial.println("----- INFORMACION BASICA -----");

    printUID();

    Serial.print("Tamano UID: ");
    Serial.print(rfid.uid.size);
    Serial.println(" bytes");

    Serial.print("SAK: 0x");
    Serial.println(rfid.uid.sak, HEX);

    MFRC522::PICC_Type piccType = rfid.PICC_GetType(rfid.uid.sak);

    Serial.print("Tipo de tarjeta PICC: ");
    Serial.println(rfid.PICC_GetTypeName(piccType));

    Serial.println("------------------------------");
}

void checkStoredMessage() {
    Serial.println();
    Serial.println("----- COMPROBACION DE MENSAJE GUARDADO -----");

    MFRC522::StatusCode status;

    status = rfid.PCD_Authenticate(
        MFRC522::PICC_CMD_MF_AUTH_KEY_A,
        MESSAGE_BLOCK,
        &key,
        &(rfid.uid)
    );

    if (status != MFRC522::STATUS_OK) {
        Serial.print("[ERROR] No se pudo autenticar el bloque ");
        Serial.print(MESSAGE_BLOCK);
        Serial.print(": ");
        Serial.println(rfid.GetStatusCodeName(status));
        Serial.println("No se puede comprobar si hay mensaje guardado.");
        Serial.println("---------------------------------------------");
        return;
    }

    byte buffer[18];
    byte size = sizeof(buffer);

    status = rfid.MIFARE_Read(MESSAGE_BLOCK, buffer, &size);

    if (status != MFRC522::STATUS_OK) {
        Serial.print("[ERROR] No se pudo leer el bloque ");
        Serial.print(MESSAGE_BLOCK);
        Serial.print(": ");
        Serial.println(rfid.GetStatusCodeName(status));
        Serial.println("---------------------------------------------");
        return;
    }

    bool hasMessage = false;

    for (byte i = 0; i < 16; i++) {
        if (buffer[i] != 0x00 && buffer[i] != ' ') {
            hasMessage = true;
            break;
        }
    }

    if (hasMessage) {
        Serial.print("[OK] Hay un mensaje guardado en el bloque ");
        Serial.println(MESSAGE_BLOCK);

        Serial.print("Mensaje: ");

        for (byte i = 0; i < 16; i++) {
            if (buffer[i] >= 32 && buffer[i] <= 126) {
                Serial.write(buffer[i]);
            }
        }

        Serial.println();

        Serial.print("Mensaje en HEX: ");

        for (byte i = 0; i < 16; i++) {
            if (buffer[i] < 0x10) {
                Serial.print("0");
            }

            Serial.print(buffer[i], HEX);
            Serial.print(" ");
        }

        Serial.println();
    } else {
        Serial.print("[INFO] No hay ningun mensaje guardado en el bloque ");
        Serial.println(MESSAGE_BLOCK);
    }

    Serial.println("---------------------------------------------");
}

void dumpCardMemory() {
    Serial.println();
    Serial.println("----- DUMP DE MEMORIA -----");
    Serial.println("Intentando leer toda la informacion posible de la tarjeta...");
    Serial.println("Nota: algunos sectores pueden requerir claves y no ser accesibles.");
    Serial.println();

    rfid.PICC_DumpToSerial(&(rfid.uid));

    Serial.println();
    Serial.println("----- FIN DEL DUMP -----");
}

void finishCardCommunication() {
    rfid.PICC_HaltA();
    rfid.PCD_StopCrypto1();
}

void printSeparatorStart() {
    Serial.println();
    Serial.println("========================================");
    Serial.println(" NUEVA TARJETA O LLAVERO DETECTADO");
    Serial.println("========================================");
}

void printSeparatorEnd() {
    Serial.println("========================================");
    Serial.println(" FIN DE LECTURA");
    Serial.println("========================================");
    Serial.println();
}

// =====================================================
// SETUP
// =====================================================

void setup() {
    initSerial();
    initSPI();
    initRFID();
}

// =====================================================
// LOOP PRINCIPAL
// =====================================================

void loop() {
    if (!isNewCardAvailable()) {
        return;
    }

    String currentUID = getUIDString();
    unsigned long currentTime = millis();

    if (currentUID == lastUID && (currentTime - lastReadTime) < SAME_CARD_DELAY_MS) {
        finishCardCommunication();
        return;
    }

    lastUID = currentUID;
    lastReadTime = currentTime;

    printSeparatorStart();

    printCardBasicInfo();

    checkStoredMessage();

    dumpCardMemory();

    finishCardCommunication();

    printSeparatorEnd();

    delay(500);
}
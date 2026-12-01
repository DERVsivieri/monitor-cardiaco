#include <Arduino.h>
#include <BluetoothSerial.h>
#include <math.h>

// ==============================
// CONFIGURACOES
// ==============================

#define SENSOR_PIN 34
#define SAMPLE_INTERVAL 10

BluetoothSerial SerialBT;

// ==============================
// VARIAVEIS DO SENSOR
// ==============================

float baseline = 0.0f;
float filteredSignal = 0.0f;
float amplitude = 0.0f;
float bpm = 0.0f;

int firstSample = 1;
int previousAbove = 0;

unsigned long lastBeat = 0;
unsigned long lastSample = 0;
unsigned long lastPrint = 0;

// ==============================
// CALCULO DO BPM
// ==============================

float calculateBPM(int rawSignal)
{
    if (firstSample) {
        baseline = rawSignal;
        firstSample = 0;
        return 0.0f;
    }

    baseline += (rawSignal - baseline) * 0.01f;

    float acSignal = rawSignal - baseline;

    filteredSignal +=
        (acSignal - filteredSignal) * 0.25f;

    float magnitude = fabsf(filteredSignal);

    if (magnitude > amplitude) {
        amplitude +=
            (magnitude - amplitude) * 0.10f;
    } else {
        amplitude +=
            (magnitude - amplitude) * 0.01f;
    }

    float threshold = fmaxf(20.0f, amplitude * 0.55f);

    int aboveThreshold = filteredSignal > threshold;

    unsigned long now = millis();

    if (aboveThreshold && !previousAbove && amplitude > 25.0f) {

        if (lastBeat != 0) {

            unsigned long interval = now - lastBeat;

            if (interval >= 300 && interval <= 2000) {

                float newBPM = 60000.0f / interval;

                if (bpm == 0.0f) {
                    bpm = newBPM;
                } else {
                    bpm = bpm * 0.75f + newBPM * 0.25f;
                }
            }
        }

        lastBeat = now;
    }

    previousAbove = aboveThreshold;

    if (lastBeat != 0 && now - lastBeat > 2500) {
        bpm = 0.0f;
    }

    return bpm;
}

// ==============================
// SETUP
// ==============================

void setup()
{
    Serial.begin(115200);

    analogReadResolution(12);

    SerialBT.begin("ESP32_Cardiaco");

    Serial.println("Monitor cardiaco iniciado");
    Serial.println("Bluetooth: ESP32_Cardiaco");

    SerialBT.println("Monitor cardiaco conectado!");
}

// ==============================
// LOOP
// ==============================

void loop()
{
    unsigned long now = millis();

    if (now - lastSample >= SAMPLE_INTERVAL) {

        lastSample = now;

        int signal = analogRead(SENSOR_PIN);

        calculateBPM(signal);
    }

    // Envia BPM a cada segundo
    if (now - lastPrint >= 1000) {

        lastPrint = now;

        Serial.print("BPM: ");
        Serial.println(bpm, 1);

        SerialBT.print("BPM: ");
        SerialBT.println(bpm, 1);
    }
}
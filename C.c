#include <stdio.h>
#include <math.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/adc.h"
#include "esp_timer.h"

#define SENSOR_PIN ADC1_CHANNEL_6
#define SAMPLE_INTERVAL_MS 10

float baseline = 0.0f;
float filteredSignal = 0.0f;
float amplitude = 0.0f;
float bpm = 0.0f;

int firstSample = 1;
int previousAbove = 0;

int64_t lastBeat = 0;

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

    if (magnitude > amplitude)
        amplitude += (magnitude - amplitude) * 0.10f;
    else
        amplitude += (magnitude - amplitude) * 0.01f;

    float threshold = fmaxf(20.0f, amplitude * 0.55f);

    int aboveThreshold = filteredSignal > threshold;

    int64_t now = esp_timer_get_time() / 1000;

    if (aboveThreshold && !previousAbove && amplitude > 25.0f) {

        if (lastBeat != 0) {
            int64_t interval = now - lastBeat;

            if (interval >= 300 && interval <= 2000) {
                float newBPM = 60000.0f / interval;

                if (bpm == 0.0f)
                    bpm = newBPM;
                else
                    bpm = bpm * 0.75f + newBPM * 0.25f;
            }
        }

        lastBeat = now;
    }

    previousAbove = aboveThreshold;

    if (lastBeat != 0 && now - lastBeat > 2500)
        bpm = 0.0f;

    return bpm;
}

void app_main(void)
{
    adc1_config_width(ADC_WIDTH_BIT_12);
    adc1_config_channel_atten(SENSOR_PIN, ADC_ATTEN_DB_11);

    while (1) {

        int signal = adc1_get_raw(SENSOR_PIN);

        calculateBPM(signal);

        printf("BPM,%.1f\n", bpm);

        vTaskDelay(pdMS_TO_TICKS(SAMPLE_INTERVAL_MS));
    }
}
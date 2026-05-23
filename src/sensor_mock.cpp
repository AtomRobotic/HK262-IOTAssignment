#include "sensor_mock.h"

void initMockSensorTask(void *pvParameters) {
    AppContext *app = (AppContext *)pvParameters;
    SensorData data;

    while (1) {
        // app->sensorData.temperature = random(200, 350) / 10.0;    
        // app->sensorData.humidity = random(400, 900) / 10.0;       

        app->sensorData.temperature = 25;    
        app->sensorData.humidity = 50;       
        
        SensorData packet;
        packet.temperature = app->sensorData.temperature;
        packet.humidity = app->sensorData.humidity;

        // Ghi vào Queue bên trong Context
        xSemaphoreGive(app->xSemaphoreLCD);
        if(app->currentMode == AUTO){
        xSemaphoreGive(app->xSemaphoreLed);
        xSemaphoreGive(app->xSemaphoreNeoLed);
        xSemaphoreGive(app->xSemaphoreFan);
        xSemaphoreGive(app->xSemaphorePump);
        }
        xQueueOverwrite(app->xQueueSensor, &packet);

        Serial.printf("[Sensor] Nhiệt độ=%.1f, Độ ẩm KK=%.1f\n", 
                      packet.temperature, packet.humidity);

        vTaskDelay(2000 / portTICK_PERIOD_MS);
    }
    //xTaskCreatePinnedToCore(mockSensorTask, "MockSensor", 4096, (void*)app, 1, NULL, 1);
}
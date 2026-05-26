#include "coreiot_mqtt.h"
#include <Preferences.h>
#include <WiFi.h>

void initMQTTTask(void *pvParameters) {
    AppContext *ctx = (AppContext *)pvParameters;
    
    Preferences prefs;
    prefs.begin("iot_config", false);
    
    String mqtt_server = prefs.getString("server", "192.168.1.33"); 
    int mqtt_port = prefs.getInt("port", 1883);
    prefs.end();

    String macAddress = WiFi.macAddress(); 
    macAddress.replace(":", ""); 
    String unique_id = macAddress.substring(6); // Lấy 6 ký tự cuối độc nhất
    String device_id = "yolo_" + unique_id;

    WiFiClient espClient;
    PubSubClient client(espClient);

    if(mqtt_server.length() == 0) {
        Serial.println("[MQTT] Lỗi: Chưa cấu hình IP Server trên Giao diện Web!");
        vTaskDelete(NULL); 
    }

    client.setServer(mqtt_server.c_str(), mqtt_port);
    SensorData data;
    const TickType_t publishInterval = 5000 / portTICK_PERIOD_MS;
    TickType_t lastPublishTime = xTaskGetTickCount();

    // Tạo Topic động dựa trên Device ID duy nhất của mạch
    String publish_topic = String("local/yolo/") + device_id;

    while (1) {
        if (WiFi.status() == WL_CONNECTED) {
            if (!client.connected()) {
                Serial.printf("[MQTT] Đang kết nối tới Local Broker: %s:%d...\n", mqtt_server.c_str(), mqtt_port);
                if (client.connect(device_id.c_str())) {
                    Serial.println("[MQTT] Đã kết nối thành công tới Local Broker trên Docker!");
                } else {
                    Serial.print("[MQTT] Kết nối thất bại, mã lỗi (rc) = ");
                    Serial.println(client.state());
                    vTaskDelay(5000 / portTICK_PERIOD_MS);
                    continue; 
                }
            }
            client.loop(); 
            if (xTaskGetTickCount() - lastPublishTime >= publishInterval) {
                if (xQueuePeek(ctx->xQueueSensor, &data, 0) == pdPASS) {
                    StaticJsonDocument<200> doc;
                    doc["temperature"] = data.temperature;
                    doc["humidity"] = data.humidity;
                    
                    char jsonBuffer[256];
                    serializeJson(doc, jsonBuffer);
                    
                    client.publish(publish_topic.c_str(), jsonBuffer);
                    
                    Serial.printf("[MQTT] Đã gửi tới [%s]: %s\n", publish_topic.c_str(), jsonBuffer);
                }
                lastPublishTime = xTaskGetTickCount();
            }
        }
        vTaskDelay(100 / portTICK_PERIOD_MS); 
    }
}
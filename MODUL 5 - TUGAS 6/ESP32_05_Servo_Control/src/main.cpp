#include <Arduino.h>

#define SERVO_PIN   18
#define POT_PIN     34

// SG90 Servo: 50Hz (20ms period), 1ms-2ms pulse
// 16-bit LEDC: period = 20000us
// 1ms = 3277 counts, 2ms = 6553 counts
#define SERVO_MIN   3277  // 1ms at 16-bit, 50Hz
#define SERVO_MAX   6553  // 2ms at 16-bit, 50Hz
#define LEDC_FREQ   50    // 50Hz for servo
#define LEDC_RES    16    // 16-bit resolution

unsigned long lastUpdate = 0;
const unsigned long UPDATE_INTERVAL = 100;  // Update setiap 100ms

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("\n========================================");
    Serial.println("  Servo Control SG90 - ESP32");
    Serial.println("  PWM & ADC Monitor");
    Serial.println("========================================\n");
    
    #if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
        ledcAttach(SERVO_PIN, LEDC_FREQ, LEDC_RES);  // 50Hz, 16-bit
    #else
        ledcSetup(0, LEDC_FREQ, LEDC_RES);
        ledcAttachPin(SERVO_PIN, 0);
    #endif
}

void loop() {
    // Baca nilai ADC dari potensiometer
    int adcValue = analogRead(POT_PIN);
    
    // Mapping ADC ke PWM duty cycle (untuk SG90)
    int pwmValue = map(adcValue, 0, 4095, SERVO_MIN, SERVO_MAX);
    
    // Mapping ADC ke sudut servo (0-180 derajat)
    int angle = map(adcValue, 0, 4095, 0, 180);
    
    // Hitung persentase (0-100%)
    int adcPercent = map(adcValue, 0, 4095, 0, 100);
    
    // Kirim PWM ke servo
    #if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
        ledcWrite(SERVO_PIN, pwmValue);
    #else
        ledcWrite(0, pwmValue);
    #endif
    
    // Update display setiap UPDATE_INTERVAL ms
    if (millis() - lastUpdate >= UPDATE_INTERVAL) {
        lastUpdate = millis();
        Serial.print("Angle: ");
        Serial.print(angle);
        Serial.println("°");
    }
    
    delay(10);  // Small delay untuk stabil
}

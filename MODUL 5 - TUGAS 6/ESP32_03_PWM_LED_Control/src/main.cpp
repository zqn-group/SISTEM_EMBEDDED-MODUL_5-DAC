#include <Arduino.h>

#define LED_PIN 15                 // Pin GPIO 15 untuk LED eksternal (bukan pin built-in)
#define ADC_PIN 34                 // Pin ADC untuk input kontrol

// === Konfigurasi untuk Stabilitas ===
#define ADC_SAMPLES 10            // Jumlah sample untuk averaging
#define ADC_THRESHOLD 10          // Threshold perubahan ADC sebelum update PWM
#define MAX_ADC_VALUE 4095
#define MAX_PWM_VALUE 255
#define ADC_REFERENCE_VOLTAGE 3.3 // Tegangan referensi ESP32

// === Variabel Global ===
int lastADC = 0;
int lastPWM = 0;
unsigned long lastUpdateTime = 0;
const unsigned long UPDATE_INTERVAL = 200; // Update interval dalam ms
bool programRunning = true;                // Status program

// === Fungsi untuk pembacaan ADC yang stabil ===
int readADCStable() {
    long sum = 0;
    for (int i = 0; i < ADC_SAMPLES; i++) {
        sum += analogRead(ADC_PIN);
        delayMicroseconds(100);
    }
    return sum / ADC_SAMPLES;
}

// === Fungsi untuk konversi ADC ke Tegangan ===
float adcToVoltage(int adcValue) {
    return (adcValue / (float)MAX_ADC_VALUE) * ADC_REFERENCE_VOLTAGE;
}

// === Fungsi untuk menampilkan data formatif ===
void displayData(int adc, int pwm, float voltage) {
    Serial.print("\n╔══════════════════════════════════════╗\n");
    Serial.printf("║ ADC Value:  %4d / %4d              ║\n", adc, MAX_ADC_VALUE);
    Serial.printf("║ PWM Value:  %3d / %3d               ║\n", pwm, MAX_PWM_VALUE);
    Serial.printf("║ Voltage:    %.2f V (ref: %.1f V)    ║\n", voltage, ADC_REFERENCE_VOLTAGE);
    Serial.printf("║ Brightness: %3d %%                  ║\n", (pwm * 100) / MAX_PWM_VALUE);
    Serial.print("╚══════════════════════════════════════╝\n");
}

// === Fungsi untuk menangani input serial (CTRL+Z = stop) ===
void handleSerialInput() {
    if (Serial.available() > 0) {
        char command = Serial.read();
        
        if (command == 'z' || command == 'Z') {
            programRunning = !programRunning;
            if (programRunning) {
                Serial.println("\n✓ Program dilanjutkan!\n");
            } else {
                Serial.println("\n✗ Program dijeda! Tekan 'z' untuk melanjutkan.\n");
                // Matikan LED saat program dijeda
                #if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
                    ledcWrite(LED_PIN, 0);
                #else
                    ledcWrite(0, 0);
                #endif
            }
        }
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    
    Serial.println("\n╔════════════════════════════════════════╗");
    Serial.println("║ Program: PWM LED Control - ESP32       ║");
    Serial.println("║ Mode: ADC Input dengan Filter Stabil   ║");
    Serial.println("╚════════════════════════════════════════╝\n");
    
    #if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
        ledcAttach(LED_PIN, 5000, 8);
    #else
        ledcSetup(0, 5000, 8);
        ledcAttachPin(LED_PIN, 0);
    #endif
    
    analogReadResolution(12);
    lastADC = readADCStable();
    lastPWM = map(lastADC, 0, MAX_ADC_VALUE, 0, MAX_PWM_VALUE);
    
    Serial.println("Sistem siap! Ubah nilai ADC untuk mengontrol LED...\n");
}

void loop() {
    // Baca ADC dengan filter (averaging)
    int currentADC = readADCStable();
    
    // Gunakan hysteresis untuk stabilitas (hanya update jika perubahan signifikan)
    if (abs(currentADC - lastADC) >= ADC_THRESHOLD) {
        lastADC = currentADC;
        
        // Map ADC value (0-4095) ke PWM value (0-255)
        int pwm = map(currentADC, 0, MAX_ADC_VALUE, 0, MAX_PWM_VALUE);
        
        // Hanya update jika PWM benar-benar berbeda
        if (pwm != lastPWM) {
            lastPWM = pwm;
            
            #if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
                ledcWrite(LED_PIN, pwm);
            #else
                ledcWrite(0, pwm);
            #endif
        }
    }
    
    // Tampilkan data secara periodik
    if (millis() - lastUpdateTime >= UPDATE_INTERVAL) {
        lastUpdateTime = millis();
        float voltage = adcToVoltage(lastADC);
        displayData(lastADC, lastPWM, voltage);
    }
    
    delay(10); // Delay kecil untuk mencegah loop yang terlalu cepat
}

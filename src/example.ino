#include <Arduino.h>
#include <Si702X.hpp>
 
Si702X sensor;
 
void setup() {
    Wire.begin(); // the library does not start the I2C bus itself
    Serial.begin(9600);
    Serial.println(sensor.getDeviceID());
}
 
void loop() {
    if (auto reading = sensor.read()) {
        Serial.print(reading.celsius);
        Serial.print(" C, ");
        Serial.print(Si702X::toFahrenheit(reading.celsius));
        Serial.print(" F, ");
        Serial.print(reading.humidity);
        Serial.println(" %RH");
    } else {
        Serial.println("Sensor not responding");
    }
    delay(500);
}
 
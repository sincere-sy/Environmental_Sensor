#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>

// ===== Pin settings =====
#define DHTPIN 2
#define DHTTYPE DHT11
#define BUTTON_PIN 3

// ===== LCD settings =====
// If 0x27 does not work, try 0x3F
LiquidCrystal_I2C lcd(0x27, 16, 2);
DHT dht(DHTPIN, DHTTYPE);

// ===== Unit toggle state =====
bool useFahrenheit = false;
bool displayNeedsUpdate = true;

// ===== Button debounce =====
bool lastReading = HIGH;
bool stableButtonState = HIGH;
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 30;

// ===== Timing =====
unsigned long lastSensorReadTime = 0;
const unsigned long sensorInterval = 1000;   // DHT11: keep around 1 second

// ===== Cached sensor values =====
float humidity = NAN;
float temperatureC = NAN;

void displayError() {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("DHT11 Error");
    lcd.setCursor(0, 1);
    lcd.print("Check wiring");
}

void displayData() {
    lcd.clear();

    lcd.setCursor(0, 0);
    lcd.print("Temp: ");

    if (useFahrenheit) {
        float temperatureF = temperatureC * 9.0 / 5.0 + 32.0;
        lcd.print(temperatureF, 1);
        lcd.print((char)223);
        lcd.print("F");
    } else {
        lcd.print(temperatureC, 1);
        lcd.print((char)223);
        lcd.print("C");
    }

    lcd.setCursor(0, 1);
    lcd.print("Hum : ");
    lcd.print(humidity, 1);
    lcd.print("%");
}

void refreshDisplay() {
    if (isnan(humidity) || isnan(temperatureC)) {
        displayError();
    } else {
        displayData();
    }
}

void handleButton() {
    bool reading = digitalRead(BUTTON_PIN);

    if (reading != lastReading) {
        lastDebounceTime = millis();
    }

    if ((millis() - lastDebounceTime) > debounceDelay) {
        if (reading != stableButtonState) {
            stableButtonState = reading;

            // INPUT_PULLUP: pressed = LOW
            if (stableButtonState == LOW) {
                useFahrenheit = !useFahrenheit;
                displayNeedsUpdate = true;   // update LCD immediately
            }
        }
    }

    lastReading = reading;
}

void readSensorIfNeeded() {
    if (millis() - lastSensorReadTime >= sensorInterval) {
        lastSensorReadTime = millis();

        float newHumidity = dht.readHumidity();
        float newTemperatureC = dht.readTemperature();

        if (!isnan(newHumidity) && !isnan(newTemperatureC)) {
            humidity = newHumidity;
            temperatureC = newTemperatureC;
        }

        displayNeedsUpdate = true;
    }
}

void setup() {
    pinMode(BUTTON_PIN, INPUT_PULLUP);

    Serial.begin(9600);

    lcd.init();
    lcd.backlight();

    dht.begin();

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("System Start...");
    delay(1200);

    displayNeedsUpdate = true;
}

void loop() {
    handleButton();
    readSensorIfNeeded();

    if (displayNeedsUpdate) {
        refreshDisplay();

        Serial.print("Temp: ");
        if (isnan(temperatureC) || isnan(humidity)) {
            Serial.println("DHT11 read failed.");
        } else {
            if (useFahrenheit) {
                float temperatureF = temperatureC * 9.0 / 5.0 + 32.0;
                Serial.print(temperatureF, 1);
                Serial.print(" F");
            } else {
                Serial.print(temperatureC, 1);
                Serial.print(" C");
            }
            Serial.print(" | Humidity: ");
            Serial.print(humidity, 1);
            Serial.println(" %");
        }

        displayNeedsUpdate = false;
    }
}
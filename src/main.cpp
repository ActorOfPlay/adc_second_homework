#include <Arduino.h>
#include <Adafruit_NeoPixel.h>

#define RGB_PIN 48
#define POT_PIN 4

#define NUM_LEDS 1

#define RED 255
#define GREEN 510
#define BLUE 765

Adafruit_NeoPixel led(NUM_LEDS, RGB_PIN, NEO_GRB + NEO_KHZ800);

void setColor(int red, int green, int blue) {
  led.setPixelColor(0, led.Color(red, green, blue));
  led.show();
}

void setup() {
  Serial.begin(115200);
  led.begin();

  pinMode(POT_PIN, INPUT);

  setColor(0, 0, 0);
}

void loop() {
  int potentiometerValue = analogRead(POT_PIN);

  int colorGradation = map(potentiometerValue, 0, 4095, 0, BLUE);

  switch (colorGradation / 256) {

    case 0: {
      int value = colorGradation;
      setColor(value, 0, 0);
      break;
    }

    case 1: {
      int value = colorGradation - RED;
      setColor(255 - value, value, 0);
      break;
    }

    case 2: {
      int value = colorGradation - GREEN;
      setColor(0, 255 - value, value);
      break;
    }
  }

  delay(10);
}

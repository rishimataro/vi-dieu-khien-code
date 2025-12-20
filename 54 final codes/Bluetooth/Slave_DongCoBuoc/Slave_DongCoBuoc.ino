#include <SoftwareSerial.h>
#include "Stepper.h"

SoftwareSerial BTSerial(10, 11); // RX | TX
const int stepsPerRevolution = 2048;
// Đã đổi chân IN2 từ D6 sang D8 để tránh xung đột
Stepper myStepper(stepsPerRevolution, 4,5,8,7); 

int degreeToSteps(int degree, int STEPS = 2048) {
  if (degree == 0) return 0;
  return STEPS / (360 / degree);
}

void setup() {
  // Thay đổi: Sử dụng chân D6 để điều khiển Key/EN của HC-05
  pinMode(6, OUTPUT); 
  digitalWrite(6, HIGH); // Kéo HIGH để vào AT Mode/Kết nối
  
  Serial.begin(9600);
  Serial.println("Slave is ready:");
  BTSerial.begin(38400); // HC-05 baud rate
  myStepper.setSpeed(10);
}

void loop() {
  if (BTSerial.available()) {
    char c = BTSerial.read();
    Serial.println("Received: " + String(c)); 
      
    int degree = degreeToSteps(90);
    if (c == '1') {
      Serial.println("Rotating CW");
      myStepper.step(degree);
    } else if (c == '0') {
      Serial.println("Rotating CCW");
      myStepper.step(-degree);
    }
    yield();
  }
}

// INT1=4
// INT2=8
// INT3=5
// INT4=7
#include <SoftwareSerial.h>

SoftwareSerial BTSerial(10, 11); // TX | RX
//EN = 6
void setup() {
  pinMode(6, OUTPUT); // this pin will pull the HC-05 pin 34 (key pin) HIGH to switch module to AT mode
  digitalWrite(6, HIGH);
  Serial.begin(9600);
  Serial.println("Enter AT commands:");
  BTSerial.begin(38400); // HC-05 default speed in AT command
}

void loop() {
  // Keep reading from HC-05 and send to Arduino Serial Monitor
  if (BTSerial.available())
    Serial.write(BTSerial.read());

  // Keep reading from Arduino Serial Monitor and send to HC-05
  if (Serial.available())
    BTSerial.write(Serial.read());
}
//CC,08,08,72,79,81

// SLAVE:
// AT
// AT+UART=38400,0,0
// AT+ROLE=0
// AT+ADDR?



#define IR_SEND_PIN 3
#include <IRremote.hpp>

#define LIGHT_SENSOR_PIN A0 

uint8_t NEC_command = 0x1A;
const int LIGHT_THRESHOLD = 500;
const int HYSTERESIS = 20; // Khoảng đệm chống nhiễu ánh sáng

void setup() {
  Serial.begin(9600);
  IrSender.begin(IR_SEND_PIN);
  Serial.println("IR Transmitter Ready");
}

void loop() {
  int lightValue = analogRead(LIGHT_SENSOR_PIN);
  
  // Logic lọc nhiễu ánh sáng
  if (lightValue > (LIGHT_THRESHOLD + HYSTERESIS)) {
    NEC_command = 0x1A; // Trời sáng -> Tiến
  } else if (lightValue < (LIGHT_THRESHOLD - HYSTERESIS)) {
    NEC_command = 0x1B; // Trời tối -> Lùi
  }

  // Gửi tín hiệu NEC: Address 0x00, Command, No repeat
  // Khoảng cách gửi 80ms giúp bên nhận duy trì hoạt động mượt mà
  IrSender.sendNEC(0x00, NEC_command, 0);

  Serial.print("Light: ");
  Serial.print(lightValue);
  Serial.print(" -> CMD: 0x");
  Serial.println(NEC_command, HEX);

  delay(150); 
}
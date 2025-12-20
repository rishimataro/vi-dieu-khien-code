#include <IRremote.hpp> // Dùng .hpp cho bản mới

#define PIN_SEND 3
#define LINE_PIN 2

void setup() { 
  Serial.begin(9600);
  IrSender.begin(PIN_SEND); 
  pinMode(LINE_PIN, INPUT);
  Serial.println("IR Transmitter - Line Follow Mode");
} 
  
void loop() { 
  int val = digitalRead(LINE_PIN);
  
  // In trạng thái cảm biến
  if (val == HIGH) {
    Serial.println("Black Line Detected");
    // Gửi mã 0x1B (Chạy nghịch/lùi hoặc rẽ tùy bạn)
    IrSender.sendNEC(0x00, 0x1B, 0); 
  } else {
    Serial.println("White Surface");
    // Gửi mã 0x1A (Chạy thuận)
    IrSender.sendNEC(0x00, 0x1A, 0); 
  }

  // Gửi mỗi 100ms để bên nhận duy trì motor mượt mà (không bị timeout)
  delay(150); 
}
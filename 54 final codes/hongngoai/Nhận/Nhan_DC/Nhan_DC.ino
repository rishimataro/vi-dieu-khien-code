#define IR_RECEIVE_PIN 3
#include <IRremote.hpp>

// Khai báo chân điều khiển Motor (L298N/L293D)
#define EN12_PIN 9    // Chân PWM điều khiển tốc độ
#define DIR_1A_PIN 6  // Chân hướng 1
#define DIR_2A_PIN 5  // Chân hướng 2

const unsigned long TIMEOUT_MS = 300; // Quá 150ms/300ms không có IR sẽ dừng
unsigned long lastIrTime = 0;

void motorStop() {
  analogWrite(EN12_PIN, 0);
  digitalWrite(DIR_1A_PIN, LOW);
  digitalWrite(DIR_2A_PIN, LOW);
}

void motorForward(uint8_t speedVal) {
  digitalWrite(DIR_1A_PIN, LOW);
  digitalWrite(DIR_2A_PIN, HIGH);
  analogWrite(EN12_PIN, speedVal);
}

void motorReverse(uint8_t speedVal) {
  digitalWrite(DIR_1A_PIN, HIGH);
  digitalWrite(DIR_2A_PIN, LOW);
  analogWrite(EN12_PIN, speedVal);
}

void setup() {
  pinMode(EN12_PIN, OUTPUT);
  pinMode(DIR_1A_PIN, OUTPUT);
  pinMode(DIR_2A_PIN, OUTPUT);

  Serial.begin(9600);
  // Khởi tạo bộ thu IR
  IrReceiver.begin(IR_RECEIVE_PIN, ENABLE_LED_FEEDBACK);
  
  motorStop();
  lastIrTime = millis();
  Serial.println("IR Receiver Ready");
}

void loop() {
  if (IrReceiver.decode()) {
    // 1. Kiểm tra giao thức NEC
    if (IrReceiver.decodedIRData.protocol == NEC) {
      
      // 2. Nếu là mã lặp (Repeat Frame)
      if (IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT) {
        lastIrTime = millis(); // Cập nhật thời gian để không bị timeout
      } 
      // 3. Nếu là mã mới hoàn toàn
      else {
        uint8_t cmd = IrReceiver.decodedIRData.command;
        if (cmd != 0x00) { // Bỏ qua mã rác
          Serial.print("Received CMD: 0x");
          Serial.println(cmd, HEX);
          
          if (cmd == 0x1A) {
            motorForward(255);
          } else if (cmd == 0x1B) {
            motorReverse(255);
          }
          lastIrTime = millis();
        }
      }
    }
    IrReceiver.resume(); // Tiếp tục nhận lệnh tiếp theo
  }

  // CƠ CHẾ AN TOÀN: Nếu mất tín hiệu IR quá lâu -> Dừng motor
  if (millis() - lastIrTime > TIMEOUT_MS) {
    motorStop();
  }
}
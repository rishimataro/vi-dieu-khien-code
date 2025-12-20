#include <IRremote.hpp>
#include <Stepper.h>

#define IR_RECEIVE_PIN 3

// --- CẤU HÌNH ĐỘNG CƠ BƯỚC 28BYJ-48 ---
const int STEPS_PER_REV = 2048; 
Stepper myStepper(STEPS_PER_REV, 8, 10, 9, 11);
const int STEPS_90_DEG = 512;

// --- CẤU HÌNH THỜI GIAN ---
const unsigned long TIMEOUT_MS = 400;     // Thời gian chờ tín hiệu (Ngắn hơn chút để dừng nhanh)
const unsigned long OBSERVE_DELAY = 1000; // Thời gian nghỉ giữa các lần xoay

unsigned long lastIrTime = 0;       
unsigned long lastMoveTime = 0;     

// Biến trạng thái hành động: 0=Dừng, 1=Thuận, -1=Nghịch
int actionState = 0; 

void setup() {
  Serial.begin(9600);
  myStepper.setSpeed(12); 
  IrReceiver.begin(IR_RECEIVE_PIN, ENABLE_LED_FEEDBACK);
  Serial.println("System Ready. No Signal = STOP.");
}

void loop() {
  // ------------------------------------------
  // 1. NHẬN TÍN HIỆU
  // ------------------------------------------
  if (IrReceiver.decode()) {
    if (IrReceiver.decodedIRData.protocol == NEC) {
        uint8_t cmd = IrReceiver.decodedIRData.command;
        
        if (cmd != 0x00) { 
            // Cập nhật thời gian nhận tín hiệu
            lastIrTime = millis();

            // Xác định chiều quay dựa trên tín hiệu
            if (cmd == 0x1A) {
                actionState = 1;  // Tín hiệu A: Xoay Thuận
            } else if (cmd == 0x1B) {
                actionState = -1; // Tín hiệu B: Xoay Nghịch
            }
            // Nếu muốn nhận bất kỳ tín hiệu nào cũng xoay thuận thì sửa thành:
            // actionState = 1;
        }
    }
    IrReceiver.resume(); 
  }

  // ------------------------------------------
  // 2. XỬ LÝ MẤT TÍN HIỆU (TIMEOUT) -> DỪNG
  // ------------------------------------------
  if (millis() - lastIrTime > TIMEOUT_MS) {
    actionState = 0; // Gán trạng thái về 0 (Dừng)
  }

  // ------------------------------------------
  // 3. ĐIỀU KHIỂN ĐỘNG CƠ
  // ------------------------------------------
  // Chỉ quay khi actionState KHÁC 0 và đủ thời gian delay
  if (actionState != 0) {
    if (millis() - lastMoveTime > OBSERVE_DELAY) {
      
      Serial.print("Moving 90 deg. Dir: ");
      Serial.println(actionState);

      // Xoay 90 độ
      myStepper.step(STEPS_90_DEG * actionState);
      
      lastMoveTime = millis(); // Cập nhật thời gian
    }
  } 
  else {
    // KHI DỪNG (actionState == 0)
    // Ngắt điện các chân để động cơ không bị nóng và tiết kiệm pin
    digitalWrite(8, LOW);
    digitalWrite(9, LOW);
    digitalWrite(10, LOW);
    digitalWrite(11, LOW);
  }
}
#define IR_RECEIVE_PIN 3
#include <IRremote.hpp>
#include <Servo.h> 

Servo myServo;
#define SERVO_PIN 9 

// --- CẤU HÌNH ---
int currentMaxAngle = 45; 
int currentPos = 0;       
int step = 1;             

// Biến trạng thái hoạt động (Mới thêm vào)
bool isMoving = false;    

const int SWEEP_SPEED_MS = 15; 
unsigned long lastServoMoveTime = 0;

const unsigned long TIMEOUT_MS = 500; 
unsigned long lastIrTime = 0;

void setup() {
  Serial.begin(9600);
  myServo.attach(SERVO_PIN);
  myServo.write(0); // Về 0 độ khi khởi động

  IrReceiver.begin(IR_RECEIVE_PIN, ENABLE_LED_FEEDBACK);
  Serial.println("System Ready: Signal -> Sweep, No Signal -> Stop");
}

void loop() {
  // ====================================================
  // 1. NHẬN TÍN HIỆU 
  // ====================================================
  if (IrReceiver.decode()) {
    if (IrReceiver.decodedIRData.protocol == NEC) {
        uint8_t cmd = IrReceiver.decodedIRData.command;
        
        if (cmd != 0x00) {
            // Có tín hiệu -> Kích hoạt trạng thái di chuyển
            isMoving = true; 
            lastIrTime = millis(); // Cập nhật thời gian nhận
            
            // Cập nhật biên độ
            if (cmd == 0x1A) {
                currentMaxAngle = 90; 
            } 
            else if (cmd == 0x1B) {
                currentMaxAngle = 45; 
            }
        }
    }
    IrReceiver.resume(); 
  }

  // ====================================================
  // 2. XỬ LÝ TIMEOUT (Mất tín hiệu -> Dừng)
  // ====================================================
  if (millis() - lastIrTime > TIMEOUT_MS) {
     isMoving = false; // Tắt trạng thái di chuyển
  }

  // ====================================================
  // 3. ĐIỀU KHIỂN SERVO
  // ====================================================
  unsigned long currentMillis = millis();

  if (isMoving) {
    // --- NẾU ĐANG CÓ TÍN HIỆU THÌ QUÉT ---
    if (currentMillis - lastServoMoveTime >= SWEEP_SPEED_MS) {
      lastServoMoveTime = currentMillis;

      currentPos += step;

      // Logic đảo chiều
      if (currentPos >= currentMaxAngle) {
        currentPos = currentMaxAngle; 
        step = -1; 
      } 
      else if (currentPos <= 0) {
        currentPos = 0;
        step = 1; 
      }
      // Xử lý khi chuyển từ góc rộng về góc hẹp đột ngột
      else if (currentPos > currentMaxAngle) {
        step = -1;
      }

      myServo.write(currentPos);
    }
  } 
  else {
    // --- NẾU MẤT TÍN HIỆU (DỪNG) ---
    // Đưa về 0 độ để "đậu" gọn gàng (Park)
    if (currentPos != 0) {
        currentPos = 0;
        myServo.write(0);
    }
  }
}
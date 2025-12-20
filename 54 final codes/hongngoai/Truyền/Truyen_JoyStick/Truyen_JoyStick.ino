#include <IRremote.hpp> // Sử dụng bản mới .hpp

// Định nghĩa chân cắm Joystick
const int JoyStickX = A1; 
const int JoyStickY = A2; 
const int JoyStickZ = 4;

// Hàm kiểm tra trạng thái Joystick
// Trả về true nếu Joystick bị đẩy đi hoặc nút nhấn được bấm
bool isJoystickActive() {
  int x = analogRead(JoyStickX);
  int y = analogRead(JoyStickY);
  int z = digitalRead(JoyStickZ);

  // In ra để debug (tùy chọn)
  // Serial.print("X:"); Serial.print(x); Serial.print(" Y:"); Serial.println(y);

  // Mặc định Joystick ở giữa là ~512. 
  // Nếu X > 600 (đẩy sang phải/lên) hoặc Z bị nhấn (0) thì trả về true
  if (x > 600 || y > 600 || z == LOW) {
    return true;
  } 
  return false;
}

void setup() { 
  Serial.begin(9600);
  
  // Khởi tạo bộ phát IR tại chân 3
  IrSender.begin(3); 
  
  // Nút nhấn Joystick dùng INPUT_PULLUP
  pinMode(JoyStickZ, INPUT_PULLUP);
  
  Serial.println("IR Joystick Transmitter Ready");
} 

void loop() {
  if (isJoystickActive()) {
    Serial.println("Active -> Sent 0x1A");
    // Gửi mã 0x1A (Motor quay thuận)
    IrSender.sendNEC(0x00, 0x1A, 0); 
  } 
  else {
    Serial.println("Idle -> Sent 0x1B");
    // Gửi mã 0x1B (Motor quay nghịch)
    IrSender.sendNEC(0x00, 0x1B, 0); 
  }
  
  // TỐI ƯU: Chỉ delay 150ms để tín hiệu gửi đi liên tục.
  // Điều này giúp bên nhận luôn nhận được lệnh trước khi bị timeout (300ms).
  delay(150); 
}
#include <IRremote.hpp> // Sử dụng thư viện phiên bản mới .hpp

#define PIN_SEND 3      // Chân phát tín hiệu IR (Bạn đã đổi sang chân 3)
#define GAS_PIN A0      // Chân đọc cảm biến Gas (Analog 0)

void setup() { 
  Serial.begin(9600);
  // Khởi tạo bộ phát IR
  IrSender.begin(PIN_SEND); 
  Serial.println("IR Gas Transmitter Ready");
} 
  
void loop() { 
  int val = analogRead(GAS_PIN);
  Serial.print("Gas Value: ");
  Serial.println(val);

  // Logic: Nếu Gas vượt ngưỡng 700 (Phát hiện rò rỉ hoặc khói)
  if (val > 700) {
    // Gửi mã NEC: Address = 0x00, Command = 0x1B, Repeat = 0
    // Lệnh 0x1B thường dùng cho hành động cảnh báo hoặc quay ngược motor
    IrSender.sendNEC(0x00, 0x1B, 0); 
    Serial.println("DANGER! Sent CMD: 0x1B");
  } else {
    // Gửi mã NEC: Address = 0x00, Command = 0x1A, Repeat = 0
    // Lệnh 0x1A thường dùng cho trạng thái an toàn hoặc quay thuận
    IrSender.sendNEC(0x00, 0x1A, 0); 
    Serial.println("SAFE. Sent CMD: 0x1A");
  }

  delay(150);
}
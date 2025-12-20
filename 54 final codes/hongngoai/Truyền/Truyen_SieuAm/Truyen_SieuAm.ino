#include <IRremote.hpp> // Sử dụng .hpp để đồng bộ với bản mới nhất

#define PIN_SEND 3      // Chân phát IR (mặc định cho Uno)
const int trigPin = 6;  // Chân Trig của HC-SR04
const int echoPin = 5;  // Chân Echo của HC-SR04

void setup() { 
  Serial.begin(9600);
  pinMode(trigPin, OUTPUT); 
  pinMode(echoPin, INPUT); 
  
  // Khởi tạo bộ phát IR
  IrSender.begin(PIN_SEND); 
  Serial.println("IR Ultrasonic Transmitter Ready");
} 
  
void loop() { 
  long duration;
  int distance;

  // Phát xung siêu âm
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  
  // Đo thời gian phản hồi
  duration = pulseIn(echoPin, HIGH, 30000); // Thêm timeout 30ms để tránh treo code
  
  // Tính khoảng cách (cm)
  distance = duration * 0.034 / 2;

  // In ra Serial để kiểm tra
  if (distance == 0) {
    Serial.println("Ngoai pham vi");
  } else {
    Serial.print(distance);
    Serial.println(" cm");
  }

  // ĐIỀU KIỆN TRUYỀN (Sửa để chạy mượt 200ms)
  if (distance > 10 && distance < 30) {
    // Vật cản gần (<20cm) -> Gửi mã 0x1B (Ví dụ: Chạy lùi hoặc dừng)
    IrSender.sendNEC(0x00, 0x1B, 0); 
    Serial.println("-> Vat can gan! Gui 0x1B");
  } else {
    // Không có vật cản -> Gửi mã 0x1A (Chạy tiến)
    IrSender.sendNEC(0x00, 0x1A, 0); 
    Serial.println("-> Duong trong. Gui 0x1A");
  }

  // TỐI ƯU: Delay 200ms để bên nhận duy trì motor quay liên tục không bị ngắt
  delay(150); 
}
#include <SoftwareSerial.h>

SoftwareSerial BTSerial(10, 11); // RX | TX

int enableA = 3;
int input1 = 5;
int input2 = 9;

struct DC {
  int v1, v2;
  // Thiết lập các mức tốc độ cố định
  const int SPEED_FAST = 255;
  const int SPEED_SLOW = 100; // Tốc độ chậm nhưng vẫn đủ mạnh để không dừng

  void apply_speed(int speed) {
    if (speed >= 0) {
      v2 = 0;
      v1 = speed;
    } else {
      v1 = 0;
      v2 = -speed;
    }
    analogWrite(input1, v1);
    analogWrite(input2, v2);
  }

  // Thuận - Nhanh (Cố định 255)
  void thuan_nhanh() {
    Serial.println("Mode: Thuan Nhanh");
    apply_speed(SPEED_FAST);
  }

  // Thuận - Chậm (Cố định 100)
  void thuan_cham() {
    Serial.println("Mode: Thuan Cham");
    apply_speed(SPEED_SLOW);
  }

  // Ngược - Nhanh (Cố định -255)
  void nguoc_nhanh() {
    Serial.println("Mode: Nguoc Nhanh");
    apply_speed(-SPEED_FAST);
  }

  // Ngược - Chậm (Cố định -100)
  void nguoc_cham() {
    Serial.println("Mode: Nguoc Cham");
    apply_speed(-SPEED_SLOW);
  }
} DCTask;

void setup() {
  pinMode(enableA, OUTPUT);
  pinMode(input1, OUTPUT);
  pinMode(input2, OUTPUT);
  pinMode(6, OUTPUT);
  digitalWrite(6, HIGH); // Giữ chân Key HC-05
  
  digitalWrite(enableA, HIGH); // Cho phép cầu H hoạt động
  
  Serial.begin(9600);
  BTSerial.begin(38400); 
  
  // Khởi động mặc định ở mức thuận chậm để không bị dừng
  DCTask.thuan_cham();
}

void loop() {
  if (BTSerial.available()) {
    char c = BTSerial.read();
    Serial.println(c);
    
    if (c == '1') {
      DCTask.thuan_nhanh();
    } 
    else if (c == '0') {
      DCTask.thuan_cham();
    }
  }
}

// ena=3
// in1=5
// in2=9

//doi delay master ->1000
#include <IRremote.hpp> // Sử dụng .hpp để đồng bộ với bản mới nhất
#include <DHT.h>

#define PIN_SEND 3      // Chân phát IR
#define DHT11Pin 4      // Chân dữ liệu cảm biến DHT11
#define DHTType DHT11

DHT HT(DHT11Pin, DHTType);

float tempC;
float humidity;

void setup() { 
  Serial.begin(9600);
  HT.begin();
  
  // Khởi tạo bộ phát IR
  // Lưu ý: Chân 3 là chân mặc định cho IR Send trên Arduino Uno
  IrSender.begin(PIN_SEND); 
  Serial.println("IR DHT11 Transmitter Ready");
} 
  
void loop() { 
  // DHT11 cần thời gian phản hồi, 2000ms là khoảng cách an toàn giữa các lần đọc
  delay(150); 

  tempC = HT.readTemperature();
  humidity = HT.readHumidity();

  // Kiểm tra nếu đọc cảm biến bị lỗi
  if (isnan(tempC) || isnan(humidity)) {
    Serial.println("Lỗi đọc cảm biến DHT11!");
    return;
  }

  Serial.print("Temperature: ");
  Serial.print(tempC);
  Serial.print("°C | Humidity: ");
  Serial.print(humidity);
  Serial.println("%");

  // ĐIỀU KIỆN TRUYỀN:
  // Nếu nhiệt độ > 28 độ C và độ ẩm > 80% (Điều kiện nóng ẩm)
  if (tempC > 28 && humidity > 80) {
    // Gửi mã NEC: Command 0x1B (Tương ứng motorReverse bên nhận)
    IrSender.sendNEC(0x00, 0x1B, 0); 
    Serial.println("-> Sent: 0x1B (Nóng & Ẩm)");
  } 
  else {
    // Ngược lại gửi mã NEC: Command 0x1A (Tương ứng motorForward bên nhận)
    IrSender.sendNEC(0x00, 0x1A, 0); 
    Serial.println("-> Sent: 0x1A (Bình thường)");
  }
}
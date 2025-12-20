#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <Servo.h>
#include "DHT.h"

// ================= THÔNG TIN WIFI =================
const char* ssid = "Thỏ";
const char* password = "15072005";

// ================= CẤU HÌNH CHÂN =================
#define DHT_PIN D5
#define DHT_TYPE DHT11
#define SERVO_PIN D1

// ================= BIẾN TOÀN CỤC =================
DHT dht(DHT_PIN, DHT_TYPE);
Servo myServo;
ESP8266WebServer server(80);

// Biến cảm biến
float temperature = 0;
float humidity = 0;

// Biến điều khiển Servo
int targetAngle = 90;       // Góc đích muốn quay tới
bool isRunning = false;     // Trạng thái: Đang chạy lặp hay Dừng
bool servoState = false;    // false = ở 0 độ, true = ở targetAngle
unsigned long lastServoMove = 0;
const int servoSpeed = 600; // Tốc độ đảo chiều (ms) - 0.6 giây đổi 1 lần

// Thời gian cập nhật cảm biến
unsigned long lastSensorRead = 0;
const long sensorInterval = 1000; // Cập nhật mỗi 1 giây (nhanh nhất cho DHT11)

// ================= GIAO DIỆN WEB =================
const char index_html[] PROGMEM = R"=====(
<!DOCTYPE html>
<html lang="vi">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Auto Loop Servo</title>
  <style>
    body { font-family: 'Arial', sans-serif; background-color: #f4f7f6; text-align: center; margin: 0; padding: 20px; color: #333; }
    .container { max-width: 400px; margin: 0 auto; }
    
    .card { background: white; padding: 20px; border-radius: 12px; box-shadow: 0 4px 10px rgba(0,0,0,0.1); margin-bottom: 20px; }
    
    /* Hiển thị cảm biến */
    .sensor-row { display: flex; justify-content: space-around; margin-bottom: 10px; }
    .val-box { font-size: 1.2em; font-weight: bold; }
    .temp { color: #e74c3c; }
    .hum { color: #3498db; }

    /* Điều khiển Servo */
    input[type=number] { padding: 12px; width: 70%; border: 2px solid #ddd; border-radius: 8px; font-size: 18px; text-align: center; outline: none; }
    input[type=number]:focus { border-color: #007bff; }

    .btn-group { display: flex; gap: 10px; margin-top: 15px; }
    button { flex: 1; padding: 15px; border: none; border-radius: 8px; font-size: 16px; font-weight: bold; cursor: pointer; color: white; transition: 0.2s; }
    
    .btn-start { background-color: #28a745; box-shadow: 0 4px 0 #218838; }
    .btn-start:active { transform: translateY(4px); box-shadow: none; }
    
    .btn-stop { background-color: #dc3545; box-shadow: 0 4px 0 #c82333; }
    .btn-stop:active { transform: translateY(4px); box-shadow: none; }

    .status { margin-top: 10px; font-style: italic; color: #666; font-size: 0.9em; }
    
    /* Animation trạng thái đang chạy */
    .running-dot { height: 10px; width: 10px; background-color: #28a745; border-radius: 50%; display: inline-block; animation: blink 1s infinite; }
    @keyframes blink { 0% { opacity: 1; } 50% { opacity: 0.3; } 100% { opacity: 1; } }
  </style>
</head>
<body>

  <div class="container">
    <h2>🤖 Điều Khiển Tự Động</h2>

    <div class="card">
      <div class="sensor-row">
        <div class="val-box temp">🌡️ <span id="temp">--</span> °C</div>
        <div class="val-box hum">💧 <span id="hum">--</span> %</div>
      </div>
    </div>

    <div class="card">
      <label style="display:block; margin-bottom:10px; font-weight:bold;">Nhập góc quay (0-180):</label>
      <input type="number" id="angleInput" placeholder="VD: 90" value="90" min="0" max="180">
      
      <div class="btn-group">
        <button class="btn-start" onclick="controlLoop(true)">CHẠY LIÊN TỤC</button>
        <button class="btn-stop" onclick="controlLoop(false)">DỪNG LẠI</button>
      </div>
      
      <div id="status-msg" class="status">Đang chờ lệnh...</div>
    </div>
  </div>

  <script>
    // 1. Cập nhật cảm biến (1 giây/lần)
    setInterval(() => {
      fetch("/readDHT").then(r => r.json()).then(data => {
        document.getElementById("temp").innerText = data.temp;
        document.getElementById("hum").innerText = data.hum;
      });
    }, 1000);

    // 2. Gửi lệnh chạy/dừng
    function controlLoop(run) {
      let msg = document.getElementById("status-msg");
      let angle = document.getElementById("angleInput").value;

      if(run) {
        // Gửi lệnh BẮT ĐẦU kèm góc
        fetch("/setLoop?run=1&angle=" + angle).then(r => {
          msg.innerHTML = "<span class='running-dot'></span> Đang chạy: 0 ↔ " + angle + "°";
        });
      } else {
        // Gửi lệnh DỪNG
        fetch("/setLoop?run=0").then(r => {
          msg.innerText = "⛔ Đã dừng servo về 0°";
        });
      }
    }
  </script>
</body>
</html>
)=====";

// ================= HÀM XỬ LÝ =================

void handleReadDHT() {
  String json = "{";
  json += "\"temp\":\"" + String(temperature, 1) + "\",";
  json += "\"hum\":\"" + String(humidity, 0) + "\"";
  json += "}";
  server.send(200, "application/json", json);
}

void handleSetLoop() {
  if (server.hasArg("run")) {
    int r = server.arg("run").toInt();
    
    if (r == 1) {
      // Bật chế độ chạy
      isRunning = true;
      if (server.hasArg("angle")) {
        targetAngle = server.arg("angle").toInt();
        targetAngle = constrain(targetAngle, 0, 180);
      }
      server.send(200, "text/plain", "Start");
    } else {
      // Tắt chế độ chạy
      isRunning = false;
      myServo.write(0); // Về vị trí 0 ngay lập tức
      server.send(200, "text/plain", "Stop");
    }
  } else {
    server.send(400, "text/plain", "Bad Request");
  }
}

// ================= SETUP =================
void setup() {
  Serial.begin(115200);
  dht.begin();
  myServo.attach(SERVO_PIN, 500, 2500);
  myServo.write(0);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500); Serial.print(".");
  }
  Serial.println("\nIP: " + WiFi.localIP().toString());

  server.on("/", HTTP_GET, []() { server.send(200, "text/html", index_html); });
  server.on("/readDHT", HTTP_GET, handleReadDHT);
  server.on("/setLoop", HTTP_GET, handleSetLoop);

  server.begin();
}

// ================= LOOP =================
void loop() {
  server.handleClient();
  unsigned long currentMillis = millis();

  // 1. ĐỌC CẢM BIẾN (Mỗi 1 giây)
  if (currentMillis - lastSensorRead >= sensorInterval) {
    lastSensorRead = currentMillis;
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    if (!isnan(t) && !isnan(h)) {
      temperature = t;
      humidity = h;
    }
  }

  // 2. XỬ LÝ SERVO CHẠY LIÊN TỤC (Non-blocking)
  if (isRunning) {
    // Kiểm tra đã đến lúc đảo chiều chưa
    if (currentMillis - lastServoMove >= servoSpeed) {
      lastServoMove = currentMillis; // Lưu thời điểm hiện tại
      
      if (servoState) {
        // Nếu đang ở góc Target -> Về 0
        myServo.write(0);
        servoState = false; 
      } else {
        // Nếu đang ở 0 -> Lên góc Target
        myServo.write(targetAngle);
        servoState = true;
      }
    }
  }
}
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <Servo.h>

// ================= THÔNG TIN WIFI =================
const char* ssid = "Thỏ";
const char* password = "15072005";

// ================= CẤU HÌNH CHÂN =================
#define GAS_PIN A0        // Chân Analog đọc cảm biến Gas
#define SERVO_PIN D1      // Chân điều khiển Servo

// ================= BIẾN TOÀN CỤC =================
Servo myServo;
ESP8266WebServer server(80);

// Biến cảm biến
int gasValue = 0;

// Biến điều khiển Servo
int targetAngle = 90;       // Góc đích muốn quay tới
bool isRunning = false;     // Trạng thái: Đang chạy lặp hay Dừng
bool servoState = false;    // false = ở 0 độ, true = ở targetAngle
unsigned long lastServoMove = 0;
const int servoSpeed = 600; // Tốc độ đảo chiều (ms)

// Thời gian cập nhật cảm biến
unsigned long lastSensorRead = 0;
const long sensorInterval = 500; // Cập nhật mỗi 0.5 giây

// ================= GIAO DIỆN WEB =================
const char index_html[] PROGMEM = R"=====(
<!DOCTYPE html>
<html lang="vi">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Gas Detector & Servo</title>
  <style>
    body { font-family: 'Segoe UI', sans-serif; background-color: #f0f2f5; text-align: center; margin: 0; padding: 20px; color: #333; }
    .container { max-width: 450px; margin: 0 auto; }
    
    .card { background: white; padding: 25px; border-radius: 15px; box-shadow: 0 8px 16px rgba(0,0,0,0.1); margin-bottom: 25px; transition: transform 0.2s; }
    .card:hover { transform: translateY(-2px); }
    
    /* Hiển thị cảm biến Gas */
    .gas-box { 
      padding: 20px; border-radius: 12px; color: white; 
      background: linear-gradient(135deg, #11998e, #38ef7d); /* Mặc định màu xanh */
      transition: background 0.5s;
    }
    .gas-icon { font-size: 3em; margin-bottom: 5px; }
    .gas-val { font-size: 2.5em; font-weight: bold; }
    .gas-unit { font-size: 1em; opacity: 0.8; }
    
    /* Trạng thái cảnh báo (được JS thêm vào khi gas cao) */
    .danger-mode {
      background: linear-gradient(135deg, #cb2d3e, #ef473a) !important; /* Màu đỏ */
      animation: pulse 1s infinite;
    }
    
    @keyframes pulse { 0% { opacity: 1; } 50% { opacity: 0.8; } 100% { opacity: 1; } }

    /* Điều khiển Servo */
    label { font-weight: 600; display: block; margin-bottom: 10px; color: #555; }
    input[type=number] { padding: 12px; width: 60%; border: 2px solid #ddd; border-radius: 8px; font-size: 18px; text-align: center; outline: none; }
    input[type=number]:focus { border-color: #007bff; }

    .btn-group { display: flex; gap: 10px; margin-top: 20px; }
    button { flex: 1; padding: 15px; border: none; border-radius: 8px; font-size: 16px; font-weight: bold; cursor: pointer; color: white; transition: 0.2s; }
    
    .btn-start { background-color: #28a745; box-shadow: 0 4px 0 #218838; }
    .btn-start:active { transform: translateY(4px); box-shadow: none; }
    
    .btn-stop { background-color: #dc3545; box-shadow: 0 4px 0 #c82333; }
    .btn-stop:active { transform: translateY(4px); box-shadow: none; }

    .status-text { margin-top: 15px; font-style: italic; color: #777; font-size: 0.9em; }
  </style>
</head>
<body>

  <div class="container">
    <h2>☣️ Hệ Thống Giám Sát Khí Gas</h2>

    <div class="card">
      <div id="gas-display" class="gas-box">
        <div class="gas-icon">♨️</div>
        <div>
          <span class="gas-val" id="gas">--</span>
          <span class="gas-unit">PPM (Analog)</span>
        </div>
        <div id="gas-status" style="margin-top:10px; font-size:0.9em;">Không khí an toàn</div>
      </div>
    </div>

    <div class="card">
      <label>Nhập góc mở Servo (0-180):</label>
      <input type="number" id="angleInput" value="90" min="0" max="180">
      
      <div class="btn-group">
        <button class="btn-start" onclick="controlLoop(true)">CHẠY LIÊN TỤC</button>
        <button class="btn-stop" onclick="controlLoop(false)">DỪNG LẠI</button>
      </div>
      
      <div id="status-msg" class="status-text">Đang chờ lệnh...</div>
    </div>
  </div>

  <script>
    // 1. Cập nhật cảm biến Gas
    setInterval(() => {
      fetch("/readGas").then(r => r.json()).then(data => {
        let val = parseInt(data.val);
        document.getElementById("gas").innerText = val;
        
        // Logic đổi màu cảnh báo
        let box = document.getElementById("gas-display");
        let status = document.getElementById("gas-status");
        
        if (val >= 300) { // Ngưỡng cảnh báo (tự chỉnh tùy cảm biến)
          box.classList.add("danger-mode");
          status.innerText = "⚠️ CẢNH BÁO: PHÁT HIỆN KHÍ GAS!";
        } else {
          box.classList.remove("danger-mode");
          status.innerText = "✅ Không khí an toàn";
        }
      });
    }, 500); // Cập nhật 0.5s/lần

    // 2. Gửi lệnh Servo
    function controlLoop(run) {
      let msg = document.getElementById("status-msg");
      let angle = document.getElementById("angleInput").value;

      if(run) {
        fetch("/setLoop?run=1&angle=" + angle).then(r => {
          msg.innerHTML = "🔄 Đang chạy lặp: 0 ↔ " + angle + "°";
          msg.style.color = "#28a745";
        });
      } else {
        fetch("/setLoop?run=0").then(r => {
          msg.innerText = "⛔ Đã dừng servo về 0°";
          msg.style.color = "#dc3545";
        });
      }
    }
  </script>
</body>
</html>
)=====";

// ================= HÀM XỬ LÝ =================

void handleReadGas() {
  String json = "{";
  json += "\"val\":\"" + String(gasValue) + "\"";
  json += "}";
  server.send(200, "application/json", json);
}

void handleSetLoop() {
  if (server.hasArg("run")) {
    int r = server.arg("run").toInt();
    
    if (r == 1) {
      isRunning = true;
      if (server.hasArg("angle")) {
        targetAngle = server.arg("angle").toInt();
        targetAngle = constrain(targetAngle, 0, 180);
      }
      server.send(200, "text/plain", "Start");
    } else {
      isRunning = false;
      myServo.write(0);
      server.send(200, "text/plain", "Stop");
    }
  } else {
    server.send(400, "text/plain", "Bad Request");
  }
}

// ================= SETUP =================
void setup() {
  Serial.begin(115200);
  
  // Cấu hình Servo với dải xung rộng (để quay đủ 180 độ)
  myServo.attach(SERVO_PIN, 500, 2500); 
  myServo.write(0);

  // Cấu hình chân Gas
  pinMode(GAS_PIN, INPUT);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500); 
    Serial.print(".");
  }
  Serial.println("\nIP: " + WiFi.localIP().toString());

  server.on("/", HTTP_GET, []() { server.send(200, "text/html", index_html); });
  server.on("/readGas", HTTP_GET, handleReadGas);
  server.on("/setLoop", HTTP_GET, handleSetLoop);

  server.begin();
}

// ================= LOOP =================
void loop() {
  server.handleClient();
  unsigned long currentMillis = millis();

  // 1. ĐỌC CẢM BIẾN (Liên tục cập nhật giá trị)
  if (currentMillis - lastSensorRead >= sensorInterval) {
    lastSensorRead = currentMillis;
    gasValue = analogRead(GAS_PIN); // Đọc giá trị Analog (0 - 1024)
  }

  // 2. XỬ LÝ SERVO CHẠY VÒNG LẶP
  if (isRunning) {
    if (currentMillis - lastServoMove >= servoSpeed) {
      lastServoMove = currentMillis;
      
      if (servoState) {
        myServo.write(0); // Về 0
        servoState = false; 
      } else {
        myServo.write(targetAngle); // Lên góc cài đặt
        servoState = true;
      }
    }
  }
}
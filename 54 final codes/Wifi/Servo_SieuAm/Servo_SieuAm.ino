//Cách lắp:
// Siêu âm: Trig - D6, Echo - D5
// Lưu ý: VCC - 5V; 3.3V KHÔNG ĐỦ
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <Servo.h>

// ================= THÔNG TIN WIFI =================
const char* ssid = "Thỏ";
const char* password = "15072005";

// ================= CẤU HÌNH CHÂN =================
#define TRIG_PIN D6       // Chân phát sóng siêu âm
#define ECHO_PIN D5       // Chân thu sóng siêu âm
#define SERVO_PIN D1      // Chân điều khiển Servo

// ================= BIẾN TOÀN CỤC =================
Servo myServo;
ESP8266WebServer server(80);

// --- Biến cho Cảm biến ---
long duration;
int distance = 0;
unsigned long lastSensorRead = 0;
const long sensorInterval = 250; // Đọc cảm biến mỗi 250ms

// --- Biến cho Servo ---
int targetAngle = 90;       // Góc người dùng nhập
bool isRunning = false;     // Trạng thái chạy vòng lặp
bool servoState = false;    // Trạng thái đảo chiều (0 hoặc Target)
unsigned long lastServoMove = 0;
const int servoSpeed = 600; // Tốc độ servo đảo chiều (ms)

// ================= GIAO DIỆN WEB (HTML/CSS/JS) =================
const char index_html[] PROGMEM = R"=====(
<!DOCTYPE html>
<html lang="vi">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Sonar Monitor & Servo Control</title>
  <style>
    body { font-family: 'Consolas', sans-serif; background-color: #0d1117; text-align: center; color: #c9d1d9; margin: 0; padding: 20px; }
    .container { max-width: 450px; margin: 0 auto; }
    
    .card { background: #161b22; padding: 25px; border-radius: 10px; border: 1px solid #30363d; margin-bottom: 25px; box-shadow: 0 4px 10px rgba(0,0,0,0.5); }
    
    /* === PHẦN HIỂN THỊ CẢM BIẾN === */
    .sonar-display {
      font-size: 4em; font-weight: bold; color: #58a6ff;
      text-shadow: 0 0 10px rgba(88, 166, 255, 0.5);
    }
    .unit { font-size: 0.3em; color: #8b949e; }
    .radar-line { height: 2px; background: #58a6ff; width: 0%; margin: 10px auto; transition: width 0.3s; box-shadow: 0 0 5px #58a6ff; }
    
    /* === PHẦN ĐIỀU KHIỂN SERVO === */
    label { display: block; margin-bottom: 10px; color: #8b949e; font-weight: bold; }
    input[type=number] { 
      padding: 12px; width: 60%; background: #0d1117; border: 1px solid #30363d; 
      color: #c9d1d9; border-radius: 6px; font-size: 18px; text-align: center; outline: none; 
    }
    input[type=number]:focus { border-color: #58a6ff; }

    .btn-group { display: flex; gap: 10px; margin-top: 20px; }
    button { flex: 1; padding: 15px; border: none; border-radius: 6px; font-size: 14px; font-weight: bold; cursor: pointer; color: white; transition: 0.2s; text-transform: uppercase; }
    
    .btn-start { background-color: #238636; } /* Xanh lá */
    .btn-start:hover { background-color: #2ea043; }
    
    .btn-stop { background-color: #da3633; } /* Đỏ */
    .btn-stop:hover { background-color: #f85149; }

    .status-text { margin-top: 15px; font-size: 0.9em; color: #8b949e; }
  </style>
</head>
<body>

  <div class="container">
    <h2 style="color:#58a6ff; border-bottom: 1px solid #30363d; padding-bottom: 10px;">SYSTEM MONITOR</h2>

    <div class="card">
      <div style="font-size:0.9em; text-transform:uppercase; letter-spacing:1px; margin-bottom:10px;">Khoảng cách đo được</div>
      <div class="sonar-display" id="dist">--<span class="unit">cm</span></div>
      <div class="radar-line" id="bar"></div>
      <div id="warn-msg" style="margin-top:10px; color:#8b949e; font-size:0.8em;">Đang quét...</div>
    </div>

    <div class="card">
      <label>NHẬP GÓC QUAY SERVO (0-180)</label>
      <input type="number" id="angleInput" value="90" min="0" max="180">
      
      <div class="btn-group">
        <button class="btn-start" onclick="controlLoop(true)">CHẠY LOOP</button>
        <button class="btn-stop" onclick="controlLoop(false)">DỪNG LẠI</button>
      </div>
      
      <div id="servo-status" class="status-text">Servo đang tắt</div>
    </div>
  </div>

  <script>
    // 1. CẬP NHẬT CẢM BIẾN (Chỉ hiển thị)
    setInterval(() => {
      fetch("/readDist").then(r => r.json()).then(data => {
        let d = parseInt(data.val);
        document.getElementById("dist").innerHTML = d + '<span class="unit">cm</span>';
        
        // Hiệu ứng thanh ngang
        let percent = Math.min(d, 100); // Max 100cm cho thanh hiển thị
        document.getElementById("bar").style.width = percent + "%";
        
        // Tin nhắn trạng thái (Chỉ hiển thị, không gửi lệnh servo)
        let msg = document.getElementById("warn-msg");
        if(d < 10 && d > 0) {
          msg.innerText = "⚠️ CẢNH BÁO: VẬT CẢN GẦN";
          msg.style.color = "#da3633";
        } else {
          msg.innerText = "Khu vực an toàn";
          msg.style.color = "#238636";
        }
      });
    }, 250);

    // 2. ĐIỀU KHIỂN SERVO (Thủ công)
    function controlLoop(run) {
      let angle = document.getElementById("angleInput").value;
      let status = document.getElementById("servo-status");

      if(run) {
        fetch("/setLoop?run=1&angle=" + angle).then(r => {
          status.innerText = "▶️ Đang chạy: 0 ↔ " + angle + "°";
          status.style.color = "#58a6ff";
        });
      } else {
        fetch("/setLoop?run=0").then(r => {
          status.innerText = "⏹️ Đã dừng Servo về 0°";
          status.style.color = "#8b949e";
        });
      }
    }
  </script>
</body>
</html>
)=====";

// ================= HÀM XỬ LÝ SERVER =================

// Trả về giá trị khoảng cách JSON
void handleReadDist() {
  String json = "{";
  json += "\"val\":\"" + String(distance) + "\"";
  json += "}";
  server.send(200, "application/json", json);
}

// Nhận lệnh điều khiển Servo
void handleSetLoop() {
  if (server.hasArg("run")) {
    int r = server.arg("run").toInt();
    if (r == 1) {
      isRunning = true;
      if (server.hasArg("angle")) {
        targetAngle = server.arg("angle").toInt();
        targetAngle = constrain(targetAngle, 0, 180);
      }
    } else {
      isRunning = false;
      myServo.write(0); // Về 0 khi dừng
    }
    server.send(200, "text/plain", "OK");
  }
}

// ================= SETUP =================
void setup() {
  Serial.begin(115200);

  // 1. Cấu hình Servo
  myServo.attach(SERVO_PIN, 500, 2500); // Dải xung rộng cho Servo quay đủ 180 độ
  myServo.write(0);

  // 2. Cấu hình Cảm biến siêu âm
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  // 3. Kết nối Wifi
  WiFi.begin(ssid, password);
  Serial.print("Connecting");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500); Serial.print(".");
  }
  Serial.println("\nIP: " + WiFi.localIP().toString());

  // 4. Server Routes
  server.on("/", HTTP_GET, []() { server.send(200, "text/html", index_html); });
  server.on("/readDist", HTTP_GET, handleReadDist);
  server.on("/setLoop", HTTP_GET, handleSetLoop);

  server.begin();
}

// ================= LOOP =================
void loop() {
  server.handleClient();
  unsigned long currentMillis = millis();

  // --- TASK 1: ĐỌC CẢM BIẾN (Chỉ đọc, không điều khiển Servo) ---
  if (currentMillis - lastSensorRead >= sensorInterval) {
    lastSensorRead = currentMillis;
    
    // Phát xung Trigger
    digitalWrite(TRIG_PIN, LOW);
    delayMicroseconds(2);
    digitalWrite(TRIG_PIN, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG_PIN, LOW);
    
    // Đọc Echo (Timeout 30ms để tránh treo Servo)
    duration = pulseIn(ECHO_PIN, HIGH, 30000);
    
    if (duration == 0) {
      distance = 0; // Không thấy gì hoặc quá xa
    } else {
      distance = duration * 0.034 / 2;
    }
    // Serial.println(distance); // Debug nếu cần
  }

  // --- TASK 2: ĐIỀU KHIỂN SERVO (Chạy độc lập dựa vào biến isRunning) ---
  if (isRunning) {
    if (currentMillis - lastServoMove >= servoSpeed) {
      lastServoMove = currentMillis;
      
      // Đảo trạng thái
      if (servoState) {
        myServo.write(0); // Về 0
        servoState = false;
      } else {
        myServo.write(targetAngle); // Lên góc nhập
        servoState = true;
      }
    }
  }
}
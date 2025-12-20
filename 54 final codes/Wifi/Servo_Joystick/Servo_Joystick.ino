#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <Servo.h>

// ================= THÔNG TIN WIFI =================
const char* ssid = "Thỏ";
const char* password = "15072005";

// ================= CẤU HÌNH CHÂN =================
#define JOY_X_PIN A0      // Chân Analog đọc trục X
#define JOY_SW_PIN D2     // Chân Digital đọc nút bấm (SW)
#define SERVO_PIN D1      // Chân Servo

// ================= BIẾN TOÀN CỤC =================
Servo myServo;
ESP8266WebServer server(80);

// Biến Joystick
int joyValX = 0;
int btnState = 1; // 1 = Thả, 0 = Bấm (do dùng INPUT_PULLUP)

// Biến Servo
int targetAngle = 90;       
bool isRunning = false;     
bool servoState = false;    
unsigned long lastServoMove = 0;
const int servoSpeed = 600; 

// Thời gian cập nhật
unsigned long lastSensorRead = 0;
const long sensorInterval = 100; // Cập nhật nhanh (0.1s) để bắt nút bấm nhạy hơn

// ================= GIAO DIỆN WEB =================
const char index_html[] PROGMEM = R"=====(
<!DOCTYPE html>
<html lang="vi">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Joystick & Button Monitor</title>
  <style>
    body { font-family: 'Segoe UI', sans-serif; background-color: #e8eaf6; text-align: center; margin: 0; padding: 20px; color: #333; }
    .container { max-width: 450px; margin: 0 auto; }
    
    .card { background: white; padding: 20px; border-radius: 15px; box-shadow: 0 4px 15px rgba(0,0,0,0.1); margin-bottom: 20px; }
    
    /* Layout hiển thị Joystick */
    .monitor-row { display: flex; justify-content: space-between; gap: 10px; }
    
    .box { flex: 1; padding: 15px; border-radius: 12px; color: white; display: flex; flex-direction: column; align-items: center; justify-content: center; }
    
    /* Box Trục X */
    .axis-box { background: linear-gradient(135deg, #667eea, #764ba2); }
    .val-text { font-size: 1.8em; font-weight: bold; }
    .dir-text { font-size: 0.9em; background: rgba(0,0,0,0.2); padding: 2px 10px; border-radius: 10px; margin-top: 5px; }

    /* Box Nút Bấm */
    .btn-box { background-color: #bdc3c7; transition: all 0.2s; border: 2px solid #95a5a6; }
    .btn-circle { width: 50px; height: 50px; border-radius: 50%; background: #ecf0f1; border: 4px solid #7f8c8d; margin-bottom: 5px; box-shadow: inset 0 0 10px rgba(0,0,0,0.2); transition: all 0.1s; }
    
    /* Hiệu ứng khi bấm */
    .pressed { 
      background: linear-gradient(135deg, #ff416c, #ff4b2b) !important; /* Màu đỏ cam */
      border-color: #c0392b !important;
      transform: scale(0.95);
    }
    .pressed .btn-circle {
      background: #ffcccc; border-color: white; box-shadow: 0 0 15px white;
    }

    /* Servo Control */
    input[type=number] { padding: 10px; width: 60%; border-radius: 5px; border: 1px solid #ccc; font-size: 16px; text-align: center; }
    button { width: 100%; padding: 12px; margin-top: 10px; border: none; border-radius: 5px; color: white; font-weight: bold; cursor: pointer; }
    .btn-run { background-color: #27ae60; }
    .btn-stop { background-color: #c0392b; }

  </style>
</head>
<body>

  <div class="container">
    <h2>🎮 Joystick Controller</h2>

    <div class="card">
      <div class="monitor-row">
        
        <div class="box axis-box">
          <div style="font-size:2em;">↔️</div>
          <div class="val-text" id="joyVal">--</div>
          <div class="dir-text" id="joyDir">--</div>
        </div>

        <div class="box btn-box" id="swBox">
          <div class="btn-circle"></div>
          <div id="swText" style="font-weight:bold; color:#555;">THẢ</div>
        </div>

      </div>
    </div>

    <div class="card">
      <h3 style="margin-top:0">🔄 Servo Loop</h3>
      <input type="number" id="angle" value="90" placeholder="Góc (0-180)">
      <button class="btn-run" onclick="setLoop(1)">CHẠY LIÊN TỤC</button>
      <button class="btn-stop" onclick="setLoop(0)">DỪNG LẠI</button>
      <p id="msg" style="color:#888; font-size:0.8em; margin-bottom:0; margin-top:10px;"></p>
    </div>
  </div>

  <script>
    setInterval(() => {
      fetch("/readData").then(r => r.json()).then(data => {
        // 1. Cập nhật Trục X
        let x = parseInt(data.x);
        document.getElementById("joyVal").innerText = x;
        
        let dir = "GIỮA";
        if (x < 300) dir = "TRÁI ⬅️";
        if (x > 700) dir = "PHẢI ➡️";
        document.getElementById("joyDir").innerText = dir;

        // 2. Cập nhật Nút Bấm SW
        let sw = parseInt(data.sw);
        let swBox = document.getElementById("swBox");
        let swText = document.getElementById("swText");

        // sw = 0 là đang bấm (INPUT_PULLUP)
        if (sw === 0) {
          swBox.classList.add("pressed");
          swText.innerText = "ĐANG BẤM!";
          swText.style.color = "white";
        } else {
          swBox.classList.remove("pressed");
          swText.innerText = "THẢ";
          swText.style.color = "#555";
        }
      });
    }, 150); // Cập nhật mỗi 150ms

    function setLoop(run) {
      let angle = document.getElementById("angle").value;
      let url = "/setLoop?run=" + run + "&angle=" + angle;
      fetch(url).then(r => {
        document.getElementById("msg").innerText = run ? "Đang chạy..." : "Đã dừng.";
      });
    }
  </script>
</body>
</html>
)=====";

// ================= HÀM XỬ LÝ =================
void handleReadData() {
  // Đọc dữ liệu
  joyValX = analogRead(JOY_X_PIN);
  btnState = digitalRead(JOY_SW_PIN); // 0 = Bấm, 1 = Thả

  String json = "{";
  json += "\"x\":\"" + String(joyValX) + "\",";
  json += "\"sw\":\"" + String(btnState) + "\"";
  json += "}";
  server.send(200, "application/json", json);
}

void handleSetLoop() {
  if (server.hasArg("run")) {
    int r = server.arg("run").toInt();
    if (r == 1) {
      isRunning = true;
      if (server.hasArg("angle")) targetAngle = constrain(server.arg("angle").toInt(), 0, 180);
    } else {
      isRunning = false;
      myServo.write(0);
    }
    server.send(200, "text/plain", "OK");
  }
}

// ================= SETUP =================
void setup() {
  Serial.begin(115200);

  // Cấu hình chân
  pinMode(JOY_SW_PIN, INPUT_PULLUP); // Quan trọng: Kéo điện trở lên cho nút nhấn
  // Chân A0 tự động là Input, không cần pinMode

  // Servo
  myServo.attach(SERVO_PIN, 500, 2500);
  myServo.write(0);

  // Wifi
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println("\nIP: " + WiFi.localIP().toString());

  // Server Route
  server.on("/", HTTP_GET, []() { server.send(200, "text/html", index_html); });
  server.on("/readData", HTTP_GET, handleReadData);
  server.on("/setLoop", HTTP_GET, handleSetLoop);

  server.begin();
}

// ================= LOOP =================
void loop() {
  server.handleClient();
  unsigned long currentMillis = millis();

  // Servo Loop (Chạy nền)
  if (isRunning) {
    if (currentMillis - lastServoMove >= servoSpeed) {
      lastServoMove = currentMillis;
      servoState = !servoState;
      myServo.write(servoState ? targetAngle : 0);
    }
  }
}
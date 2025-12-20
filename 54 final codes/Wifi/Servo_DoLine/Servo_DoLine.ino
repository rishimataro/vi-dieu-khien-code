//Cách lắp:
//Dò line: D0 - D5, A0 - A0
// 
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <Servo.h>

// ================= THÔNG TIN WIFI =================
const char* ssid = "Thỏ";          // Tên Wifi
const char* password = "15072005"; // Mật khẩu Wifi

// ================= CẤU HÌNH CHÂN (PIN) =================
const int Servo_Pin = D1;     // Chân Servo
#define LINE_A0_PIN A0        // Vẫn giữ để hiển thị tham khảo (nếu muốn)
#define LINE_D0_PIN D5        // Chân Digital (QUAN TRỌNG NHẤT)

// ================= BIẾN TOÀN CỤC =================
Servo myservo;
ESP8266WebServer server(80);

int angle = 0;              // Góc quay hiện tại
bool servoState = false;    // Trạng thái đảo chiều
bool servoRun = true;       // Biến cho phép Servo chạy
unsigned long previousMillis = 0;
const long interval = 500;  // Tốc độ Servo (ms)

// ================= GIAO DIỆN WEB (HTML/CSS/JS) =================
const char index_html[] PROGMEM = R"=====(
<!DOCTYPE html>
<html lang="vi">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>ESP8266 Sensor Monitor</title>
  <style>
    body { font-family: 'Segoe UI', sans-serif; background-color: #f4f4f9; text-align: center; padding: 20px; }
    .card { background: white; max-width: 400px; margin: 0 auto 20px; padding: 20px; border-radius: 10px; box-shadow: 0 4px 8px rgba(0,0,0,0.1); }
    
    /* Box trạng thái */
    #status-box { padding: 20px; border-radius: 8px; font-weight: bold; font-size: 1.5em; border: 2px solid #ccc; }
    
    /* Màu sắc trạng thái */
    .status-black { background-color: #222; color: #fff; border-color: #000; }
    .status-white { background-color: #fff; color: #222; border-color: #f1c40f; }

    .data-row { display: flex; justify-content: space-between; margin: 10px 0; border-bottom: 1px solid #eee; padding: 5px 0; }
    .val { font-weight: bold; color: #007bff; }
    
    button { padding: 10px 20px; border: none; border-radius: 5px; cursor: pointer; color: white; font-weight: bold; margin: 5px; }
    .btn-run { background-color: #28a745; }
    .btn-stop { background-color: #dc3545; }
  </style>
</head>
<body>

  <h2>Hệ thống Giám Sát Line (D0 Mode)</h2>

  <div class="card">
    <h3>Trạng thái Cảm Biến</h3>
    
    <div id="status-box" class="status-white">Đang tải...</div>
    
    <p style="font-size:0.9em; color:#666; margin-top:5px;">
      <span id="reflection-text">--</span>
    </p>
    
    <div class="data-row">
      <span>Tín hiệu D0:</span>
      <span id="d0" class="val">--</span>
    </div>
    <div class="data-row">
      <span>Tín hiệu A0:</span>
      <span id="a0" class="val" style="color:#888">--</span>
    </div>
  </div>

  <div class="card">
    <h3>Điều khiển Servo</h3>
    <input type="number" id="angle" placeholder="0-180" value="90" style="padding:10px; width:60px;">
    <br><br>
    <button class="btn-run" onclick="controlServo(true)">CHẠY</button>
    <button class="btn-stop" onclick="controlServo(false)">DỪNG</button>
    <p id="servo-msg" style="color:#888; font-size:0.8em; margin-top:10px;"></p>
  </div>

  <script>
    function updateSensor() {
      var x = new XMLHttpRequest();
      x.onreadystatechange = function() {
        if (this.readyState == 4 && this.status == 200) {
          var r = JSON.parse(this.responseText);
          
          document.getElementById('a0').innerHTML = r.a0;
          document.getElementById('d0').innerHTML = r.d0;
          
          var box = document.getElementById('status-box');
          var refText = document.getElementById('reflection-text');

          // LOGIC HIỂN THỊ DỰA TRÊN DỮ LIỆU TỪ ESP
          if(r.isBlack) { 
            // Nếu là Đen (isBlack = true)
            box.innerHTML = "LINE ĐEN";
            box.className = "status-black";
            refText.innerHTML = "Không có phản xạ (D0 = 1)";
          } else { 
            // Nếu là Trắng (isBlack = false)
            box.innerHTML = "LINE TRẮNG";
            box.className = "status-white";
            refText.innerHTML = "Có phản xạ (D0 = 0)";
          }
        }
      };
      x.open("GET", "/readSensor", true);
      x.send();
    }
    setInterval(updateSensor, 200); // Cập nhật nhanh hơn (200ms)

    function controlServo(run) {
      var a = document.getElementById('angle').value;
      var url = run ? "/servoSet?angle=" + a : "/servoStop";
      var x = new XMLHttpRequest();
      x.onreadystatechange = function() {
        if (this.readyState == 4 && this.status == 200) {
           document.getElementById('servo-msg').innerHTML = this.responseText;
        }
      };
      x.open("GET", url, true);
      x.send();
    }
  </script>
</body>
</html>
)=====";

// ================= XỬ LÝ LOGIC CẢM BIẾN (QUAN TRỌNG) =================
void handleReadSensor() {
  int a0 = analogRead(LINE_A0_PIN); // Đọc chơi cho vui
  int d0 = digitalRead(LINE_D0_PIN); // Đọc thật để xử lý
  
  // LOGIC BẠN YÊU CẦU:
  // 1. D0 = 1 (HIGH) -> Cảm biến không nhận được phản xạ -> MÀU ĐEN
  // 2. D0 = 0 (LOW)  -> Cảm biến nhận được phản xạ     -> MÀU TRẮNG
  
  bool isBlack = (d0 == 1); 

  String json = "{";
  json += "\"a0\":" + String(a0) + ",";
  json += "\"d0\":" + String(d0) + ",";
  json += "\"isBlack\":" + String(isBlack ? "true" : "false"); 
  json += "}";

  server.send(200, "application/json", json);
}

// ================= XỬ LÝ SERVO =================
void handleServoSet() {
  if (server.hasArg("angle")) {
    int a = server.arg("angle").toInt();
    if (a >= 0 && a <= 180) {
      angle = a;
      servoRun = true;
      server.send(200, "text/plain", "Servo chạy góc " + String(a));
    }
  }
}

void handleServoStop() {
  servoRun = false;
  server.send(200, "text/plain", "Servo đã dừng");
}

void handleRoot() {
  server.send(200, "text/html", index_html);
}

// ================= SETUP =================
void setup() {
  Serial.begin(115200);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500); Serial.print(".");
  }
  Serial.println("\nIP: " + WiFi.localIP().toString());

  myservo.attach(Servo_Pin, 500, 2400);
  myservo.write(0);

  pinMode(LINE_D0_PIN, INPUT); // Quan trọng: Đặt D5 làm đầu vào

  server.on("/", HTTP_GET, handleRoot);
  server.on("/readSensor", HTTP_GET, handleReadSensor);
  server.on("/servoSet", HTTP_GET, handleServoSet);
  server.on("/servoStop", HTTP_GET, handleServoStop);

  server.begin();
}

// ================= LOOP =================
void loop() {
  server.handleClient();

  if (servoRun) {
    unsigned long now = millis();
    if (now - previousMillis >= interval) {
      previousMillis = now;
      myservo.write(servoState ? 0 : angle);
      servoState = !servoState;
    }
  }
}
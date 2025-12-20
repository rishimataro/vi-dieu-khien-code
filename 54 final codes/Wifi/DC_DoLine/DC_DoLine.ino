#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

// ================= THÔNG TIN WIFI =================
const char* ssid = "Thỏ";
const char* password = "15072005";

// ================= CẤU HÌNH CHÂN =================
#define MOTOR_PIN1 D1      // Chân chiều 1
#define MOTOR_PIN2 D2      // Chân chiều 2
#define MOTOR_SPEED_PIN D4 // Chân tốc độ (PWM)
#define LINE_SENSOR_PIN D5 // Chân cảm biến Line

// ================= BIẾN TOÀN CỤC =================
ESP8266WebServer server(80);

// Trạng thái hệ thống
int currentSpeed = 0;       // 0 - 255
String currentDir = "STOP"; // FWD, REV, STOP
int sensorVal = 1;          // 1 = Đen/Không gian, 0 = Trắng

// ================= GIAO DIỆN WEB (HTML/CSS/JS) =================
const char index_html[] PROGMEM = R"=====(
<!DOCTYPE html>
<html lang="vi">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>DC Motor & Line Monitor</title>
  <style>
    body { font-family: 'Segoe UI', sans-serif; background-color: #121212; text-align: center; color: #e0e0e0; margin: 0; padding: 20px; }
    .container { max-width: 450px; margin: 0 auto; }
    
    .card { background: #1e1e1e; padding: 25px; border-radius: 12px; border: 1px solid #333; margin-bottom: 25px; box-shadow: 0 4px 15px rgba(0,0,0,0.5); }
    
    /* === CẢM BIẾN === */
    .sensor-box { 
      padding: 15px; border-radius: 8px; font-weight: bold; font-size: 1.5em; 
      transition: all 0.3s; border: 2px solid #555;
    }
    .is-black { background-color: #000; color: #fff; border-color: #333; box-shadow: 0 0 10px #000; }
    .is-white { background-color: #fff; color: #000; border-color: #fff; box-shadow: 0 0 15px #fff; }

    /* === ĐIỀU KHIỂN MOTOR === */
    .control-label { margin-bottom: 10px; color: #90caf9; font-weight: bold; display: block; }
    
    /* Thanh trượt tốc độ */
    input[type=range] {
      -webkit-appearance: none; width: 100%; height: 10px; background: #333; border-radius: 5px; outline: none; margin: 20px 0;
    }
    input[type=range]::-webkit-slider-thumb {
      -webkit-appearance: none; width: 25px; height: 25px; border-radius: 50%; background: #42a5f5; cursor: pointer;
    }
    
    .speed-display { font-size: 1.2em; font-weight: bold; color: #42a5f5; }

    /* Nút bấm */
    .btn-group { display: flex; gap: 10px; margin-top: 10px; }
    button { flex: 1; padding: 15px; border: none; border-radius: 8px; font-size: 16px; font-weight: bold; cursor: pointer; color: white; transition: 0.2s; }
    
    .btn-fwd { background-color: #2e7d32; } /* Xanh lá */
    .btn-stop { background-color: #c62828; } /* Đỏ */
    .btn-rev { background-color: #fbc02d; color: black; } /* Vàng */
    
    button:hover { opacity: 0.8; transform: scale(1.02); }
    .active-btn { box-shadow: 0 0 10px inset rgba(0,0,0,0.5); border: 2px solid white; }

  </style>
</head>
<body>

  <div class="container">
    <h2 style="color:#42a5f5; border-bottom: 1px solid #333; padding-bottom: 10px;">MOTOR & SENSOR</h2>

    <div class="card">
      <div style="margin-bottom:10px; color:#aaa;">TRẠNG THÁI CẢM BIẾN</div>
      <div id="sensorBox" class="sensor-box is-black">--</div>
      <div id="sensorDesc" style="margin-top:10px; font-size:0.9em; font-style:italic;">Đang tải...</div>
    </div>

    <div class="card">
      <label class="control-label">ĐIỀU KHIỂN TỐC ĐỘ: <span id="spdVal" class="speed-display">0</span></label>
      <input type="range" id="slider" min="0" max="255" value="0" oninput="updateUI(this.value)" onchange="sendControl()">
      
      <div class="btn-group">
        <button id="btn-fwd" class="btn-fwd" onclick="setDir('FWD')">THUẬN</button>
        <button id="btn-stop" class="btn-stop" onclick="setDir('STOP')">DỪNG</button>
        <button id="btn-rev" class="btn-rev" onclick="setDir('REV')">NGHỊCH</button>
      </div>
    </div>
  </div>

  <script>
    let currentDir = "STOP";

    // 1. CẬP NHẬT CẢM BIẾN (Liên tục)
    setInterval(() => {
      fetch("/readSensor").then(r => r.json()).then(data => {
        let val = parseInt(data.val);
        let box = document.getElementById("sensorBox");
        let desc = document.getElementById("sensorDesc");

        // Logic: 1 = Đen/Không gian, 0 = Trắng
        if (val === 1) {
          box.innerText = "MÀU ĐEN / KHÔNG GIAN";
          box.className = "sensor-box is-black";
          desc.innerText = "Không có phản xạ (Mức High)";
        } else {
          box.innerText = "MÀU TRẮNG / CÓ VẬT";
          box.className = "sensor-box is-white";
          desc.innerText = "Có phản xạ (Mức Low)";
        }
      });
    }, 200);

    // 2. CẬP NHẬT GIAO DIỆN KHI KÉO THANH
    function updateUI(val) {
      document.getElementById("spdVal").innerText = val;
    }

    // 3. GỬI LỆNH ĐIỀU KHIỂN
    function setDir(dir) {
      currentDir = dir;
      // Reset style nút
      document.querySelectorAll("button").forEach(b => b.classList.remove("active-btn"));
      if(dir === 'FWD') document.getElementById("btn-fwd").classList.add("active-btn");
      if(dir === 'STOP') document.getElementById("btn-stop").classList.add("active-btn");
      if(dir === 'REV') document.getElementById("btn-rev").classList.add("active-btn");
      
      sendControl();
    }

    function sendControl() {
      let speed = document.getElementById("slider").value;
      
      // Nếu là STOP thì gửi speed=0
      if (currentDir === 'STOP') speed = 0;

      fetch("/setMotor?dir=" + currentDir + "&spd=" + speed).then(r => console.log("Sent"));
    }
  </script>
</body>
</html>
)=====";

// ================= HÀM XỬ LÝ SERVER =================

// Đọc cảm biến trả về JSON
void handleReadSensor() {
  sensorVal = digitalRead(LINE_SENSOR_PIN);
  // sensorVal = 1 (HIGH) -> Không phản xạ (Đen/Không gian)
  // sensorVal = 0 (LOW)  -> Có phản xạ (Trắng)
  
  String json = "{\"val\":\"" + String(sensorVal) + "\"}";
  server.send(200, "application/json", json);
}

// Điều khiển động cơ
void handleSetMotor() {
  if (server.hasArg("dir") && server.hasArg("spd")) {
    String dir = server.arg("dir");
    int spd = server.arg("spd").toInt();
    spd = constrain(spd, 0, 255);

    currentDir = dir;
    currentSpeed = spd;

    // Logic 3 chân (IN1, IN2, PWM)
    if (dir == "STOP") {
      digitalWrite(MOTOR_PIN1, LOW);
      digitalWrite(MOTOR_PIN2, LOW);
      analogWrite(MOTOR_SPEED_PIN, 0);
    } 
    else if (dir == "FWD") {
      digitalWrite(MOTOR_PIN1, HIGH);
      digitalWrite(MOTOR_PIN2, LOW);
      analogWrite(MOTOR_SPEED_PIN, spd);
    } 
    else if (dir == "REV") {
      digitalWrite(MOTOR_PIN1, LOW);
      digitalWrite(MOTOR_PIN2, HIGH);
      analogWrite(MOTOR_SPEED_PIN, spd);
    }

    server.send(200, "text/plain", "OK");
  } else {
    server.send(400, "text/plain", "Bad Request");
  }
}

// ================= SETUP =================
void setup() {
  Serial.begin(115200);

  // Cấu hình chân
  pinMode(MOTOR_PIN1, OUTPUT);
  pinMode(MOTOR_PIN2, OUTPUT);
  pinMode(MOTOR_SPEED_PIN, OUTPUT);
  pinMode(LINE_SENSOR_PIN, INPUT);

  // Trạng thái ban đầu: Dừng
  digitalWrite(MOTOR_PIN1, LOW);
  digitalWrite(MOTOR_PIN2, LOW);
  analogWrite(MOTOR_SPEED_PIN, 0);

  // Kết nối WiFi
  WiFi.begin(ssid, password);
  Serial.print("Connecting");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500); Serial.print(".");
  }
  Serial.println("\nIP: " + WiFi.localIP().toString());

  // Server Routes
  server.on("/", HTTP_GET, []() { server.send(200, "text/html", index_html); });
  server.on("/readSensor", HTTP_GET, handleReadSensor);
  server.on("/setMotor", HTTP_GET, handleSetMotor);

  server.begin();
}

// ================= LOOP =================
void loop() {
  server.handleClient();
  // Không cần code gì ở đây vì đã xử lý trong handleReadSensor và handleSetMotor
}
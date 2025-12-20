#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

// ================= THÔNG TIN WIFI =================
const char* ssid = "Thỏ";
const char* password = "15072005";

// ================= CẤU HÌNH CHÂN =================
#define JOY_X_PIN A0      // Chân Analog Joystick
#define JOY_KEY_PIN D5    // Chân Nút nhấn Joystick

#define IN1_PIN D1        // Chiều 1
#define IN2_PIN D2        // Chiều 2
#define SPEED_PIN D4      // Tốc độ (PWM)

// ================= BIẾN TOÀN CỤC =================
ESP8266WebServer server(80);

// Biến cảm biến
int joyVal = 0;
int keyState = 1; // 1 = Thả, 0 = Bấm

// Biến động cơ
String motorStateStr = "Đang dừng"; 
int currentSpeedVal = 0;            

// ================= GIAO DIỆN WEB (HTML/CSS/JS) =================
const char index_html[] PROGMEM = R"=====(
<!DOCTYPE html>
<html lang="vi">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Joystick Monitor & Motor</title>
  <style>
    body { font-family: 'Segoe UI', sans-serif; background-color: #121212; text-align: center; color: #e0e0e0; margin: 0; padding: 20px; }
    .container { max-width: 480px; margin: 0 auto; }
    
    .card { background: #1e1e1e; padding: 25px; border-radius: 15px; border: 1px solid #333; margin-bottom: 25px; box-shadow: 0 4px 15px rgba(0,0,0,0.5); }
    
    /* HIỂN THỊ JOYSTICK */
    .monitor-row { display: flex; justify-content: space-around; gap: 10px; }
    .joy-box { 
      flex: 1; padding: 15px; border-radius: 10px; color: #fff;
      display: flex; flex-direction: column; align-items: center; justify-content: center;
      background: #263238; border: 1px solid #37474f;
    }
    .val-text { font-size: 1.5em; font-weight: bold; color: #4fc3f7; }
    .label-text { font-size: 0.8em; color: #aaa; margin-bottom: 5px; }
    
    /* Nút bấm Joystick ảo */
    .virtual-btn {
      width: 40px; height: 40px; border-radius: 50%; border: 3px solid #555; background: #333;
      margin-top: 5px; transition: all 0.2s;
    }
    .pressed { background: #f44336; border-color: #ffcdd2; box-shadow: 0 0 10px #f44336; }

    /* ĐIỀU KHIỂN MOTOR */
    .status-text { font-size: 1.2em; margin-top: 5px; font-weight: bold; color: #aaa; transition: color 0.3s; }
    
    label { display: block; margin-bottom: 10px; color: #bdbdbd; font-weight: bold; }
    
    /* SLIDER */
    input[type=range] { -webkit-appearance: none; width: 100%; margin: 20px 0; background: transparent; }
    input[type=range]::-webkit-slider-runnable-track { width: 100%; height: 8px; cursor: pointer; background: #444; border-radius: 4px; }
    input[type=range]::-webkit-slider-thumb { -webkit-appearance: none; height: 24px; width: 24px; border-radius: 50%; background: #ffca28; cursor: pointer; margin-top: -8px; }
    .speed-display { font-size: 1.5em; color: #ffca28; font-weight: bold; font-family: monospace; }

    /* BUTTONS */
    .btn-group { display: flex; gap: 10px; margin-top: 20px; }
    button { flex: 1; padding: 15px; border: none; border-radius: 8px; font-size: 14px; font-weight: bold; cursor: pointer; color: white; transition: 0.2s; text-transform: uppercase; }
    
    .btn-fwd { background-color: #43a047; } 
    .btn-stop { background-color: #c62828; } 
    .btn-rev { background-color: #fbc02d; color: #000; } 
    
    button:hover { filter: brightness(1.1); transform: translateY(-2px); }
    .active { border: 2px solid white; box-shadow: 0 0 10px rgba(255,255,255,0.5); transform: scale(0.98); }

  </style>
</head>
<body>

  <div class="container">
    <h2 style="color:#ffca28; border-bottom: 1px solid #333; padding-bottom: 10px;">JOYSTICK & MOTOR</h2>

    <div class="card">
      <div style="margin-bottom:15px; color:#aaa; font-weight:bold;">GIÁ TRỊ JOYSTICK</div>
      <div class="monitor-row">
        <div class="joy-box">
          <div class="label-text">TRỤC X</div>
          <div class="val-text" id="joyVal">--</div>
          <div style="font-size:0.8em; color:#888; margin-top:5px;" id="joyDir">--</div>
        </div>
        <div class="joy-box">
          <div class="label-text">NÚT BẤM (KEY)</div>
          <div id="virtualKey" class="virtual-btn"></div>
          <div style="font-size:0.8em; color:#888; margin-top:5px;" id="keyText">THẢ</div>
        </div>
      </div>
    </div>

    <div class="card">
      <div style="margin-bottom:10px; color:#aaa;">TRẠNG THÁI MOTOR:</div>
      <div class="status-text" id="motorState">ĐÃ DỪNG</div>
      
      <div style="margin-top:25px;">
        <label>TỐC ĐỘ: <span class="speed-display" id="spdDisp">0</span></label>
        <input type="range" id="slider" min="0" max="255" value="0" oninput="onSliderChange(this.value)" onchange="sendData()">
      </div>
      
      <div class="btn-group">
        <button id="btnFwd" class="btn-fwd" onclick="setDirection(1)">THUẬN</button>
        <button id="btnStop" class="btn-stop" onclick="setDirection(0)">DỪNG</button>
        <button id="btnRev" class="btn-rev" onclick="setDirection(-1)">NGHỊCH</button>
      </div>
    </div>
  </div>

  <script>
    let currentDir = 0; // 0=Stop, 1=Thuận, -1=Nghịch

    // 1. CẬP NHẬT JOYSTICK (0.2s/lần)
    setInterval(() => {
      fetch("/readData").then(r => r.json()).then(data => {
        let x = parseInt(data.x);
        let k = parseInt(data.key);

        // Hiển thị số X
        document.getElementById("joyVal").innerText = x;
        
        // Hiển thị hướng gạt Joystick (cho vui mắt)
        let dirText = "Ở GIỮA";
        if (x < 300) dirText = "⬅️ TRÁI";
        if (x > 700) dirText = "PHẢI ➡️";
        document.getElementById("joyDir").innerText = dirText;

        // Hiển thị nút bấm
        let vKey = document.getElementById("virtualKey");
        let kText = document.getElementById("keyText");
        if (k === 0) { // Đang bấm (LOW)
          vKey.classList.add("pressed");
          kText.innerText = "ĐANG BẤM";
          kText.style.color = "#f44336";
        } else {
          vKey.classList.remove("pressed");
          kText.innerText = "THẢ";
          kText.style.color = "#888";
        }
      });
    }, 200);

    // 2. GIAO DIỆN MOTOR
    function onSliderChange(val) {
      document.getElementById("spdDisp").innerText = val;
    }

    function setDirection(dir) {
      currentDir = dir;
      // Highlight nút
      document.querySelectorAll("button").forEach(b => b.classList.remove("active"));
      if (dir === 1) document.getElementById("btnFwd").classList.add("active");
      if (dir === 0) document.getElementById("btnStop").classList.add("active");
      if (dir === -1) document.getElementById("btnRev").classList.add("active");
      
      sendData();
    }

    // 3. GỬI LỆNH ĐIỀU KHIỂN
    function sendData() {
      let speed = document.getElementById("slider").value;
      let finalVal = speed * currentDir; // Tính toán giá trị âm dương
      
      fetch("/setMotor?val=" + finalVal).then(r => r.json()).then(res => {
        let st = document.getElementById("motorState");
        st.innerText = res.state;
        
        if (finalVal > 0) st.style.color = "#43a047";
        else if (finalVal < 0) st.style.color = "#fbc02d";
        else st.style.color = "#ef5350";
      });
    }
  </script>
</body>
</html>
)=====";

// ================= HÀM XỬ LÝ SERVER =================

// Trả về dữ liệu Joystick
void handleReadData() {
  joyVal = analogRead(JOY_X_PIN);
  keyState = digitalRead(JOY_KEY_PIN); // 0 = Bấm, 1 = Thả

  String json = "{";
  json += "\"x\":\"" + String(joyVal) + "\",";
  json += "\"key\":\"" + String(keyState) + "\"";
  json += "}";
  server.send(200, "application/json", json);
}

// Xử lý lệnh Động cơ
void handleSetMotor() {
  if (server.hasArg("val")) {
    int inputVal = server.arg("val").toInt();
    inputVal = constrain(inputVal, -255, 255);
    currentSpeedVal = inputVal;
    
    int speedPWM = abs(inputVal);

    if (inputVal > 0) {
      digitalWrite(IN1_PIN, HIGH);
      digitalWrite(IN2_PIN, LOW);
      motorStateStr = "QUAY THUẬN ↻";
    } 
    else if (inputVal < 0) {
      digitalWrite(IN1_PIN, LOW);
      digitalWrite(IN2_PIN, HIGH);
      motorStateStr = "QUAY NGHỊCH ↺";
    } 
    else {
      digitalWrite(IN1_PIN, LOW);
      digitalWrite(IN2_PIN, LOW);
      motorStateStr = "ĐÃ DỪNG ⛔";
    }

    analogWrite(SPEED_PIN, speedPWM);

    String json = "{\"state\":\"" + motorStateStr + "\"}";
    server.send(200, "application/json", json);
  } else {
    server.send(400, "text/plain", "Error");
  }
}

// ================= SETUP =================
void setup() {
  Serial.begin(115200);

  // Cấu hình chân Motor
  pinMode(IN1_PIN, OUTPUT);
  pinMode(IN2_PIN, OUTPUT);
  pinMode(SPEED_PIN, OUTPUT);
  
  // Cấu hình chân Joystick
  // Chân A0 tự động là INPUT
  pinMode(JOY_KEY_PIN, INPUT_PULLUP); // Nút bấm cần trở kéo lên nội bộ

  // Mặc định tắt
  digitalWrite(IN1_PIN, LOW);
  digitalWrite(IN2_PIN, LOW);
  analogWrite(SPEED_PIN, 0);

  WiFi.begin(ssid, password);
  Serial.print("Connecting");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500); Serial.print(".");
  }
  Serial.println("\nIP: " + WiFi.localIP().toString());

  server.on("/", HTTP_GET, []() { server.send(200, "text/html", index_html); });
  server.on("/readData", HTTP_GET, handleReadData);
  server.on("/setMotor", HTTP_GET, handleSetMotor);

  server.begin();
}

// ================= LOOP =================
void loop() {
  server.handleClient();
  // Không cần thêm code, Server đã xử lý hết
}
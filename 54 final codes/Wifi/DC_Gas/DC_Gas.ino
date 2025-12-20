#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

// ================= THÔNG TIN WIFI =================
const char* ssid = "Thỏ";
const char* password = "15072005";

// ================= CẤU HÌNH CHÂN =================
#define GAS_PIN A0        // Cảm biến Khí Gas
#define IN1_PIN D1        // Chân chiều 1
#define IN2_PIN D2        // Chân chiều 2
#define SPEED_PIN D4      // Chân tốc độ (PWM)

// ================= BIẾN TOÀN CỤC =================
ESP8266WebServer server(80);

int gasValue = 0;
String motorStateStr = "Đang dừng"; 
int currentSpeedVal = 0;            

// ================= GIAO DIỆN WEB (HTML/CSS/JS) =================
const char index_html[] PROGMEM = R"=====(
<!DOCTYPE html>
<html lang="vi">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Gas & Motor Control</title>
  <style>
    body { font-family: 'Segoe UI', sans-serif; background-color: #121212; text-align: center; color: #e0e0e0; margin: 0; padding: 20px; }
    .container { max-width: 450px; margin: 0 auto; }
    
    .card { background: #1e1e1e; padding: 25px; border-radius: 12px; border: 1px solid #333; margin-bottom: 25px; box-shadow: 0 4px 15px rgba(0,0,0,0.5); }
    
    /* CẢM BIẾN GAS */
    .gas-box { 
      padding: 20px; border-radius: 8px; font-weight: bold; font-size: 1.5em; 
      transition: all 0.3s; border: 2px solid #555;
    }
    .safe { background-color: #2e7d32; color: #fff; border-color: #4caf50; box-shadow: 0 0 10px #2e7d32; }
    .danger { background-color: #c62828; color: #fff; border-color: #f44336; box-shadow: 0 0 15px #c62828; animation: pulse 1s infinite; }
    
    @keyframes pulse { 0% { opacity: 1; } 50% { opacity: 0.8; } 100% { opacity: 1; } }

    /* TRẠNG THÁI MOTOR */
    .status-text { font-size: 1.2em; margin-top: 15px; font-weight: bold; min-height: 30px; transition: color 0.3s; }
    
    /* SLIDER */
    label { display: block; margin-bottom: 10px; color: #bdbdbd; font-weight: bold; }
    input[type=range] { -webkit-appearance: none; width: 100%; margin: 15px 0; background: transparent; }
    input[type=range]::-webkit-slider-runnable-track { width: 100%; height: 8px; cursor: pointer; background: #444; border-radius: 4px; }
    input[type=range]::-webkit-slider-thumb { -webkit-appearance: none; height: 24px; width: 24px; border-radius: 50%; background: #ffca28; cursor: pointer; margin-top: -8px; }
    .speed-display { font-size: 1.5em; color: #ffca28; font-weight: bold; font-family: monospace; }

    /* BUTTONS */
    .btn-group { display: flex; gap: 10px; margin-top: 20px; }
    button { flex: 1; padding: 15px; border: none; border-radius: 6px; font-size: 14px; font-weight: bold; cursor: pointer; color: white; transition: 0.2s; text-transform: uppercase; }
    .btn-fwd { background-color: #43a047; } 
    .btn-stop { background-color: #d32f2f; } 
    .btn-rev { background-color: #fdd835; color: #000; } 
    button:hover { filter: brightness(1.1); transform: translateY(-2px); }
    .active { border: 2px solid white; box-shadow: 0 0 10px rgba(255,255,255,0.5); transform: scale(0.98); }

  </style>
</head>
<body>

  <div class="container">
    <h2 style="color:#ffca28; border-bottom: 1px solid #333; padding-bottom: 10px;">GAS & MOTOR SYSTEM</h2>

    <div class="card">
      <div style="margin-bottom:10px; color:#aaa;">NỒNG ĐỘ KHÍ GAS</div>
      <div id="gasBox" class="gas-box safe">--</div>
      <div id="gasDesc" style="margin-top:10px; font-size:0.9em; font-style:italic;">Đang khởi động...</div>
    </div>

    <div class="card">
      <div class="status-text" id="motorState">Đang dừng</div>
      
      <div style="margin-top:20px;">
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

    // 1. CẬP NHẬT CẢM BIẾN
    setInterval(() => {
      fetch("/readData").then(r => r.json()).then(data => {
        let val = parseInt(data.gas);
        let box = document.getElementById("gasBox");
        let desc = document.getElementById("gasDesc");

        box.innerText = val;

        // Logic cảnh báo Gas (Ngưỡng 300)
        if (val > 300) {
          box.className = "gas-box danger";
          desc.innerText = "⚠️ CẢNH BÁO: Phát hiện khí Gas/Khói!";
          desc.style.color = "#ff5252";
        } else {
          box.className = "gas-box safe";
          desc.innerText = "✅ Không khí an toàn";
          desc.style.color = "#69f0ae";
        }
      });
    }, 500);

    // 2. GIAO DIỆN
    function onSliderChange(val) {
      document.getElementById("spdDisp").innerText = val;
    }

    function setDirection(dir) {
      currentDir = dir;
      document.querySelectorAll("button").forEach(b => b.classList.remove("active"));
      if (dir === 1) document.getElementById("btnFwd").classList.add("active");
      if (dir === 0) document.getElementById("btnStop").classList.add("active");
      if (dir === -1) document.getElementById("btnRev").classList.add("active");
      sendData();
    }

    // 3. GỬI LỆNH
    function sendData() {
      let speed = document.getElementById("slider").value;
      let finalVal = speed * currentDir; // Nhân với hướng (-255 đến 255)
      
      fetch("/setMotor?val=" + finalVal).then(r => r.json()).then(res => {
        let st = document.getElementById("motorState");
        st.innerText = res.state;

        if (finalVal > 0) st.style.color = "#66bb6a"; 
        else if (finalVal < 0) st.style.color = "#fdd835"; 
        else st.style.color = "#ef5350"; 
      });
    }
  </script>
</body>
</html>
)=====";

// ================= HÀM XỬ LÝ SERVER =================

// Trả về dữ liệu cảm biến
void handleReadData() {
  String json = "{\"gas\":\"" + String(gasValue) + "\"}";
  server.send(200, "application/json", json);
}

// Xử lý động cơ
void handleSetMotor() {
  if (server.hasArg("val")) {
    int inputVal = server.arg("val").toInt();
    inputVal = constrain(inputVal, -255, 255); 
    currentSpeedVal = inputVal;

    int speedPWM = abs(inputVal); // Lấy độ lớn cho PWM

    // LOGIC ĐẢO CHIỀU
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

    // Gửi xung PWM
    analogWrite(SPEED_PIN, speedPWM);

    String json = "{\"state\":\"" + motorStateStr + "\"}";
    server.send(200, "application/json", json);
  } else {
    server.send(400, "text/plain", "Missing val");
  }
}

// ================= SETUP =================
void setup() {
  Serial.begin(115200);

  pinMode(GAS_PIN, INPUT);
  pinMode(IN1_PIN, OUTPUT);
  pinMode(IN2_PIN, OUTPUT);
  pinMode(SPEED_PIN, OUTPUT);

  // Mặc định tắt động cơ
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
  
  static unsigned long lastRead = 0;
  if (millis() - lastRead > 500) {
    lastRead = millis();
    gasValue = analogRead(GAS_PIN);
  }
}
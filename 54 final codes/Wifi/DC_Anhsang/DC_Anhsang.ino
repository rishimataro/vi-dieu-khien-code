//cÁCH LẮP: 
// CẢM BIẾN: A0
// DC: ENA - D4; IN1 - D1; IN2 - D2

#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

// ================= THÔNG TIN WIFI =================
const char* ssid = "Thỏ";
const char* password = "15072005";

// ================= CẤU HÌNH CHÂN =================
#define LIGHT_PIN A0      // Cảm biến ánh sáng
#define IN1_PIN D1        // Điều hướng 1
#define IN2_PIN D2        // Điều hướng 2
#define SPEED_PIN D4      // Tốc độ (PWM)

// ================= BIẾN TOÀN CỤC =================
ESP8266WebServer server(80);

int lightValue = 0;
String motorStateStr = "Đang dừng"; 
int currentSpeedVal = 0;            

// ================= GIAO DIỆN WEB (HTML/CSS/JS) =================
const char index_html[] PROGMEM = R"=====(
<!DOCTYPE html>
<html lang="vi">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>DC Motor Control</title>
  <style>
    body { font-family: 'Segoe UI', sans-serif; background-color: #121212; text-align: center; color: #e0e0e0; margin: 0; padding: 20px; }
    .container { max-width: 450px; margin: 0 auto; }
    
    .card { background: #1e1e1e; padding: 25px; border-radius: 12px; border: 1px solid #333; margin-bottom: 25px; box-shadow: 0 4px 15px rgba(0,0,0,0.5); }
    
    /* CẢM BIẾN */
    .light-box { 
      width: 100px; height: 100px; margin: 0 auto; border-radius: 50%;
      background: radial-gradient(circle, #29b6f6, #0288d1);
      display: flex; flex-direction: column; justify-content: center; align-items: center;
      box-shadow: 0 0 15px rgba(41, 182, 246, 0.4);
      color: #fff; font-weight: bold;
    }
    .val-text { font-size: 2em; }
    .unit { font-size: 0.7em; opacity: 0.8; }

    /* TRẠNG THÁI MOTOR */
    .status-text { font-size: 1.2em; margin-top: 15px; font-weight: bold; min-height: 30px; transition: color 0.3s; }
    
    /* SLIDER TỐC ĐỘ */
    label { display: block; margin-bottom: 10px; color: #bdbdbd; font-weight: bold; }
    
    input[type=range] {
      -webkit-appearance: none; width: 100%; margin: 15px 0; background: transparent;
    }
    input[type=range]::-webkit-slider-runnable-track {
      width: 100%; height: 8px; cursor: pointer; background: #444; border-radius: 4px;
    }
    input[type=range]::-webkit-slider-thumb {
      -webkit-appearance: none; height: 24px; width: 24px; border-radius: 50%; 
      background: #ffca28; cursor: pointer; margin-top: -8px; box-shadow: 0 0 5px rgba(0,0,0,0.5);
    }
    .speed-display { font-size: 1.5em; color: #ffca28; font-weight: bold; font-family: monospace; }

    /* BUTTONS */
    .btn-group { display: flex; gap: 10px; margin-top: 20px; }
    button { flex: 1; padding: 15px; border: none; border-radius: 6px; font-size: 14px; font-weight: bold; cursor: pointer; color: white; transition: 0.2s; text-transform: uppercase; }
    
    .btn-fwd { background-color: #43a047; } /* Xanh */
    .btn-stop { background-color: #d32f2f; } /* Đỏ */
    .btn-rev { background-color: #fdd835; color: #000; } /* Vàng */
    
    button:hover { filter: brightness(1.1); transform: translateY(-2px); }
    .active { border: 2px solid white; box-shadow: 0 0 10px rgba(255,255,255,0.5); transform: scale(0.98); }

  </style>
</head>
<body>

  <div class="container">
    <h2 style="color:#ffca28; border-bottom: 1px solid #333; padding-bottom: 10px;">DC MOTOR CONTROL</h2>

    <div class="card">
      <div style="margin-bottom:10px; text-transform:uppercase; font-size:0.8em; color:#888;">Cảm biến ánh sáng</div>
      <div class="light-box">
        <div class="val-text" id="lightVal">--</div>
      </div>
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

    // 1. CẬP NHẬT CẢM BIẾN (Chỉ hiển thị)
    setInterval(() => {
      fetch("/readData").then(r => r.json()).then(data => {
        document.getElementById("lightVal").innerText = data.light;
      });
    }, 500);

    // 2. XỬ LÝ GIAO DIỆN
    function onSliderChange(val) {
      document.getElementById("spdDisp").innerText = val;
    }

    function setDirection(dir) {
      currentDir = dir;
      
      // Highlight nút đang chọn
      document.querySelectorAll("button").forEach(b => b.classList.remove("active"));
      if (dir === 1) document.getElementById("btnFwd").classList.add("active");
      if (dir === 0) document.getElementById("btnStop").classList.add("active");
      if (dir === -1) document.getElementById("btnRev").classList.add("active");

      sendData();
    }

    // 3. GỬI DỮ LIỆU XUỐNG ESP
    function sendData() {
      let speed = document.getElementById("slider").value;
      
      // Logic: Nếu hướng là 1 thì gửi số dương, hướng -1 gửi số âm, hướng 0 gửi 0
      let finalVal = speed * currentDir;

      // Nếu người dùng chọn hướng nhưng để tốc độ 0, ta không gửi lệnh dừng hoàn toàn mà gửi hướng để đèn báo trạng thái vẫn đúng (tùy chọn)
      // Nhưng ở đây ta cứ gửi đúng toán học: 0 * dir = 0 (Dừng)
      
      fetch("/setMotor?val=" + finalVal).then(r => r.json()).then(res => {
        let st = document.getElementById("motorState");
        st.innerText = res.state;

        // Đổi màu chữ trạng thái
        if (finalVal > 0) st.style.color = "#66bb6a"; // Xanh
        else if (finalVal < 0) st.style.color = "#fdd835"; // Vàng
        else st.style.color = "#ef5350"; // Đỏ
      });
    }
  </script>
</body>
</html>
)=====";

// ================= HÀM XỬ LÝ SERVER =================

// Trả về dữ liệu cảm biến (JSON)
void handleReadData() {
  String json = "{\"light\":\"" + String(lightValue) + "\"}";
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

    // Gửi xung PWM điều khiển tốc độ
    analogWrite(SPEED_PIN, speedPWM);

    String json = "{\"state\":\"" + motorStateStr + "\"}";
    server.send(200, "application/json", json);
    
    Serial.println("Val: " + String(inputVal) + " -> PWM: " + String(speedPWM));
  } else {
    server.send(400, "text/plain", "Missing val");
  }
}

// ================= SETUP =================
void setup() {
  Serial.begin(9600);

  pinMode(LIGHT_PIN, INPUT);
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
    lightValue = analogRead(LIGHT_PIN);
  }
}
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include "DHT.h"

// ================= THÔNG TIN WIFI =================
const char* ssid = "Thỏ";
const char* password = "15072005";

// ================= CẤU HÌNH CHÂN =================
#define DHT_PIN D5        // Chân DHT11
#define DHT_TYPE DHT11

#define IN1_PIN D1        // Chiều 1
#define IN2_PIN D2        // Chiều 2
#define SPEED_PIN D4      // Tốc độ (PWM)

// ================= BIẾN TOÀN CỤC =================
DHT dht(DHT_PIN, DHT_TYPE);
ESP8266WebServer server(80);

// Biến cảm biến
float temp = 0;
float hum = 0;

// Biến trạng thái động cơ
String currentDir = "STOP"; // FWD, REV, STOP
int currentSpeed = 0;       // 0-255

// ================= GIAO DIỆN WEB (HTML/CSS/JS) =================
const char index_html[] PROGMEM = R"=====(
<!DOCTYPE html>
<html lang="vi">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Manual Motor & DHT</title>
  <style>
    body { font-family: 'Segoe UI', sans-serif; background-color: #121212; text-align: center; color: #e0e0e0; margin: 0; padding: 20px; }
    .container { max-width: 480px; margin: 0 auto; }
    
    .card { background: #1e1e1e; padding: 25px; border-radius: 15px; border: 1px solid #333; margin-bottom: 25px; box-shadow: 0 4px 15px rgba(0,0,0,0.5); }
    
    /* CẢM BIẾN */
    .sensor-row { display: flex; justify-content: space-around; gap: 10px; }
    .sensor-box { 
      flex: 1; padding: 15px; border-radius: 10px; color: #fff;
      display: flex; flex-direction: column; align-items: center;
    }
    .temp-box { background: linear-gradient(135deg, #ff7043, #d84315); }
    .hum-box { background: linear-gradient(135deg, #42a5f5, #1565c0); }
    .val { font-size: 1.8em; font-weight: bold; }
    .unit { font-size: 0.8em; opacity: 0.9; }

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
    
    .btn-fwd { background-color: #43a047; } /* Xanh lá */
    .btn-stop { background-color: #c62828; } /* Đỏ */
    .btn-rev { background-color: #fbc02d; color: #000; } /* Vàng */
    
    button:hover { filter: brightness(1.1); transform: translateY(-2px); }
    .active { border: 2px solid white; box-shadow: 0 0 10px rgba(255,255,255,0.5); transform: scale(0.98); }

  </style>
</head>
<body>

  <div class="container">
    <h2 style="color:#ffca28; border-bottom: 1px solid #333; padding-bottom: 10px;">ĐIỀU KHIỂN ĐỘNG CƠ</h2>

    <div class="card">
      <div class="sensor-row">
        <div class="sensor-box temp-box">
          <div style="font-size:1.5em; margin-bottom:5px;">🌡️</div>
          <div><span class="val" id="temp">--</span> <span class="unit">°C</span></div>
        </div>
        <div class="sensor-box hum-box">
          <div style="font-size:1.5em; margin-bottom:5px;">💧</div>
          <div><span class="val" id="hum">--</span> <span class="unit">%</span></div>
        </div>
      </div>
    </div>

    <div class="card">
      <div style="margin-bottom:10px; color:#aaa;">TRẠNG THÁI:</div>
      <div class="status-text" id="motorState">ĐÃ DỪNG</div>
      
      <div style="margin-top:25px;">
        <label>TỐC ĐỘ: <span class="speed-display" id="spdDisp">0</span></label>
        <input type="range" id="slider" min="0" max="255" value="0" oninput="onSliderChange(this.value)" onchange="sendData()">
      </div>
      
      <div class="btn-group">
        <button id="btnFwd" class="btn-fwd" onclick="setDirection('FWD')">THUẬN</button>
        <button id="btnStop" class="btn-stop" onclick="setDirection('STOP')">DỪNG</button>
        <button id="btnRev" class="btn-rev" onclick="setDirection('REV')">NGHỊCH</button>
      </div>
    </div>
  </div>

  <script>
    let currentDir = 'STOP';

    // 1. CẬP NHẬT CẢM BIẾN (2 giây/lần)
    setInterval(() => {
      fetch("/readDHT").then(r => r.json()).then(data => {
        document.getElementById("temp").innerText = data.temp;
        document.getElementById("hum").innerText = data.hum;
      });
    }, 2000);

    // 2. XỬ LÝ GIAO DIỆN
    function onSliderChange(val) {
      document.getElementById("spdDisp").innerText = val;
    }

    function setDirection(dir) {
      currentDir = dir;
      // Highlight nút
      document.querySelectorAll("button").forEach(b => b.classList.remove("active"));
      if (dir === 'FWD') document.getElementById("btnFwd").classList.add("active");
      if (dir === 'STOP') document.getElementById("btnStop").classList.add("active");
      if (dir === 'REV') document.getElementById("btnRev").classList.add("active");
      
      sendData();
    }

    // 3. GỬI LỆNH ĐIỀU KHIỂN
    function sendData() {
      let speed = document.getElementById("slider").value;
      
      // Gửi dir và speed xuống ESP
      fetch("/setMotor?dir=" + currentDir + "&spd=" + speed).then(r => r.json()).then(res => {
        let st = document.getElementById("motorState");
        st.innerText = res.state;
        
        // Đổi màu chữ
        if (currentDir === 'FWD') st.style.color = "#43a047";
        else if (currentDir === 'REV') st.style.color = "#fbc02d";
        else st.style.color = "#ef5350";
      });
    }
  </script>
</body>
</html>
)=====";

// ================= HÀM XỬ LÝ SERVER =================

// Trả về dữ liệu DHT
void handleReadDHT() {
  String json = "{";
  json += "\"temp\":\"" + String(temp) + "\",";
  json += "\"hum\":\"" + String(hum) + "\"";
  json += "}";
  server.send(200, "application/json", json);
}

// Xử lý lệnh Động cơ
void handleSetMotor() {
  if (server.hasArg("dir") && server.hasArg("spd")) {
    String dir = server.arg("dir");
    int spd = server.arg("spd").toInt();
    spd = constrain(spd, 0, 255); // Giới hạn 0-255

    currentDir = dir;
    currentSpeed = spd;

    String stateMsg = "";

    // LOGIC ĐIỀU KHIỂN PHẦN CỨNG
    if (dir == "STOP") {
      digitalWrite(IN1_PIN, LOW);
      digitalWrite(IN2_PIN, LOW);
      analogWrite(SPEED_PIN, 0);
      stateMsg = "ĐÃ DỪNG ⛔";
    } 
    else if (dir == "FWD") {
      digitalWrite(IN1_PIN, HIGH);
      digitalWrite(IN2_PIN, LOW);
      analogWrite(SPEED_PIN, spd);
      stateMsg = "QUAY THUẬN ↻";
    } 
    else if (dir == "REV") {
      digitalWrite(IN1_PIN, LOW);
      digitalWrite(IN2_PIN, HIGH);
      analogWrite(SPEED_PIN, spd);
      stateMsg = "QUAY NGHỊCH ↺";
    }

    // Trả về JSON xác nhận
    String json = "{\"state\":\"" + stateMsg + "\"}";
    server.send(200, "application/json", json);
  } else {
    server.send(400, "text/plain", "Missing args");
  }
}

// ================= SETUP =================
void setup() {
  Serial.begin(115200);
  dht.begin();

  pinMode(IN1_PIN, OUTPUT);
  pinMode(IN2_PIN, OUTPUT);
  pinMode(SPEED_PIN, OUTPUT);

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
  server.on("/readDHT", HTTP_GET, handleReadDHT);
  server.on("/setMotor", HTTP_GET, handleSetMotor);

  server.begin();
}

// ================= LOOP =================
void loop() {
  server.handleClient();
  static unsigned long lastDHTRead = 0;
  
  // Đọc DHT mỗi 2 giây (Chỉ để hiển thị)
  if (millis() - lastDHTRead >= 2000) {
    lastDHTRead = millis();
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    if (!isnan(t) && !isnan(h)) {
      temp = t;
      hum = h;
    }
  }
}
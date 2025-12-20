#include <ESP8266WiFi.h>
#include <ESPAsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <Stepper.h>
#include <DHT.h> // Thư viện cảm biến DHT

/* ================= CẤU HÌNH WIFI ================= */
const char *ssid = "Thỏ";
const char *password = "15072005";

/* ================= PHẦN CỨNG ================= */
// Cấu hình DHT
#define DHTPIN D5     // Chân Data nối D5
#define DHTTYPE DHT11 // Nếu dùng DHT22 thì đổi thành DHT22
DHT dht(DHTPIN, DHTTYPE);

// Chân Stepper nối driver ULN2003
#define IN1 D1
#define IN2 D2
#define IN3 D3
#define IN4 D4

const int stepperRevolution = 2048; 
Stepper myStepper(stepperRevolution, IN1, IN3, IN2, IN4);

/* ================= BIẾN ĐIỀU KHIỂN ================= */
bool isRunning = false;          
int targetStepsPerCycle = 0;     
int currentStepCount = 0;        
int motorDirection = 1;          

bool isWaiting = false;          
unsigned long lastCycleTime = 0; 
const int cycleDelay = 1000;     // Nghỉ 1 giây

unsigned long lastSensorTime = 0;

/* ================= SERVER ================= */
AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

/* ================= GIAO DIỆN WEB (HTML) ================= */
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <title>DHT Stepper UI</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <meta charset="UTF-8">
  <style>
    body { font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif; text-align: center; margin-top: 20px; background-color: #f7f9fc; }
    .card { max-width: 400px; margin: auto; background: white; padding: 25px; border-radius: 12px; box-shadow: 0 4px 15px rgba(0,0,0,0.1); }
    h2 { color: #333; margin-bottom: 20px; }
    
    /* Phần hiển thị DHT */
    .sensor-row { display: flex; justify-content: space-between; gap: 10px; margin-bottom: 20px; }
    .sensor-box { 
      flex: 1; 
      padding: 15px; 
      border-radius: 8px; 
      color: white;
      text-align: center;
    }
    .box-temp { background-color: #ff9800; } /* Cam */
    .box-hum { background-color: #03a9f4; }  /* Xanh dương */
    
    .sensor-label { font-size: 14px; opacity: 0.9; }
    .sensor-val { font-size: 28px; font-weight: bold; margin: 5px 0; }
    .sensor-unit { font-size: 14px; }

    /* Phần điều khiển động cơ */
    hr { border: 0; border-top: 1px solid #eee; margin: 20px 0; }
    input { padding: 12px; font-size: 16px; width: 60%; text-align: center; border: 1px solid #ccc; border-radius: 6px; margin-bottom: 10px; }
    .btn-group { margin-top: 15px; }
    button { padding: 12px 25px; font-size: 16px; border: none; cursor: pointer; border-radius: 6px; color: white; font-weight: bold; width: 45%; transition: 0.3s; }
    .btn-start { background-color: #28a745; }
    .btn-stop { background-color: #dc3545; }
    .footer-status { margin-top: 20px; font-style: italic; color: #555; }
  </style>
</head>
<body>
  <div class="card">
    <h2>Giám Sát Môi Trường</h2>
    
    <div class="sensor-row">
      <div class="sensor-box box-temp">
        <div class="sensor-label">NHIỆT ĐỘ</div>
        <div id="tempVal" class="sensor-val">--</div>
        <div class="sensor-unit">°C</div>
      </div>
      <div class="sensor-box box-hum">
        <div class="sensor-label">ĐỘ ẨM</div>
        <div id="humVal" class="sensor-val">--</div>
        <div class="sensor-unit">%</div>
      </div>
    </div>
    
    <div id="dhtStatus" style="font-size: 12px; color: gray;">Đang đọc dữ liệu...</div>

    <hr>

    <h3>Điều khiển Động cơ</h3>
    <label style="font-weight:bold;">Nhập góc quay (Độ):</label><br>
    <input type="number" id="angleInput" placeholder="VD: 90 hoặc -90">
    <div style="font-size: 12px; color: #666; margin-top: 5px;">Số Dương (+) = Quay Thuận<br>Số Âm (-) = Quay Nghịch</div>

    <div class="btn-group">
      <button class="btn-start" onclick="sendCommand()">BẮT ĐẦU</button>
      <button class="btn-stop" onclick="stopCommand()">DỪNG LẠI</button>
    </div>
    
    <p class="footer-status" id="systemStatus">Trạng thái: Đang chờ lệnh...</p>
  </div>

  <script>
    var gateway = `ws://${window.location.hostname}/ws`;
    var websocket;

    function initWebSocket() {
      websocket = new WebSocket(gateway);
      websocket.onopen = function() { console.log('Connected'); };
      websocket.onclose = function() { setTimeout(initWebSocket, 2000); };
      websocket.onmessage = onMessage;
    }

    function onMessage(event) {
      var data = JSON.parse(event.data);
      
      // 1. Cập nhật DHT
      if(data.temp !== undefined && data.hum !== undefined) {
        document.getElementById('tempVal').innerText = data.temp;
        document.getElementById('humVal').innerText = data.hum;
        document.getElementById('dhtStatus').innerText = "Cập nhật lúc: " + new Date().toLocaleTimeString();
        
        // Đổi màu cảnh báo nhiệt độ
        var tempBox = document.querySelector('.box-temp');
        if(data.temp > 35) tempBox.style.backgroundColor = "#d32f2f"; // Đỏ (Nóng)
        else if(data.temp < 20) tempBox.style.backgroundColor = "#1976d2"; // Xanh đậm (Lạnh)
        else tempBox.style.backgroundColor = "#ff9800"; // Cam (Bình thường)
      }
      
      // 2. Cập nhật thông báo hệ thống
      if(data.msg !== undefined) {
        document.getElementById('systemStatus').innerText = data.msg;
      }
    }

    function sendCommand() {
      var angle = document.getElementById('angleInput').value;
      if(angle && angle != 0) {
        websocket.send(angle); 
      } else {
        alert("Vui lòng nhập góc khác 0");
      }
    }

    function stopCommand() {
      websocket.send("STOP");
    }

    window.onload = initWebSocket;
  </script>
</body>
</html>
)rawliteral";

/* ================= XỬ LÝ WEBSOCKET ================= */
void onWsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len) {
  if (type == WS_EVT_DATA) {
    AwsFrameInfo *info = (AwsFrameInfo*)arg;
    if (info->final && info->index == 0 && info->len == len) {
      data[len] = 0;
      String msg = (char*)data;
      
      if (msg == "STOP") {
        isRunning = false;
        ws.textAll("{\"msg\":\"Đã dừng động cơ\"}");
        digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
        digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
      } 
      else {
        int inputAngle = msg.toInt();
        if (inputAngle != 0) {
          motorDirection = (inputAngle > 0) ? 1 : -1;
          targetStepsPerCycle = map(abs(inputAngle), 0, 360, 0, stepperRevolution);
          isRunning = true;
          isWaiting = false;
          currentStepCount = 0;
          String dirText = (inputAngle > 0) ? "Thuận" : "Nghịch";
          ws.textAll("{\"msg\":\"Đang quay " + dirText + " " + String(abs(inputAngle)) + " độ...\"}");
        }
      }
    }
  }
}

/* ================= SETUP ================= */
void setup() {
  Serial.begin(9600);
  
  // Khởi động DHT
  dht.begin();
  
  // Tốc độ động cơ
  myStepper.setSpeed(12);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }
  Serial.println(WiFi.localIP());

  server.on("/", HTTP_GET, [](AsyncWebServerRequest *req) {
    req->send_P(200, "text/html", index_html);
  });

  ws.onEvent(onWsEvent);
  server.addHandler(&ws);
  server.begin();
}

/* ================= LOOP ================= */
void loop() {
  ws.cleanupClients();
  unsigned long currentMillis = millis();

  // --- LOGIC 1: ĐỘNG CƠ BƯỚC ---
  if (isRunning) {
    if (isWaiting) {
      if (currentMillis - lastCycleTime >= cycleDelay) {
        isWaiting = false;      
        currentStepCount = 0;   
      }
    } 
    else {
      int stepChunk = 4; 
      if (currentStepCount + stepChunk > targetStepsPerCycle) {
        stepChunk = targetStepsPerCycle - currentStepCount;
      }

      if (stepChunk > 0) {
        myStepper.step(motorDirection * stepChunk);
        currentStepCount += stepChunk;
      } else {
        isWaiting = true;
        lastCycleTime = currentMillis;
        digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
        digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
      }
    }
  }

  // --- LOGIC 2: ĐỌC DHT (Mỗi 2000ms = 2 giây) ---
  // DHT11/22 đọc rất chậm, cần giãn cách thời gian để tránh lỗi nan
  if (currentMillis - lastSensorTime >= 2000) {
    lastSensorTime = currentMillis;
    
    float t = dht.readTemperature();
    float h = dht.readHumidity();

    // Kiểm tra lỗi đọc
    if (isnan(t) || isnan(h)) {
      Serial.println("Lỗi đọc DHT!");
    } else {
      // Gửi JSON: {"temp": 28.5, "hum": 65.0}
      String json = "{\"temp\":" + String(t, 1) + ",\"hum\":" + String(h, 1) + "}";
      ws.textAll(json);
    }
  }
}
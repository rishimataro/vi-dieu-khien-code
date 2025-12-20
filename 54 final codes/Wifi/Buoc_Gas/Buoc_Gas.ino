#include <ESP8266WiFi.h>
#include <ESPAsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <Stepper.h>

const char *ssid = "Thỏ";
const char *password = "15072005";

#define GAS_PIN A0 

#define IN1 D1
#define IN2 D2
#define IN3 D3
#define IN4 D4

const int stepperRevolution = 2048; 
Stepper myStepper(stepperRevolution, IN1, IN3, IN2, IN4);

bool isRunning = false;          
int targetStepsPerCycle = 0;     
int currentStepCount = 0;        
int motorDirection = 1;          

bool isWaiting = false;          
unsigned long lastCycleTime = 0; 
const int cycleDelay = 1000;     // Nghỉ 1 giây

unsigned long lastSensorTime = 0;

AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

/* ================= GIAO DIỆN WEB (HTML) ================= */
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <title>Gas Sensor Stepper UI</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <meta charset="UTF-8">
  <style>
    body { font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif; text-align: center; margin-top: 30px; background-color: #f7f9fc; }
    .card { max-width: 400px; margin: auto; background: white; padding: 25px; border-radius: 12px; box-shadow: 0 4px 15px rgba(0,0,0,0.1); }
    h2 { color: #333; margin-bottom: 20px; }
    
    /* Phần hiển thị Gas */
    .sensor-box { 
      padding: 20px; 
      border-radius: 8px; 
      margin-bottom: 20px; 
      background-color: #eee;
      transition: 0.3s;
    }
    .val-text { font-size: 36px; font-weight: bold; color: #333; }
    .status-text { font-size: 20px; font-weight: bold; margin-top: 5px; display: block; }
    
    /* Phần điều khiển */
    input { padding: 12px; font-size: 16px; width: 60%; text-align: center; border: 1px solid #ccc; border-radius: 6px; margin-bottom: 10px; }
    
    .btn-group { margin-top: 15px; }
    button { padding: 12px 25px; font-size: 16px; border: none; cursor: pointer; border-radius: 6px; color: white; font-weight: bold; width: 45%; transition: 0.3s; }
    .btn-start { background-color: #28a745; }
    .btn-stop { background-color: #dc3545; }
    
    .note { font-size: 13px; color: #666; margin-top: 5px; }
    .footer-status { margin-top: 20px; font-style: italic; color: #555; }
  </style>
</head>
<body>
  <div class="card">
    <h2>Cảnh Báo Gas & Động Cơ</h2>
    
    <div id="gasBox" class="sensor-box">
      <div>Nồng độ khí Gas</div>
      <div id="gasVal" class="val-text">---</div>
      <span id="gasStatus" class="status-text">Đang kết nối...</span>
    </div>

    <hr style="border: 0; border-top: 1px solid #eee; margin: 20px 0;">

    <label style="font-weight:bold;">Nhập góc quay (Độ):</label><br>
    <input type="number" id="angleInput" placeholder="VD: 90 hoặc -90">
    <div class="note">Số Dương (+) = Quay Thuận<br>Số Âm (-) = Quay Nghịch</div>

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
      
      // 1. Cập nhật trạng thái Gas
      if(data.gas !== undefined) {
        var val = data.gas;
        document.getElementById('gasVal').innerText = val;
        var box = document.getElementById('gasBox');
        var st = document.getElementById('gasStatus');
        
        if (val < 300) {
          // An toàn
          box.style.backgroundColor = "#d4edda"; // Xanh nhạt
          st.innerText = "Trạng thái: AN TOÀN";
          st.style.color = "#155724";
        } else {
          // Nguy hiểm
          box.style.backgroundColor = "#f8d7da"; // Đỏ nhạt
          st.innerText = "TRẠNG THÁI: RÒ RỈ KHÍ";
          st.style.color = "#721c24";
        }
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

void setup() {
  Serial.begin(9600);
  
  pinMode(GAS_PIN, INPUT);
  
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

void loop() {
  ws.cleanupClients();
  unsigned long currentMillis = millis();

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

  if (currentMillis - lastSensorTime >= 200) {
    lastSensorTime = currentMillis;
    
    int gasVal = analogRead(GAS_PIN);
    
    String json = "{\"gas\":" + String(gasVal) + "}";
    ws.textAll(json);
  }
}
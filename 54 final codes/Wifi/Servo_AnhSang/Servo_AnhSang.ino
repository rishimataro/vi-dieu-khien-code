#include <ESP8266WiFi.h>
#include <ESPAsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <Servo.h>

const char *ssid = "Thỏ";
const char *password = "15072005";

#define lightSensor A0
#define servoPin D1

Servo myServo;
int lightValue = 0;

const int stepSize = 3;
const int moveSpeed = 5;

int targetLimit = 180;     // Góc giới hạn
int currentAngle = 0;      // Góc hiện tại
int currentStep = stepSize; // Hướng và độ lớn bước đi
unsigned long lastMoveTime = 0;
unsigned long lastSensorTime = 0;

AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <title>Fast Servo</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <meta charset="UTF-8">
  <style>
    body { font-family: sans-serif; text-align: center; margin-top: 30px; background-color: #f4f4f4; }
    .box { max-width: 400px; margin: auto; background: white; padding: 20px; border-radius: 8px; box-shadow: 0 4px 10px rgba(0,0,0,0.1); }
    input { padding: 10px; width: 80px; text-align: center; font-size: 16px; }
    button { padding: 10px 20px; font-size: 16px; background-color: #dc3545; color: white; border: none; cursor: pointer; margin-left: 10px; border-radius: 4px;}
    button:hover { background-color: #c82333; }
    .sensor-val { font-size: 24px; font-weight: bold; color: #333; }
  </style>
</head>
<body>
  <div class="box">
    <h2>ĐỘNG CƠ SERVO</h2>
    <p>Nhập góc (0-180):</p>
    <div>
      <input type="number" id="angleInput" min="0" max="180">
      <button onclick="sendAngle()">Cập nhật</button>
    </div>
    <p><i>Động cơ chạy: 0 ↔ <span id="limitDisp">180</span></i></p>

    <hr>
    
    <h3>Cảm biến ánh sáng</h3>
    <div class="sensor-val"><span id="val">---</span></div>
    <div id="status">---</div>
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
      document.getElementById('val').innerText = data.value;
      var st = document.getElementById('status');
      st.innerText = data.status;
      st.style.color = (data.status === "Tối") ? "red" : "green";
    }

    function sendAngle() {
      var angle = document.getElementById('angleInput').value;
      if(angle !== "" && angle >= 0 && angle <= 180) {
        websocket.send(angle);
        document.getElementById('limitDisp').innerText = angle;
      } else {
        alert("Vui lòng nhập góc từ 0 đến 180");
      }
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
      int newAngle = msg.toInt();
      if (newAngle >= 0 && newAngle <= 180) {
        targetLimit = newAngle;
        if (currentAngle > targetLimit) currentAngle = targetLimit; 
      }
    }
  }
}

void initWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print("."); // Thêm dòng này để xem tiến trình kết nối
  }
  Serial.println(WiFi.localIP());
}

void setup() {
  Serial.begin(115200);
  initWiFi();
  pinMode(lightSensor, INPUT);
  
  // Dải xung rộng cho Servo SG90
  myServo.attach(servoPin, 500, 2500); 
  myServo.write(0); 

  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send_P(200, "text/html", index_html);
  });
  
  ws.onEvent(onWsEvent);
  server.addHandler(&ws);
  server.begin();
}

void loop() {
  ws.cleanupClients();
  unsigned long currentMillis = millis();

  // Điều khiển động cơ
  if (currentMillis - lastMoveTime >= moveSpeed) {
    lastMoveTime = currentMillis;

    currentAngle += currentStep;

    if (currentAngle >= targetLimit) {
      currentAngle = targetLimit;
      currentStep = -stepSize;
    } 
    else if (currentAngle <= 0) {
      currentAngle = 0;
      currentStep = stepSize;
    }

    myServo.write(currentAngle);
  }

  // Điều khiển cảm biến
  if (currentMillis - lastSensorTime >= 200) {
    lastSensorTime = currentMillis;
    lightValue = analogRead(lightSensor);
    String st = (lightValue > 870) ? "Tối" : "Sáng";
    String json = "{\"value\":" + String(lightValue) + ",\"status\":\"" + st + "\"}";
    ws.textAll(json);
  }
}
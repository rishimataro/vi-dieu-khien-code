#include <ESP8266WiFi.h>
#include <ESPAsyncTCP.h>
#include <ESPAsyncWebServer.h>

const char *ssid = "Thỏ";
const char *password = "15072005";

#define MOTOR_PIN1 D1
#define MOTOR_PIN2 D2
#define motorSpeedPin D4
#define LINE_SENSOR_PIN D5

int currentSpeed = 0;
String currentDir = "STOP";
unsigned long lastSensorTime = 0;

AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <title>ĐỘNG CƠ DC</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <meta charset="UTF-8">
  <style>
    body { font-family: sans-serif; text-align: center; margin-top: 30px; background-color: #f4f4f4; }
    .container { max-width: 400px; margin: auto; background: white; padding: 20px; border-radius: 10px; box-shadow: 0 4px 10px rgba(0,0,0,0.1); }
    .sensor-box { padding: 15px; background: #e9ecef; border-radius: 5px; margin-bottom: 20px; }
    #lineStatus { font-weight: bold; font-size: 1.2rem; }
    .control-box { border-top: 2px solid #ddd; padding-top: 20px; }
    button { padding: 15px 25px; font-size: 16px; border: none; cursor: pointer; border-radius: 5px; margin: 5px; color: white; font-weight: bold;}
    .btn-fwd { background-color: #28a745; }
    .btn-stop { background-color: #dc3545; }
    .btn-rev { background-color: #ffc107; color: black; }
    input[type=range] { width: 80%; margin: 20px 0; }
    .speed-val { font-size: 18px; color: #007bff; font-weight: bold; }
  </style>
</head>
<body>
  <div class="container">
    <h2>Điều Khiển Động Cơ (3 Chân)</h2>

    <div class="sensor-box">
      <p>Trạng thái dò Line:</p>
      <div id="lineStatus" style="color: gray;">Đang kết nối...</div>
    </div>

    <div class="control-box">
      <h3>Điều khiển</h3>
      <div>
        <button class="btn-fwd" onclick="setDirection('FWD')">THUẬN</button><br>
        <button class="btn-stop" onclick="setDirection('STOP')">DỪNG</button><br>
        <button class="btn-rev" onclick="setDirection('REV')">NGHỊCH</button>
      </div>
      <p>Tốc độ: <span id="speedDisplay" class="speed-val">0</span>%</p>
      <input type="range" id="speedSlider" min="0" max="100" value="0" oninput="updateSpeed(this.value)" onchange="sendSpeed(this.value)">
    </div>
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
      var lineText = document.getElementById('lineStatus');
      if (data.line == 0) { 
        lineText.innerText = "⚫ PHÁT HIỆN LINE";
        lineText.style.color = "black";
      } else {
        lineText.innerText = "⚪ KHÔNG CÓ LINE";
        lineText.style.color = "#aaa";
      }
    }

    function setDirection(dir) {
      websocket.send("DIR:" + dir);
    }
    function updateSpeed(val) {
      document.getElementById('speedDisplay').innerText = val;
    }
    function sendSpeed(val) {
      websocket.send("SPD:" + val);
    }
    window.onload = initWebSocket;
  </script>
</body>
</html>
)rawliteral";

void controlMotor() {
  analogWrite(motorSpeedPin, currentSpeed);

  if (currentDir == "STOP") {
    digitalWrite(MOTOR_PIN1, LOW);
    digitalWrite(MOTOR_PIN2, LOW);
  } 
  else if (currentDir == "FWD") {
    digitalWrite(MOTOR_PIN1, HIGH);
    digitalWrite(MOTOR_PIN2, LOW);
  } 
  else if (currentDir == "REV") {
    digitalWrite(MOTOR_PIN1, LOW);
    digitalWrite(MOTOR_PIN2, HIGH);
  }
}

void onWsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len) {
  if (type == WS_EVT_DATA) {
    AwsFrameInfo *info = (AwsFrameInfo*)arg;
    if (info->final && info->index == 0 && info->len == len) {
      data[len] = 0;
      String msg = (char*)data;
      
      if (msg.startsWith("DIR:")) {
        currentDir = msg.substring(4);
        controlMotor();
      }
      else if (msg.startsWith("SPD:")) {
        int percent = msg.substring(4).toInt();
        currentSpeed = map(percent, 0, 100, 0, 1023);
        controlMotor();
      }
    }
  }
}

void initWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  Serial.println(WiFi.localIP());
}

void setup() {
  Serial.begin(9600);
  initWiFi();

  pinMode(MOTOR_PIN1, OUTPUT);
  pinMode(MOTOR_PIN2, OUTPUT);
  pinMode(motorSpeedPin, OUTPUT);
  pinMode(LINE_SENSOR_PIN, INPUT);

  // Trạng thái ban đầu: Dừng
  digitalWrite(MOTOR_PIN1, LOW);
  digitalWrite(MOTOR_PIN2, LOW);
  analogWrite(motorSpeedPin, 0);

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

  if (currentMillis - lastSensorTime >= 100) {
    lastSensorTime = currentMillis;
    int lineState = digitalRead(LINE_SENSOR_PIN);
    String json = "{\"line\":" + String(lineState) + "}";
    ws.textAll(json);
  }
}
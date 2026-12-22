
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <Wire.h>
#include "MAX30100_PulseOximeter.h"
#include "DHT.h"

// ---------------- DHT SETUP ----------------

#define DHTPIN D4
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);

// ---------------- SENSOR SETUP ----------------

PulseOximeter pox;
ESP8266WebServer server(80);

// ---------------- SENSOR VARIABLES ----------------

float heartRate = 0;
float spo2 = 0;
float temperature = 0;
float humidity = 0;

// ---------------- WIFI DETAILS ----------------

const char* ssid = "YOUR_WIFI_NAME";
const char* password = "YOUR_WIFI_PASSWORD";

// ---------------- TIMER ----------------

uint32_t tsLastReport = 0;

// ---------------- MAIN WEBSITE ----------------

void handleRoot() {

  String page = R"====(
<!DOCTYPE html>
<html>

<head>

<meta charset="UTF-8">
<meta http-equiv="refresh" content="2">

<title>Health Monitor</title>

<style>

body{
    margin:0;
    padding:0;
    background: linear-gradient(135deg,#1e3c72,#2a5298);
    font-family: Arial;
    color:white;
    text-align:center;
}

.container{
    width:90%;
    margin:auto;
    margin-top:30px;
}

h1{
    font-size:40px;
    margin-bottom:30px;
}

.card{
    background:white;
    color:#333;
    padding:25px;
    margin:20px;
    border-radius:20px;
    box-shadow:0 5px 15px rgba(0,0,0,0.3);
}

.value{
    font-size:45px;
    font-weight:bold;
    color:#1e88e5;
}

.label{
    font-size:22px;
    margin-bottom:10px;
}

.footer{
    margin-top:30px;
    font-size:18px;
    color:#ddd;
}

</style>

</head>

<body>

<div class="container">

<h1>Health Monitoring System</h1>

<div class="card">
<div class="label">Heart Rate</div>
<div class="value">
)====";

  page += String(heartRate);

  page += R"====(
 BPM
</div>
</div>

<div class="card">
<div class="label">SpO2 Level</div>
<div class="value">
)====";

  page += String(spo2);

  page += R"====(
 %
</div>
</div>

<div class="card">
<div class="label">Temperature</div>
<div class="value">
)====";

  page += String(temperature);

  page += R"====(
 °C
</div>
</div>

<div class="card">
<div class="label">Humidity</div>
<div class="value">
)====";

  page += String(humidity);

  page += R"====(
 %
</div>
</div>

<div class="footer">
ESP8266 Health Monitoring Project
</div>

</div>

</body>
</html>
)====";

  server.send(200, "text/html", page);
}

// ---------------- JSON API ----------------

void handleData() {

  String json = "{";

  json += "\"heart_rate\":";
  json += String(heartRate);

  json += ",\"spo2\":";
  json += String(spo2);

  json += ",\"temperature\":";
  json += String(temperature);

  json += ",\"humidity\":";
  json += String(humidity);

  json += "}";

  server.send(200, "application/json", json);
}

// ---------------- SETUP ----------------

void setup() {

  Serial.begin(115200);

  Wire.begin(D2, D1);

  dht.begin();

  // ---------------- WIFI ----------------

  WiFi.begin(ssid, password);

  Serial.print("Connecting WiFi");

  while (WiFi.status() != WL_CONNECTED) {

    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.println("WiFi Connected");


  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  // ---------------- MAX30100 ----------------

  if (!pox.begin()) {

    Serial.println("MAX30100 FAILED");

  } else {

    Serial.println("MAX30100 SUCCESS");
  }

  pox.setIRLedCurrent(MAX30100_LED_CURR_7_6MA);

  // ---------------- WEB ROUTES ----------------

  server.on("/", handleRoot);

  // JSON API
  server.on("/data", handleData);

  server.begin();

  Serial.println("Web Server Started");

// Serial.begin(115200);

// WiFi.mode(WIFI_STA);

// WiFi.begin(ssid, password);

// Serial.println("");
// Serial.print("Connecting to WiFi");

// while (WiFi.status() != WL_CONNECTED) {
//   delay(500);
//   Serial.print(".");
// }

// Serial.println("");
// Serial.println("WiFi Connected Successfully");

// Serial.print("IP Address: ");
// Serial.println(WiFi.localIP());
}


// ---------------- LOOP ----------------

void loop() {

  // Handle webpage requests
  server.handleClient();

  // VERY IMPORTANT FOR MAX30100
  pox.update();

  // Read sensors every 1 second
  if (millis() - tsLastReport > 1000) {

    float hr = pox.getHeartRate();
    float ox = pox.getSpO2();

    // Finger detection
    if (hr > 45 && hr < 120 && ox > 80 && ox <= 100) {

      heartRate = hr;
      spo2 = ox;

    } else {

      heartRate = 0;
      spo2 = 0;
    }

    // Read DHT11
    temperature = dht.readTemperature();
    humidity = dht.readHumidity();
    if (isnan(temperature)) {
  temperature = 0;
}

if (isnan(humidity)) {
  humidity = 0;
}

    // Serial Monitor
    Serial.print("HR: ");
    Serial.print(heartRate);

    Serial.print(" SpO2: ");
    Serial.print(spo2);

    Serial.print(" Temp: ");
    Serial.print(temperature);

    Serial.print(" Humidity: ");
    Serial.println(humidity);

    tsLastReport = millis();
  }
}

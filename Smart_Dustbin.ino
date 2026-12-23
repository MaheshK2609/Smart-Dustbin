/*
 * Smart Dustbin - NodeMCU ESP8266
 * HC-SR04 fill monitoring, DHT11 environmental monitoring,
 * built-in LED full-bin alert, and a local Wi-Fi dashboard.
 */
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <DHT.h>
#include <math.h>

const uint8_t TRIG_PIN = D5;  // GPIO14
const uint8_t ECHO_PIN = D6;  // GPIO12, through voltage divider
const uint8_t DHT_PIN = D2;   // GPIO4
const uint8_t ALERT_PIN = LED_BUILTIN;  // Active LOW on NodeMCU

const unsigned long SAMPLE_INTERVAL = 2500; // milliseconds
const float EMPTY_DISTANCE_CM = 16.0;
const float FULL_DISTANCE_CM = 2.0;
const float FULL_THRESHOLD = 85.0;

// Public demo network credentials, not your home Wi-Fi password.
const char* AP_SSID = "SmartDustbin";
const char* AP_PASSWORD = "dustbin123";

DHT dht(DHT_PIN, DHT11);
ESP8266WebServer server(80);
unsigned long lastSample = 0;
float distanceCm = NAN;
float fillPercent = NAN;
float temperatureC = NAN;
float humidity = NAN;
bool isFull = false;

const char DASHBOARD[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Smart Dustbin</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#eef3f1;color:#18352a;
font-family:system-ui,sans-serif;padding:24px}main{max-width:720px;margin:auto}
h1{margin:0 0 8px;font-size:clamp(28px,5vw,40px)}p{color:#53675e}
.card{background:white;border:1px solid #d6e2dc;border-radius:16px;
padding:24px;margin:16px 0}.label{font-size:13px;color:#53675e}
.value{font-size:42px;font-weight:700;margin:8px 0}
.track{height:18px;border-radius:12px;background:#e3ece7;overflow:hidden}
#bar{height:100%;width:0;background:#198754;transition:width .3s}
#status{font-weight:700;color:#198754}.grid{display:grid;
grid-template-columns:repeat(auto-fit,minmax(135px,1fr));gap:12px}
.metric{padding:15px;background:#f4f7f5;border-radius:12px}
.metric strong{display:block;font-size:23px;margin-top:6px}
small{color:#53675e} .warning{color:#b91c1c!important}
</style>
</head>
<body><main>
<h1>Smart Dustbin</h1><p>ESP8266 waste level and environmental monitoring</p>
<section class="card">
<div class="label">Waste fill level</div><div class="value" id="fill">--</div>
<div class="track"><div id="bar"></div></div>
<p id="status" role="status">Waiting for sensor data</p>
</section>
<section class="card grid">
<div class="metric"><span class="label">Distance</span><strong id="distance">--</strong></div>
<div class="metric"><span class="label">Temperature</span><strong id="temp">--</strong></div>
<div class="metric"><span class="label">Humidity</span><strong id="humidity">--</strong></div>
</section>
<small id="connection">Connecting...</small>
</main>
<script>
function display(value, unit) {
  return typeof value === 'number' ? value.toFixed(1) + unit : '--';
}
async function refresh() {
  const status = document.getElementById('status');
  const bar = document.getElementById('bar');
  try {
    const response = await fetch('/data', {cache:'no-store'});
    if (!response.ok) throw new Error('HTTP error');
    const d = await response.json();
    document.getElementById('fill').textContent = display(d.fill, '%');
    document.getElementById('distance').textContent = display(d.distance, ' cm');
    document.getElementById('temp').textContent = display(d.temperature, ' C');
    document.getElementById('humidity').textContent = display(d.humidity, '%');
    bar.style.width = d.fill === null ? '0%' : d.fill + '%';
    bar.style.background = d.full ? '#b91c1c' : '#198754';
    status.textContent = d.fill === null ? 'Distance reading unavailable' :
                         d.full ? 'FULL: Empty the dustbin' : 'Bin has space';
    status.classList.toggle('warning', d.fill === null || d.full);
    document.getElementById('connection').textContent = 'Connected | updates every 2.5 seconds';
  } catch (error) {
    for (const id of ['fill','distance','temp','humidity'])
      document.getElementById(id).textContent = '--';
    bar.style.width = '0%';
    status.textContent = 'Dashboard disconnected';
    status.classList.add('warning');
    document.getElementById('connection').textContent = 'Retrying connection...';
  }
  setTimeout(refresh, 2500);
}
refresh();
</script></body></html>
)HTML";

float readDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  unsigned long duration = pulseIn(ECHO_PIN, HIGH, 30000UL);
  // Timeout or reading outside the sensor's nominal range.
  if (duration == 0) return NAN;
  float distance = duration * 0.0343f / 2.0f;
  if (distance < 2.0f || distance > 400.0f) return NAN;
  return distance;
}

void sampleSensors() {
  distanceCm = readDistance();
  temperatureC = dht.readTemperature();
  humidity = dht.readHumidity();

  if (isnan(distanceCm)) {
    fillPercent = NAN;
    isFull = false;
  } else {
    fillPercent = 100.0f * (EMPTY_DISTANCE_CM - distanceCm) /
                  (EMPTY_DISTANCE_CM - FULL_DISTANCE_CM);
    fillPercent = constrain(fillPercent, 0.0f, 100.0f);
    isFull = fillPercent >= FULL_THRESHOLD;
  }
  // LED is active LOW. An invalid reading is not reported as a full bin.
  digitalWrite(ALERT_PIN, isFull ? LOW : HIGH);
  Serial.printf("Distance: %.1f cm | Fill: %.1f%% | Temp: %.1f C | RH: %.1f%% | %s\n",
                distanceCm, fillPercent, temperatureC, humidity,
                isnan(distanceCm) ? "INVALID" : (isFull ? "FULL" : "OK"));
}

String jsonNumber(float value) {
  return isfinite(value) ? String(value, 1) : String("null");
}

void handleData() {
  String json = "{\"distance\":" + jsonNumber(distanceCm);
  json += ",\"fill\":" + jsonNumber(fillPercent);
  json += ",\"temperature\":" + jsonNumber(temperatureC);
  json += ",\"humidity\":" + jsonNumber(humidity);
  json += ",\"full\":";
  json += isFull ? "true" : "false";
  json += "}";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT);
  digitalWrite(TRIG_PIN, LOW);
  pinMode(ECHO_PIN, INPUT);
  pinMode(ALERT_PIN, OUTPUT);
  digitalWrite(ALERT_PIN, HIGH);
  dht.begin();
  WiFi.mode(WIFI_AP);
  bool apStarted = WiFi.softAP(AP_SSID, AP_PASSWORD);
  if (apStarted) {
    Serial.print("Dashboard: http://");
    Serial.println(WiFi.softAPIP());
  } else {
    Serial.println("Wi-Fi AP failed; local LED monitoring continues.");
  }
  server.on("/", HTTP_GET, []() {
    server.send_P(200, PSTR("text/html; charset=utf-8"), DASHBOARD);
  });
  server.on("/data", HTTP_GET, handleData);
  server.begin();
  lastSample = millis(); // Allow DHT11 startup time before first measurement.
}

void loop() {
  server.handleClient();
  unsigned long now = millis();
  if (now - lastSample >= SAMPLE_INTERVAL) {
    lastSample = now;
    sampleSensors();
  }
  yield();
}

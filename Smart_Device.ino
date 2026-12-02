
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <SoftwareSerial.h>
#include <TinyGPS++.h>

// ---------------- PIN CONFIGURATION ----------------

#define GPS_RX 14
#define GPS_TX 12

#define GSM_RX 13
#define GSM_TX 15

#define BUTTON_PIN 5
#define RELAY_PIN 4
#define BUZZER_PIN 16

// Change to LOW if your relay module is active LOW
#define RELAY_ON HIGH
#define RELAY_OFF LOW

// ---------------- WIFI CONFIGURATION ----------------

const char* ssid = "SMART DEVICE";
const char* password = "12345678";

// ---------------- GSM CONFIGURATION ----------------

// Replace with your mobile number
String phoneNumber = "+91XXXXXXXXXX";

// ---------------- SERIAL CONFIGURATION ----------------

SoftwareSerial gpsSerial(GPS_RX, GPS_TX);
SoftwareSerial gsmSerial(GSM_RX, GSM_TX);

TinyGPSPlus gps;

ESP8266WebServer server(80);

// ---------------- SYSTEM VARIABLES ----------------

bool buzzerState = false;
bool relayState = false;
bool emergencySent = false;

int buttonPressCount = 0;

bool lastButtonState = HIGH;
unsigned long lastDebounceTime = 0;

const unsigned long debounceDelay = 50;

// GPS information
double latitude = 0;
double longitude = 0;

bool gpsAvailable = false;

// ---------------- GPS FUNCTION ----------------

void readGPS() {

  gpsSerial.listen();

  while (gpsSerial.available()) {
    gps.encode(gpsSerial.read());
  }

  if (gps.location.isValid() &&
      gps.location.age() < 5000) {

    latitude = gps.location.lat();
    longitude = gps.location.lng();

    gpsAvailable = true;
  }
}

// ---------------- GSM FUNCTION ----------------

void sendSMS(String message) {

  gsmSerial.listen();

  delay(300);

  gsmSerial.println("AT");
  delay(1000);

  gsmSerial.println("AT+CMGF=1");
  delay(1000);

  gsmSerial.print("AT+CMGS=\"");
  gsmSerial.print(phoneNumber);
  gsmSerial.println("\"");

  delay(1000);

  gsmSerial.print(message);

  delay(500);

  gsmSerial.write(26);

  delay(5000);

  gsmSerial.listen();
}

// ---------------- EMERGENCY ALERT ----------------

void emergencyAlert() {

  buzzerState = true;

  digitalWrite(BUZZER_PIN, HIGH);

  readGPS();

  String message;

  message = "EMERGENCY ALERT!\n";
  message += "Smart Device activated.\n";

  if (gpsAvailable) {

    message += "Latitude: ";
    message += String(latitude, 6);

    message += "\nLongitude: ";
    message += String(longitude, 6);

    message += "\nLocation: https://maps.google.com/?q=";
    message += String(latitude, 6);
    message += ",";
    message += String(longitude, 6);

  } else {

    message += "GPS location unavailable.";

  }

  sendSMS(message);

  emergencySent = true;

  Serial.println("Emergency SMS sent.");
}

// ---------------- BUTTON CONTROL ----------------

void checkButton() {

  bool reading = digitalRead(BUTTON_PIN);

  if (reading != lastButtonState) {
    lastDebounceTime = millis();
  }

  if ((millis() - lastDebounceTime) > debounceDelay) {

    static bool buttonHandled = false;

    if (reading == LOW && !buttonHandled) {

      buttonHandled = true;

      buttonPressCount++;

      Serial.print("Button Press: ");
      Serial.println(buttonPressCount);

      if (buttonPressCount == 1) {

        emergencyAlert();

      }

      else if (buttonPressCount == 2) {

        relayState = true;

        digitalWrite(RELAY_PIN, RELAY_ON);

        Serial.println("Relay ON");

      }

      else if (buttonPressCount >= 3) {

        buttonPressCount = 0;

        buzzerState = false;
        relayState = false;
        emergencySent = false;

        digitalWrite(BUZZER_PIN, LOW);
        digitalWrite(RELAY_PIN, RELAY_OFF);

        Serial.println("System RESET");

      }
    }

    if (reading == HIGH) {
      buttonHandled = false;
    }
  }

  lastButtonState = reading;
}

// ---------------- WEB DASHBOARD ----------------

const char webpage[] PROGMEM = R"rawliteral(

<!DOCTYPE html>
<html>

<head>

<meta name="viewport" content="width=device-width, initial-scale=1">

<title>SMART DEVICE</title>

<style>

body {
  background: #101820;
  color: white;
  font-family: Arial;
  text-align: center;
  padding: 20px;
}

.container {
  max-width: 450px;
  margin: auto;
}

.card {
  background: #263746;
  padding: 20px;
  margin: 15px 0;
  border-radius: 12px;
}

button {
  padding: 15px 25px;
  margin: 8px;
  border: none;
  border-radius: 8px;
  font-size: 16px;
  cursor: pointer;
}

.on {
  background: #00c853;
  color: white;
}

.off {
  background: #e53935;
  color: white;
}

</style>

</head>

<body>

<div class="container">

<h1>SMART DEVICE</h1>

<p>ESP8266 CONTROL PANEL</p>

<div class="card">

<h2>GPS LOCATION</h2>

<p id="latitude">Latitude: Loading...</p>

<p id="longitude">Longitude: Loading...</p>

<a id="map" href="#" target="_blank">
Open Google Maps
</a>

</div>

<div class="card">

<h2>SYSTEM STATUS</h2>

<p id="emergency">Emergency: OFF</p>

<p id="buzzer">Buzzer: OFF</p>

<p id="relay">Relay: OFF</p>

</div>

<div class="card">

<h2>RELAY CONTROL</h2>

<button class="on" onclick="relayControl(1)">
RELAY ON
</button>

<button class="off" onclick="relayControl(0)">
RELAY OFF
</button>

</div>

<div class="card">

<h2>BUZZER CONTROL</h2>

<button class="on" onclick="buzzerControl(1)">
BUZZER ON
</button>

<button class="off" onclick="buzzerControl(0)">
BUZZER OFF
</button>

</div>

<button class="off" onclick="resetSystem()">
RESET SYSTEM
</button>

</div>

<script>

function updateStatus() {

 fetch('/status')

 .then(response => response.json())

 .then(data => {

 document.getElementById('latitude').innerHTML =
 "Latitude: " + data.lat;

 document.getElementById('longitude').innerHTML =
 "Longitude: " + data.lng;

 document.getElementById('map').href =
 "https://maps.google.com/?q=" + data.lat + "," + data.lng;

 document.getElementById('emergency').innerHTML =
 "Emergency: " + (data.emergency ? "ON" : "OFF");

 document.getElementById('buzzer').innerHTML =
 "Buzzer: " + (data.buzzer ? "ON" : "OFF");

 document.getElementById('relay').innerHTML =
 "Relay: " + (data.relay ? "ON" : "OFF");

 });

}

function relayControl(state) {

 fetch('/relay?state=' + state)
 .then(() => updateStatus());

}

function buzzerControl(state) {

 fetch('/buzzer?state=' + state)
 .then(() => updateStatus());

}

function resetSystem() {

 fetch('/reset')
 .then(() => updateStatus());

}

setInterval(updateStatus, 1000);

updateStatus();

</script>

</body>
</html>

)rawliteral";

// ---------------- WEB SERVER FUNCTIONS ----------------

void setupWebServer() {

  server.on("/", []() {

    server.send_P(200, "text/html", webpage);

  });

  server.on("/status", []() {

    String json = "{";

    json += "\"lat\":" + String(latitude, 6) + ",";
    json += "\"lng\":" + String(longitude, 6) + ",";
    json += "\"gps\":" + String(gpsAvailable ? "true" : "false") + ",";
    json += "\"emergency\":" + String(emergencySent ? "true" : "false") + ",";
    json += "\"buzzer\":" + String(buzzerState ? "true" : "false") + ",";
    json += "\"relay\":" + String(relayState ? "true" : "false");

    json += "}";

    server.send(200, "application/json", json);

  });

  server.on("/relay", []() {

    if (server.hasArg("state")) {

      relayState = server.arg("state").toInt();

      digitalWrite(
        RELAY_PIN,
        relayState ? RELAY_ON : RELAY_OFF
      );

    }

    server.send(200, "text/plain", "OK");

  });

  server.on("/buzzer", []() {

    if (server.hasArg("state")) {

      buzzerState = server.arg("state").toInt();

      digitalWrite(
        BUZZER_PIN,
        buzzerState ? HIGH : LOW
      );

    }

    server.send(200, "text/plain", "OK");

  });

  server.on("/reset", []() {

    buttonPressCount = 0;

    buzzerState = false;
    relayState = false;
    emergencySent = false;

    digitalWrite(BUZZER_PIN, LOW);
    digitalWrite(RELAY_PIN, RELAY_OFF);

    server.send(200, "text/plain", "SYSTEM RESET");

  });

  server.begin();

}

// ---------------- SETUP ----------------

void setup() {

  Serial.begin(115200);

  gpsSerial.begin(9600);
  gsmSerial.begin(9600);

  pinMode(BUTTON_PIN, INPUT_PULLUP);

  pinMode(RELAY_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(RELAY_PIN, RELAY_OFF);
  digitalWrite(BUZZER_PIN, LOW);

  Serial.println();
  Serial.println("SMART DEVICE STARTING...");

  // Create Wi-Fi hotspot

  WiFi.mode(WIFI_AP);

  WiFi.softAP(ssid, password);

  Serial.println("WiFi Hotspot Started");

  Serial.print("IP Address: ");

  Serial.println(WiFi.softAPIP());

  // Start dashboard

  setupWebServer();

  Serial.println("Dashboard Ready");

  Serial.println("SMART DEVICE INITIALIZED");

}

// ---------------- MAIN LOOP ----------------

void loop() {

  readGPS();

  checkButton();

  server.handleClient();

}

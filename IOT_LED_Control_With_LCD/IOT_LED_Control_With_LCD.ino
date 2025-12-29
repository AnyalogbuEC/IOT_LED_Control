#include <ESP8266WiFi.h>
#include <WiFiClient.h>
#include <ESP8266WebServer.h>
#include <ArduinoJson.h>
#include <LiquidCrystal_I2C.h>

// SDA_PIN D2
// SCL_PIN D1


LiquidCrystal_I2C lcd(0x27, 20, 4);

const char* ssid = "AECH";
const char* password = "echa@admin";
const int ledPin = D7;
bool ledState = LOW;

ESP8266WebServer server(80);

// --- Web Content ---
const char* HTML_CONTENT = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <title>IoT LED Toggle</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <style>
    body {
      font-family: Arial, sans-serif;
      text-align: center;
      margin-top: 50px;
      background-color: #f0f0f0;
    }
    h1 {
      color: #333;
    }
    button {
      background-color: #4CAF50;
      color: white;
      padding: 15px 30px;
      font-size: 20px;
      border: none;
      cursor: pointer;
      border-radius: 5px;
      box-shadow: 2px 2px 5px rgba(0,0,0,0.2);
      transition: background-color 0.3s ease;
    }
    button:hover {
      background-color: #45a049;
    }
    button:disabled {
      background-color: #cccccc;
      cursor: not-allowed;
    }
    .status {
      font-size: 18px;
      margin-top: 20px;
      color: #555;
    }
  </style>
</head>
<body>
  <h1>IoT LED Control</h1>
  <p id="ledStatus" class="status">{{LED_STATUS_PLACEHOLDER}}</p>
  <p><button id="toggleButton">{{BUTTON_TEXT_PLACEHOLDER}}</button></p>

  <script>
    const ledStatusElement = document.getElementById('ledStatus');
    const toggleButton = document.getElementById('toggleButton');

    async function updateLedStatus() {
      try {
        const response = await fetch('/status'); 
        const data = await response.json();    
        if (data.status === 'ON') {
          ledStatusElement.textContent = 'LED is currently: ON';
          toggleButton.textContent = 'Turn LED OFF';
        } else {
          ledStatusElement.textContent = 'LED is currently: OFF';
          toggleButton.textContent = 'Turn LED ON';
        }
      } catch (error) {
        console.error('Error fetching LED status:', error);
              }
    }
  
    async function toggleLed() {
      toggleButton.disabled = true;
      try {
        const response = await fetch('/toggle', {
          method: 'POST', 
          headers: { 'Content-Type': 'application/json' },
          body: JSON.stringify({}) 
        });
        const data = await response.json(); 
        if (data.status === 'ON') {
          ledStatusElement.textContent = 'LED is currently: ON';
          toggleButton.textContent = 'Turn LED OFF';
        } else {
          ledStatusElement.textContent = 'LED is currently: OFF';
          toggleButton.textContent = 'Turn LED ON';
        }
      } catch (error) {
        console.error('Error toggling LED:', error);
        ledStatusElement.textContent = 'Error: Could not toggle';
        toggleButton.textContent = 'Retry Toggle';
      } finally { 
        toggleButton.disabled = false; 
      }
    }

    toggleButton.addEventListener('click', toggleLed);
    window.onload = updateLedStatus;
    setInterval(updateLedStatus, 3000); 

  </script>
</body>
</html>
)rawliteral";
// End of the raw string literal


void handleRoot() {
  String dynamicHtml = HTML_CONTENT;
  if (ledState == HIGH) {
    dynamicHtml.replace("{{LED_STATUS_PLACEHOLDER}}", "LED is currently: ON");
    dynamicHtml.replace("{{BUTTON_TEXT_PLACEHOLDER}}", "Turn LED OFF");
  } else {
    dynamicHtml.replace("{{LED_STATUS_PLACEHOLDER}}", "LED is currently: OFF");
    dynamicHtml.replace("{{BUTTON_TEXT_PLACEHOLDER}}", "Turn LED ON");
  }
  server.send(200, "text/html", dynamicHtml);
}

void handleToggle() {
  if (server.method() != HTTP_POST) {
    server.send(405, "text/plain", "Method Not Allowed");
    return;
  }
  ledState = !ledState;
  digitalWrite(ledPin, ledState);
  if (ledState == 0) {
    Serial.println("LED is OFF");
    lcd.setCursor(0, 3);
    lcd.print("LED is OFF");
  } else {
    Serial.println("LED is ON ");
    lcd.setCursor(0, 3);
    lcd.print("LED is ON ");
  }
  StaticJsonDocument<64> doc;
  doc["status"] = (ledState == HIGH ? "ON" : "OFF");
  String responseJson;
  serializeJson(doc, responseJson);
  server.send(200, "application/json", responseJson);
}

void handleGetStatus() {
  if (server.method() != HTTP_GET) {
    server.send(405, "text/plain", "Method Not Allowed");
    return;
  }


  StaticJsonDocument<64> doc;
  doc["status"] = (ledState == HIGH ? "ON" : "OFF");
  String responseJson;
  serializeJson(doc, responseJson);
  server.send(200, "application/json", responseJson);
}

void setup() {
  Serial.begin(9600);
  pinMode(ledPin, OUTPUT);
  lcd.init();
  lcd.backlight();
  lcd.clear();
  digitalWrite(ledPin, ledState);
  Serial.print("Connecting to ");
  lcd.setCursor(0, 0);
  lcd.print("Connecting to ");
  lcd.setCursor(0, 1);
  lcd.print(ssid);
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    lcd.setCursor(0, 2);
    lcd.print("......");
  }
  Serial.println("");
  lcd.clear();
  Serial.println("WiFi connected");
  lcd.setCursor(0, 0);
  lcd.print("WiFi connected");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
  lcd.setCursor(0, 1);
  lcd.print("IP Address: ");
  lcd.setCursor(0, 2);
  lcd.print(WiFi.localIP());
  server.on("/", handleRoot);
  server.on("/toggle", HTTP_POST, handleToggle);
  server.on("/status", HTTP_GET, handleGetStatus);
  server.onNotFound([]() {
    server.send(404, "text/plain", "Not Found");
  });
  server.begin();
  if (ledState == 0) {
    Serial.println("LED is OFF");
    lcd.setCursor(0, 3);
    lcd.print("LED is OFF");
  } else {
    Serial.println("LED is ON ");
    lcd.setCursor(0, 3);
    lcd.print("LED is ON ");
  }
}

void loop() {
  // server.handleClient();
  // if (WiFi.status() != WL_CONNECTED) {
  //   Serial.println("ok");
  // }
  if (WiFi.status() != WL_CONNECTED) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("WiFi disconnected");
    lcd.setCursor(0, 1);
    lcd.print("Retrying ....");
    delay(300);
  } else {
    server.handleClient();
    lcd.clear();
    // Serial.println("");
    // Serial.println("WiFi connected");
    lcd.setCursor(0, 0);
    lcd.print("WiFi connected");
    // Serial.print("IP Address: ");
    // Serial.println(WiFi.localIP());
    lcd.setCursor(0, 1);
    lcd.print("IP Address: ");
    lcd.setCursor(0, 2);
    lcd.print(WiFi.localIP());
    if (ledState == 0) {
      // Serial.println("LED is OFF");
      lcd.setCursor(0, 3);
      lcd.print("LED is OFF");
    } else {
      // Serial.println("LED is ON ");
      lcd.setCursor(0, 3);
      lcd.print("LED is ON ");
    }
    delay(300);
  }
  
}

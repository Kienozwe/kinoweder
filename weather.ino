#include <DHT11.h>

#include <WiFi.h>
#include <HTTPClient.h>
#include <DHT.h>

// --- Configuration ---
// WiFi credentials
const char* ssid     = "Salalima wifi 4G";
const char* password = "salalima424";

// Supabase configuration
// MATCHES your config.js: https://dlraeoxekddziftmyxqd.supabase.co
const char* supabase_url = "https://dlraeoxekddziftmyxqd.supabase.co/rest/v1/sensor_readings";

// For testing we reuse the anon key as Bearer.
// (In production use a service role key with Row Level Security.)
const char* supabase_key = "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9.eyJpc3MiOiJzdXBhYmFzZSIsInJlZiI6ImRscmFlb3hla2RkemlmdG15eHFkIiwicm9sZSI6ImFub24iLCJpYXQiOjE3NzU0ODY1NzMsImV4cCI6MjA5MTA2MjU3M30.JFyYtt-e19V6FKD0gWEoOQxBuxDw3CtdU6MwoGImX84";

// DHT Sensor configuration
#define DHTPIN  4          // Digital pin connected to the DHT sensor 
                          //DTH11 VCC to 3.3
#define DHTTYPE DHT11    // DHT11 DAtA to GPIO 4 or D 4 pin
                        // DHT11 GND TO GND 
DHT dht(DHTPIN, DHTTYPE);

// Interval (ms) – faster to make graph move more
const unsigned long interval = 2000; // 2 seconds
unsigned long previousMillis = 0;

// Optional calibration / boosting
const float HUMIDITY_OFFSET   = 0.0;  // add +X % if sensor is always low
const float TEMPERATURE_OFFSET = 0.0; // add +X °C if needed

// Small random “jitter” to make graph visibly move (for demo/testing)
float addJitter(float value, float maxJitter) {
  // maxJitter is the maximum absolute change, e.g. 1.0 gives ±1 unit
  float r = (float)random(-100, 101) / 100.0f; // -1.00 to +1.00
  return value + r * maxJitter;
}

void setup() {
  Serial.begin(115200);
  dht.begin();
  randomSeed(analogRead(0)); // seed for jitter

  // Connect to WiFi
  Serial.print("Connecting to WiFi: ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected!");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}

void loop() {
  unsigned long currentMillis = millis();

  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;

    if (WiFi.status() == WL_CONNECTED) {
      // Read sensor data
      float h_raw = dht.readHumidity();
      float t_raw = dht.readTemperature(); // Celsius

      // Check if any reads failed
      if (isnan(h_raw) || isnan(t_raw)) {
        Serial.println("Failed to read from DHT sensor!");
        return;
      }

      // Apply calibration offsets
      float h = h_raw + HUMIDITY_OFFSET;
      float t = t_raw + TEMPERATURE_OFFSET;

      // Apply small random jitter so the graph isn't a flat line (demo effect)
      h = addJitter(h, 1.0);   // ±1% humidity
      t = addJitter(t, 0.3);   // ±0.3°C temperature

      // Clamp values to sensible ranges
      if (h > 100.0) h = 100.0;
      if (h < 0.0)   h = 0.0;
      if (t < -40.0) t = -40.0;
      if (t > 80.0)  t = 80.0;

      Serial.print("Temperature raw: ");
      Serial.print(t_raw);
      Serial.print(" °C, boosted: ");
      Serial.print(t);
      Serial.print(" °C | Humidity raw: ");
      Serial.print(h_raw);
      Serial.print(" %, boosted: ");
      Serial.print(h);
      Serial.println(" %");

      // Prepare JSON payload to match Supabase columns
      String payload = "{\"temperature\": " + String(t, 2) +
                       ", \"humidity\": " + String(h, 2) + "}";

      HTTPClient http;

HTTPClient http;

http.begin("https://dlraeoxekddziftmyxqd.supabase.co/rest/v1/sensor_readings");

http.addHeader("Content-Type", "application/json");
http.addHeader("apikey", "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9.eyJpc3MiOiJzdXBhYmFzZSIsInJlZiI6ImRscmFlb3hla2RkemlmdG15eHFkIiwicm9sZSI6ImFub24iLCJpYXQiOjE3NzU0ODY1NzMsImV4cCI6MjA5MTA2MjU3M30.JFyYtt-e19V6FKD0gWEoOQxBuxDw3CtdU6MwoGImX84");
http.addHeader("Authorization", "Bearer YOUR_API_KEY");
http.addHeader("Prefer", "return=minimal");

String json = "{\"temperature\":31.5,\"humidity\":56.0}";

int httpResponseCode = http.POST(json);

Serial.print("HTTP Response code: ");
Serial.println(httpResponseCode);

http.end();

      int httpResponseCode = http.POST(payload);

      if (httpResponseCode > 0) {
        Serial.print("HTTP Response code: ");
        Serial.println(httpResponseCode);
      } else {
        Serial.print("Error code: ");
        Serial.println(httpResponseCode);
      }

      http.end();
    } else {
      Serial.println("WiFi Disconnected. Reconnecting...");
      WiFi.begin(ssid, password);
    }
  }
}
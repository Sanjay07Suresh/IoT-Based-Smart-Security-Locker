#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

// Define GPIO pins
const int relayPin = 23;             // Pin connected to optocoupler or SSR input
const int proximitySensorPin = 34;   // Change this to a GPIO pin for digital input
const int trigPin = 5;               // Pin connected to the Trig of the ultrasonic sensor
const int echoPin = 18;              // Pin connected to the Echo of the ultrasonic sensor

// WiFi credentials
const char* ssid = "yourSSID";
const char* password = "yourPassword";

// Server endpoint
const char* serverName = "http://yourserver.com/api/locker"; // Replace with your actual server URL

// Variables for ultrasonic sensor
long duration;
int distance;

// Function to initialize ultrasonic sensor pins
void setupUltrasonicSensor() {
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
}

// Function to measure distance using the ultrasonic sensor
long measureDistance() {
  // Clear the trigPin
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  
  // Set the trigPin HIGH for 10 microseconds to initiate measurement
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  
  // Measure the pulse width on the echoPin
  duration = pulseIn(echoPin, HIGH);
  
  // Calculate the distance in centimeters
  distance = duration * 0.0344 / 2;
  
  return distance;
}

// Function to check if the locker is closed using the proximity sensor
bool isLockerClosed() {
  int sensorValue = digitalRead(proximitySensorPin);
  Serial.println("Proximity Sensor Value: " + String(sensorValue));
  return sensorValue == LOW; // Assuming LOW means the locker is closed
}

void setup() {
  // Initialize Serial Monitor
  Serial.begin(115200);

  // Initialize Relay Pin as Output
  pinMode(relayPin, OUTPUT);
  digitalWrite(relayPin, LOW);  // Ensure relay is initially OFF

  // Initialize Proximity Sensor Pin
  pinMode(proximitySensorPin, INPUT); // Configure the sensor pin as input

  // Initialize Ultrasonic Sensor
  setupUltrasonicSensor();

  // Connect to WiFi
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi...");
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
  }
  Serial.println("Connected to WiFi!");
}

void loop() {
  // Create an HTTP client to send the request
  HTTPClient http;

  // Create a JSON document for sending the lock/unlock request
  StaticJsonDocument<200> doc;
  doc["mobile_number"] = "1234567890"; // Example mobile number
  doc["password"] = "123456";          // Example password

  // Convert JSON to string
  String jsonRequest;
  serializeJson(doc, jsonRequest);

  // Send HTTP POST request to unlock the locker
  http.begin(serverName);
  http.addHeader("Content-Type", "application/json");
  int httpResponseCode = http.POST(jsonRequest);

  // Handle the server response
  if (httpResponseCode > 0) {
    String response = http.getString();
    Serial.println("Response: " + response);

    // Check if the server returns "Authenticated"
    if (response == "Authenticated") {
      Serial.println("Unlocking Locker...");
      digitalWrite(relayPin, HIGH);  // Unlock the locker
      delay(2000);                   // Keep relay ON for 2 seconds
    } else {
      Serial.println("Invalid password or mobile number!");
    }
  } else {
    Serial.println("Error in HTTP request. Code: " + String(httpResponseCode));
  }

  // Lock the locker if it is closed, based on the proximity sensor
  if (isLockerClosed()) {
    Serial.println("Locker is closed, locking it now...");
    digitalWrite(relayPin, LOW);  // Lock the locker
    Serial.println("Locker Locked!");
  }

  // Measure the distance using the ultrasonic sensor and send notification if an object is placed
  long objectDistance = measureDistance();
  if (objectDistance < 35) {
    Serial.println("Object Placed");

    // Create JSON payload for object placed notification
    StaticJsonDocument<200> notificationDoc;
    notificationDoc["object_detected"] = "Yes";
    String notificationJson;
    serializeJson(notificationDoc, notificationJson);

    // Send notification via HTTP POST
    http.begin("http://yourserver.com/api/notify");  // Update with your actual server URL for notification
    http.addHeader("Content-Type", "application/json");
    http.POST(notificationJson);
  } else {
    Serial.println("Object Not Placed");
  }

  // End HTTP request
  http.end();

  delay(1000);  // Add a delay for smoother operation
}

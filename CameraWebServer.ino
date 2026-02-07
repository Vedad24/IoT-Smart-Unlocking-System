#include "esp_camera.h"
#include <WiFi.h>
#include <ESP32Servo.h>
#include "esp_http_server.h"
#include "board_config.h"
#include <HTTPClient.h>

#define SERVO_PIN 1 
#define TRIG_PIN 41
#define ECHO_PIN 42
#define THRESHOLD_CM 30
#define LedRED 2
#define LedGREEN 38

bool servoUnlocked = false;
bool objectDetected = false;
uint32_t photoCount = 0; // Used to tell the website there is a new photo

const char *ssid = "VedoNet";
const char *password = "vildy4life";

Servo myServo;

// --- HTML Interface with Auto-Refresh ---
static const char PROGMEM INDEX_HTML[] = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <title>S3 Smart Lock</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">

  <style>
    * {
      box-sizing: border-box;
    }

    body {
      margin: 0;
      font-family: "Segoe UI", system-ui, sans-serif;
      background: linear-gradient(135deg, #0f2027, #203a43, #2c5364);
      min-height: 100vh;
      display: flex;
      align-items: center;
      justify-content: center;
      color: white;
    }

    .container {
      width: 100%;
      max-width: 420px;
      background: rgba(255, 255, 255, 0.08);
      backdrop-filter: blur(12px);
      padding: 20px;
      border-radius: 18px;
      box-shadow: 0 10px 30px rgba(0,0,0,0.4);
    }

    h1 {
      margin-top: 0;
      text-align: center;
      font-size: 1.8rem;
    }

    .status {
      text-align: center;
      font-size: 0.9rem;
      color: #ccc;
      margin-bottom: 12px;
    }

    .camera-wrapper {
      position: relative;
      border-radius: 12px;
      overflow: hidden;
      border: 2px solid rgba(255,255,255,0.2);
    }

    img {
      width: 100%;
      display: block;
    }

    .lock-state {
      text-align: center;
      margin: 15px 0;
      font-size: 1.1rem;
      font-weight: bold;
    }

    .lock {
      color: #ff4d4d;
    }

    .unlock {
      color: #4caf50;
    }

    .button {
      width: 100%;
      padding: 14px;
      font-size: 1.1rem;
      font-weight: bold;
      border: none;
      border-radius: 12px;
      cursor: pointer;
      transition: all 0.25s ease;
      background: linear-gradient(135deg, #ff416c, #ff4b2b);
      color: white;
    }

    .button.unlocked {
      background: linear-gradient(135deg, #00c853, #64dd17);
    }

    .button:active {
      transform: scale(0.97);
    }

    footer {
      text-align: center;
      font-size: 0.75rem;
      margin-top: 12px;
      opacity: 0.7;
    }
  </style>
</head>

<body>
  <div class="container">
    <h1>Smart Door Lock</h1>

    <div class="status">Waiting for detection...</div>

    <div class="camera-wrapper">
      <img src="/capture" id="photo">
    </div>

    <div class="lock-state lock" id="lockState">LOCKED</div>

    <button class="button" id="lockButton" onclick="toggleServo()">
      UNLOCK
    </button>

    <footer>ESP32-S3 Security Camera</footer>
  </div>

  <script>
    let lastCount = 0;
    let locked = true;

    function toggleServo() {
      fetch("/servo");

      locked = !locked;

      const button = document.getElementById("lockButton");
      const stateText = document.getElementById("lockState");

      if (locked) {
        button.innerText = "UNLOCK";
        button.classList.remove("unlocked");
        stateText.innerText = "LOCKED";
        stateText.className = "lock-state lock";
      } else {
        button.innerText = "LOCK";
        button.classList.add("unlocked");
        stateText.innerText = "UNLOCKED";
        stateText.className = "lock-state unlock";
      }
    }

    // Check for new photos every second
    setInterval(() => {
      fetch('/check-new')
        .then(r => r.text())
        .then(count => {
          if (parseInt(count) > lastCount) {
            lastCount = parseInt(count);
            document.getElementById('photo').src =
              "/capture?t=" + Date.now();
            document.querySelector('.status').innerText =
              "Last detection: " + new Date().toLocaleTimeString();
          }
        });
    }, 1000);
  </script>
</body>
</html>

)rawliteral";

// --- Server Handlers ---

esp_err_t index_handler(httpd_req_t *req) {
    httpd_resp_set_type(req, "text/html");
    return httpd_resp_send(req, INDEX_HTML, strlen(INDEX_HTML));
}

// Serves a fresh frame whenever requested
esp_err_t capture_handler(httpd_req_t *req) {
    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) return httpd_resp_send_500(req);
    httpd_resp_set_type(req, "image/jpeg");
    esp_err_t res = httpd_resp_send(req, (const char *)fb->buf, fb->len);
    esp_camera_fb_return(fb);
    return res;
}

// Tells the website if a new photo was taken
esp_err_t check_handler(httpd_req_t *req) {
    char countStr[10];
    itoa(photoCount, countStr, 10);
    return httpd_resp_send(req, countStr, strlen(countStr));
}

esp_err_t servo_handler(httpd_req_t *req) {
    servoUnlocked = !servoUnlocked;
    myServo.write(servoUnlocked ? 90 : 0);
    if(servoUnlocked){
      digitalWrite(LedRED,HIGH);
      digitalWrite(LedGREEN,LOW);
    }
    else{
      digitalWrite(LedGREEN,HIGH);
      digitalWrite(LedRED,LOW);
    }
    return httpd_resp_send(req, "OK", HTTPD_RESP_USE_STRLEN);
}

void startMyCustomServer() {
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.server_port = 80;
    httpd_handle_t server = NULL;
    if (httpd_start(&server, &config) == ESP_OK) {
        httpd_uri_t index_uri = { .uri = "/", .method = HTTP_GET, .handler = index_handler };
        httpd_uri_t capture_uri = { .uri = "/capture", .method = HTTP_GET, .handler = capture_handler };
        httpd_uri_t check_uri = { .uri = "/check-new", .method = HTTP_GET, .handler = check_handler };
        httpd_uri_t servo_uri = { .uri = "/servo", .method = HTTP_GET, .handler = servo_handler };
        
        httpd_register_uri_handler(server, &index_uri);
        httpd_register_uri_handler(server, &capture_uri);
        httpd_register_uri_handler(server, &check_uri);
        httpd_register_uri_handler(server, &servo_uri);
    }
}

void uploadPhotoToServer() {
  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb) return;

  HTTPClient http;
  http.begin("http://192.168.68.43:5261/api/detections/upload");
  http.addHeader("Content-Type", "image/jpeg");

  int res = http.POST(fb->buf, fb->len);

  if (res > 0) {
    Serial.println("✅ Uploaded to .NET");
  } else {
    Serial.println("❌ Upload failed");
  }

  http.end();
  esp_camera_fb_return(fb);
}


void setup() {
  Serial.begin(115200);
  
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(LedRED, OUTPUT);
  pinMode(LedGREEN, OUTPUT);

  ESP32PWM::allocateTimer(0);
  myServo.setPeriodHertz(50);
  myServo.attach(SERVO_PIN, 500, 2400); 
  myServo.write(0);

  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM; config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM; config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM; config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM; config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM; config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM; config.pin_href = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM; config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM; config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  config.frame_size = FRAMESIZE_SVGA; 
  config.jpeg_quality = 12;
  config.fb_count = 1;

  if (esp_camera_init(&config) != ESP_OK) return;

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);

  startMyCustomServer();
  Serial.println(WiFi.localIP());
}

void loop() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 26000);
  float distance = (duration * 0.0343) / 2;

  if (distance > 0 && distance < THRESHOLD_CM) {
    if (!objectDetected) {
      objectDetected = true;
      photoCount++; // Increment the counter to signal the website to refresh
      Serial.println("📸 Object Detected! UI will refresh.");
      uploadPhotoToServer();
    }
  } else {
    objectDetected = false;
  }

  delay(200);
}
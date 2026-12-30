// REMOTE (sender) - ESP32-C3 SuperMini and two joysticks

#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

// Put the address of the CAR board here (car.ino prints it).
uint8_t carAddress[] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };

const int LEFT_X  = 0;   // steering
const int LEFT_Y  = 1;   // extra 1
const int RIGHT_X = 3;   // extra 2
const int RIGHT_Y = 4;   // speed
const int LAMP    = 8;   // the board's own blue lamp (LOW = on)

// Set for joysticks with their pins to the middle of the box, as in the video.
// Something moves the wrong way? Change its true to false, or its false to true. Do not touch the wires.
const bool FLIP_STEER = true, FLIP_SPEED = true, FLIP_EXTRA1 = false, FLIP_EXTRA2 = false;

// The same in both programs. Every value is 1000 to 2000, the middle is 1500.
struct Sticks { uint16_t steer, speed, extra1, extra2; };

int center[5];           // where each stick rests, measured at switch-on
volatile bool waiting = false;   // the last packet is still on its way

int readStick(int pin) {
  int sum = 0;
  for (int i = 0; i < 8; i++) sum += analogRead(pin);
  return sum / 8;
}

// Stick position to 1000..2000. A small zone around the middle counts as the middle.
uint16_t toPulse(int pin, bool flip) {
  const int ZONE = 120;
  int v = readStick(pin) - center[pin], out = 0;
  if (v >  ZONE) out = map(v,  ZONE, 4095 - center[pin], 0,  500);
  if (v < -ZONE) out = map(v, -ZONE, -center[pin],       0, -500);
  out = constrain(out, -500, 500);
  return 1500 + (flip ? -out : out);
}

void setup() {
  Serial.begin(115200);
  delay(300);
  for (int pin : { LEFT_X, LEFT_Y, RIGHT_X, RIGHT_Y }) {
    while (true) {                                                            // do not touch the sticks now
      int first = readStick(pin);
      delay(100);
      center[pin] = readStick(pin);
      if (center[pin] > 1800 && center[pin] < 3100 && abs(center[pin] - first) < 40) break;
      Serial.printf("Pin %d reads %d: the stick is touched, or not wired\n", pin, center[pin]);
    }
  }

  WiFi.mode(WIFI_STA);
  WiFi.STA.begin();
  esp_wifi_set_protocol(WIFI_IF_STA, WIFI_PROTOCOL_11B | WIFI_PROTOCOL_11G | WIFI_PROTOCOL_11N | WIFI_PROTOCOL_LR);   // long range
  esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);

  if (esp_now_init() != ESP_OK) { delay(1000); ESP.restart(); }
  esp_now_register_send_cb([](auto, esp_now_send_status_t) { waiting = false; });
  esp_now_peer_info_t car = {};
  memcpy(car.peer_addr, carAddress, 6);
  car.ifidx = WIFI_IF_STA;
  if (esp_now_add_peer(&car) != ESP_OK) Serial.println("Check the car's address");

  esp_now_rate_config_t rate = {};
  rate.phymode = WIFI_PHY_MODE_LR;
  rate.rate = WIFI_PHY_RATE_LORA_250K;                                        // slow, but it reaches far
  if (esp_now_set_peer_rate_config(carAddress, &rate) != ESP_OK) Serial.println("Long range is not on");

  pinMode(LAMP, OUTPUT);
  digitalWrite(LAMP, LOW);   // lamp on: the remote is ready
}

void loop() {
  Sticks s;
  s.steer  = toPulse(LEFT_X,  FLIP_STEER);
  s.speed  = toPulse(RIGHT_Y, FLIP_SPEED);
  s.extra1 = toPulse(LEFT_Y,  FLIP_EXTRA1);
  s.extra2 = toPulse(RIGHT_X, FLIP_EXTRA2);

  static unsigned long sentAt = 0;
  if (!waiting || millis() - sentAt > 200) {                                  // one packet at a time
    waiting = true;
    sentAt = millis();
    bool ok = esp_now_send(carAddress, (uint8_t *)&s, sizeof(s)) == ESP_OK;
    if (!ok) waiting = false;
    digitalWrite(LAMP, ok ? LOW : HIGH);                                      // lamp off: cannot send, check carAddress
  }
  delay(20);                                                                  // up to 50 times a second
}

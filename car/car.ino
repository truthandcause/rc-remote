// CAR (receiver) - ESP32-C3 SuperMini
// Upload this one first. Open the Serial Monitor (115200) and copy the address it prints.

#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

const int STEER_PIN = 3;   // steering servo, signal wire
const int ESC_PIN   = 1;   // ESC, signal wire
const int EXTRA1    = 0;   // free: a servo here follows the left stick, up and down
const int EXTRA2    = 4;   // free: a servo here follows the right stick, left and right
const int LAMP      = 8;   // the board's own blue lamp (LOW = on)

const int CENTER = 1500;                // servo in the middle, motor off
const unsigned long SAFETY_MS = 500;    // no signal for this long: motor off

// The same in both programs. Every value is 1000 to 2000, the middle is 1500.
struct Sticks { uint16_t steer, speed, extra1, extra2; };

volatile uint16_t steer = CENTER, speed_ = CENTER, extra1 = CENTER, extra2 = CENTER;
volatile unsigned long lastSignal = 0;
volatile bool connected = false;

void onReceive(const esp_now_recv_info_t *info, const uint8_t *bytes, int length) {
  Sticks s;
  if (length != sizeof(s) || (info->des_addr[0] & 1)) return;            // wrong size, or sent to everybody: not our remote
  memcpy(&s, bytes, sizeof(s));
  for (uint16_t v : { s.steer, s.speed, s.extra1, s.extra2 })
    if (v < 1000 || v > 2000) return;                                    // not our remote
  steer = s.steer;
  speed_ = s.speed;
  extra1 = s.extra1;
  extra2 = s.extra2;
  lastSignal = millis();
  connected = true;
}

// One servo pulse, in microseconds, 50 times a second.
void pulse(int pin, int us) { ledcWrite(pin, us * 16384UL / 20000); }

void setup() {
  Serial.begin(115200);
  pinMode(LAMP, OUTPUT);
  digitalWrite(LAMP, HIGH);
  for (int pin : { STEER_PIN, ESC_PIN, EXTRA1, EXTRA2 }) {
    ledcAttach(pin, 50, 14);
    pulse(pin, CENTER);                 // the ESC needs "motor off" when it starts
  }

  WiFi.mode(WIFI_STA);
  WiFi.STA.begin();
  esp_wifi_set_protocol(WIFI_IF_STA, WIFI_PROTOCOL_11B | WIFI_PROTOCOL_11G | WIFI_PROTOCOL_11N | WIFI_PROTOCOL_LR);   // long range
  esp_wifi_set_ps(WIFI_PS_NONE);        // always listen
  esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);

  if (esp_now_init() != ESP_OK) { delay(1000); ESP.restart(); }
  esp_now_register_recv_cb(onReceive);
}

void loop() {
  unsigned long last = lastSignal;      // read first: a new signal may arrive at this moment
  bool signal = connected && millis() - last < SAFETY_MS;

  digitalWrite(LAMP, signal ? LOW : HIGH);   // lamp on: connected
  pulse(STEER_PIN, steer);
  pulse(EXTRA1, extra1);
  pulse(EXTRA2, extra2);

  // SAFETY: no signal, motor off. It starts again only after the speed stick was in the middle once.
  static bool armed = false;
  if (!signal) armed = false;
  else if (speed_ == CENTER) armed = true;
  pulse(ESC_PIN, armed ? speed_ : CENTER);

  // Until the remote is found, print this board's address, ready to paste.
  static unsigned long lastPrint = 0;
  if (!connected && millis() - lastPrint > 1000) {
    lastPrint = millis();
    uint8_t a[6];
    WiFi.macAddress(a);
    Serial.printf("0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X\n", a[0], a[1], a[2], a[3], a[4], a[5]);
  }
  delay(5);
}

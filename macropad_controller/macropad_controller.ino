#include <BLE.h>
#include <SPI.h>
#include <ESP32Encoder.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <cmath>
#include <string>

#define SERVICE_UUID "12345678-1234-1234-1234-123456789000"
#define CHARACTERISTIC_UUID "12345678-1234-1234-1234-123456789001"

BLEServer server;
BLECharacteristic keyCharacteristic;

bool deviceConnected = false;
bool restartAdvertising = false;

const int ROWS = 4;
const int COLS = 4;

const int rowPins[ROWS] = {23, 22, 21, 19};
const int colPins[COLS] = {18, 5, 17, 16};

bool keyStates[ROWS][COLS] = {false};

const int CLK_PIN = 32;
const int DT_PIN = 33;
const int SW_PIN = 4;

ESP32Encoder encoder;

int lastCount = 0;
bool lastButtonState = HIGH;
unsigned long lastButtonTime = 0;

#define TFT_CS 27
#define TFT_DC 14
#define TFT_RST 13
#define TFT_MOSI 26
#define TFT_SCLK 25

Adafruit_ST7735 tft = Adafruit_ST7735(
  TFT_CS,
  TFT_DC,
  TFT_RST
);

void setupBLE() {
  Serial.println("Initializing BLE...");

  BTStatus status = BLE.begin("ESP32_Macropad");

  if (!status) {
    Serial.printf("BLE initialization failed: %s\n", status.toString());
    return;
  }

  Serial.println("BLE initialized.");

  server = BLE.createServer();

  if (!server) {
    Serial.println("Failed to create BLE server.");
    return;
  }

  server.onConnect(
    [](BLEServer &server, const BLEConnInfo &conn) {
      deviceConnected = true;
      Serial.println("BLE client connected.");
    }
  );

  server.onDisconnect(
    [](BLEServer &server, const BLEConnInfo &conn, uint8_t reason) {
      deviceConnected = false;
      restartAdvertising = true;

      Serial.println("BLE client disconnected.");
    }
  );

  BLEService service = server.createService(
    BLEUUID(SERVICE_UUID)
  );

  if (!service) {
    Serial.println("Failed to create BLE service.");
    return;
  }

  keyCharacteristic = service.createCharacteristic(
    BLEUUID(CHARACTERISTIC_UUID),
    BLEProperty::Read | BLEProperty::Notify,
    BLEPermission::ReadOpen
  );

  if (!keyCharacteristic) {
    Serial.println("Failed to create BLE characteristic.");
    return;
  }

  status = server.start();

  if (!status) {
    Serial.printf("Server start failed: %s\n", status.toString());
    return;
  }

  Serial.println("BLE server started.");

  BLEAdvertising advertising = BLE.getAdvertising();

  advertising.addServiceUUID(BLEUUID(SERVICE_UUID));
  advertising.setScanResponse(true);

  status = advertising.start();

  if (!status) {
    Serial.printf("Advertising failed: %s\n", status.toString());
    return;
  }

  Serial.println("BLE advertising successfully started.");
  Serial.printf("Device name: %s\n", BLE.getDeviceName().c_str());
}

void setupMatrix(){
  for(int r = 0; r < ROWS; r++){
    pinMode(rowPins[r], INPUT_PULLDOWN);
  }

  for(int c = 0; c < COLS; c++){
    pinMode(colPins[c], OUTPUT);
    digitalWrite(colPins[c], LOW);
  }
}

void scanMatrix(){
  for(int c = 0; c < COLS; c++){
    digitalWrite(colPins[c], HIGH);

    delayMicroseconds(5);

    for(int r = 0; r < ROWS; r++){
      bool pressed = digitalRead(rowPins[r]) == HIGH;

      if(pressed && !keyStates[r][c]){
        keyStates[r][c] = true;

        int keyId = r * COLS + c + 1;

        Serial.printf("Key pressed: %d\n", keyId);

        sendKey(String(keyId));
      }
      else if(!pressed && keyStates[r][c]){
        keyStates[r][c] = false;
      }
    }

    digitalWrite(colPins[c], LOW);
  }
}

void sendKey(String key){
  if(!deviceConnected){
    Serial.println("No BLE connection.");
    return;
  }

  keyCharacteristic.setValue(key);

  BTStatus status = keyCharacteristic.notify();

  if(!status){
    Serial.printf("BLE notification failed: %s\n", status.toString());
    return;
  }

  Serial.println("Sent key: " + key);
}

void setupRotaryEncoder(){
  ESP32Encoder::useInternalWeakPullResistors = puType::up;

  encoder.attachFullQuad(CLK_PIN, DT_PIN);
  encoder.clearCount();
  
  pinMode(SW_PIN, INPUT_PULLUP);
}

void scanRotaryEncoder(){
  long encoderPosition = encoder.getCount();

  int newCount = encoderPosition / 4;

  if(newCount != lastCount){
    String vol_dir;

    if(lastCount < newCount){
      vol_dir = "VOL_UP";
    }
    else{
      vol_dir = "VOL_DOWN";
    }

    int difference = std::abs(newCount - lastCount);

    for(int i = 0; i < difference; i++){
      sendKey(vol_dir);
      Serial.print("volume changed");
    }

    lastCount = newCount;
  }

  bool buttonState = digitalRead(SW_PIN);

  if(buttonState == LOW && lastButtonState == HIGH){
    if(millis() - lastButtonTime > 250){
      sendKey("MEDIA_PLAY_PAUSE");
      lastButtonTime = millis();
    }
  }

  lastButtonState = buttonState;
}

void setupTFT(){
  SPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);

  tft.initR(INITR_BLACKTAB);

  tft.setRotation(1);

  tft.fillScreen(ST77XX_BLACK);

  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(2);
  tft.setTextWrap(false);

  tft.setCursor(15, 50);
  tft.println("Hello World");
}

void setup(){
  Serial.begin(115200);

  setupMatrix();
  setupBLE();
  setupRotaryEncoder();
  setupTFT();
}

void loop(){
  if (restartAdvertising) {
    restartAdvertising = false;

    BTStatus status = server.startAdvertising();

    if (!status) {
      Serial.printf("Advertising restart failed: %s\n", status.toString());
    } else {
      Serial.println("BLE advertising restarted.");
    }
  }

  scanMatrix();
  scanRotaryEncoder();
}
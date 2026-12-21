#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

#define SERVICE_UUID "12345678-1234-1234-1234-123456789000"
#define CHARACTERISTIC_UUID "12345678-1234-1234-1234-123456789001"

BLECharacteristic *keyCharacteristic;

bool deviceConnected = false;

class ServerCallbacks:public BLEServerCallbacks{
  void onConnect(BLEServer *server) override{
    deviceConnected = true;
  }

  void onDisconnect(BLEServer *server) override{
    deviceConnected = false;
    server->startAdvertising();
  }
};

const int ROWS = 4;
const int COLS = 4;

const int rowPins[ROWS] = {23, 22, 21, 19};
const int colPins[COLS] = {18, 5, 17, 16};

bool keyStates[ROWS][COLS] = {false};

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

  keyCharacteristic->setValue(key.c_str());
  keyCharacteristic->notify();

  Serial.println("Sent key: " + key);
}

void setup(){
  Serial.begin(115200);

  setupMatrix();

  BLEDevice::init("ESP32_Macropad");

  BLEServer *server = BLEDevice::createServer();
  server->setCallbacks(new ServerCallbacks());

  BLEService *service = server->createService(SERVICE_UUID);

  keyCharacteristic = service->createCharacteristic(
    CHARACTERISTIC_UUID,
    BLECharacteristic::PROPERTY_READ |
    BLECharacteristic::PROPERTY_NOTIFY
  );

  keyCharacteristic->addDescriptor(new BLE2902());

  service->start();

  BLEAdvertising *advertising = BLEDevice::getAdvertising();
  advertising->addServiceUUID(SERVICE_UUID);
  advertising->start();
}

void loop(){
  scanMatrix();
}
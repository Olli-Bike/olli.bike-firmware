#include <esp_now.h>
#include <WiFi.h>
#include "VescUart.h"

#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

BLEServer *pServer = NULL;
BLECharacteristic *pTxCharacteristic;
bool deviceConnected = false;
bool oldDeviceConnected = false;
uint8_t txValue = 0;

// See the following for generating UUIDs:
// https://www.uuidgenerator.net/

#define SERVICE_UUID           "6e400001-b5a3-f393-e0a9-e50e24dcca9e"  // UART service UUID
#define CHARACTERISTIC_UUID_RX "6e400001-b5a3-f393-e0a9-e50e24dcca9e"
#define CHARACTERISTIC_UUID_TX "6e400001-b5a3-f393-e0a9-e50e24dcca9e"

class MyServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer *pServer) {
    deviceConnected = true;
    Serial.println("Device connected");
  };

  void onDisconnect(BLEServer *pServer) {
    deviceConnected = false;
    Serial.println("Device disconnected");
  }
};

class MyCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *pCharacteristic) {
    String rxValue = pCharacteristic->getValue();

    if (rxValue.length() > 0) {
      Serial.println("*********");
      Serial.print("Received Value: ");
      for (int i = 0; i < rxValue.length(); i++) {
        Serial.print(rxValue[i]);
      }

      Serial.println();
      Serial.println("*********");
    }
  }
};

/** Initiate VescUart class */
VescUart UART;
time_t last_message_time = 0;

void new_message_received(const esp_now_recv_info_t *recv_info, const uint8_t *data, int len) {
  Serial.print("Bytes received: ");
  Serial.println(len);

  float gyro_z;
  memcpy (&gyro_z, data, 4);

  Serial.println("Gyro z:");
  Serial.println(gyro_z);

  if (gyro_z < -40){
    /** Call the function setCurrent() to set the motor current */
    UART.setCurrent(2);
  }else{
    UART.setCurrent(0);
  }

    last_message_time = millis();

 
}

void init_vesc_uart(){
  
    /** Setup UART port (Serial1 on Atmega32u4) */
  Serial1.begin(115200, SERIAL_8N1, 4, 5);

  /** Define which ports to use as UART */
  UART.setSerialPort(&Serial1);

}

void setup() {
  Serial.begin(115200);
  setupBLE();

  WiFi.mode(WIFI_STA);

  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }

  Serial.println(WiFi.macAddress());

  esp_now_register_recv_cb(new_message_received);

  init_vesc_uart();
  
}

void setupBLE(){
    // Create the BLE Device
  BLEDevice::init("UART Service");

  // Create the BLE Server
  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  // Create the BLE Service
  BLEService *pService = pServer->createService(SERVICE_UUID);

  // Create a BLE Characteristic
  pTxCharacteristic = pService->createCharacteristic(CHARACTERISTIC_UUID_TX, BLECharacteristic::PROPERTY_NOTIFY);

  // Descriptor 2902 is not required when using NimBLE as it is automatically added based on the characteristic properties
  pTxCharacteristic->addDescriptor(new BLE2902());

  BLECharacteristic *pRxCharacteristic = pService->createCharacteristic(CHARACTERISTIC_UUID_RX, BLECharacteristic::PROPERTY_WRITE);

  pRxCharacteristic->setCallbacks(new MyCallbacks());

  // Start the service
  pService->start();

  // Start advertising
  pServer->getAdvertising()->start();
  Serial.println("Waiting a client connection to notify...");
}

void loop() {

  /** Call the function getVescValues() to acquire data from VESC */
  /*if ( UART.getVescValues() ) {

    Serial.println(UART.data.rpm);
    Serial.println(UART.data.inpVoltage);
    Serial.println(UART.data.ampHours);
    Serial.println(UART.data.tachometerAbs);

  }
  else
  {
    Serial.println("Failed to get data!");
  }*/

  //delay(10);

  if (  millis() - last_message_time > 500){
    UART.setCurrent(0);
  }

  /*if (deviceConnected) {
    Serial.print("Notifying Value: ");
    Serial.println(txValue);
    pTxCharacteristic->setValue(&txValue, 1);
    pTxCharacteristic->notify();
    txValue++;
    delay(1000);  // Notifying every 1 second
  }*/

}

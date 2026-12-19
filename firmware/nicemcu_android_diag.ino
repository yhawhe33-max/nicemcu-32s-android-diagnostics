/* NiceMCU 32S / ESP32 - BLE read-only diagnostics bridge.
 * No Android rooting, bootloader unlocking, flashing, or command execution.
 * Protocol: write UTF-8 command to CMD characteristic; read/notify RESP.
 */
#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

static const char *SERVICE_UUID = "6e696365-6d63-7533-322d-646961676e6f";
static const char *CMD_UUID     = "6e696365-6d63-7533-322d-636d642d0001";
static const char *RESP_UUID    = "6e696365-6d63-7533-322d-7273702d0001";
BLECharacteristic *responseChar;

void reply(const String &text) {
  responseChar->setValue(text.c_str());
  responseChar->notify();
}

class CommandCallbacks final : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *characteristic) override {
    String cmd = characteristic->getValue().c_str();
    cmd.trim(); cmd.toUpperCase();
    if (cmd == "PING") reply("PONG");
    else if (cmd == "INFO") reply("DEVICE=NiceMCU-32S;MCU=ESP32;FW=1.0.0;MODE=BLE-READONLY");
    else if (cmd == "STATUS") reply("STATUS=READY;ANDROID_BRIDGE=NOT_CONNECTED;MUTATING_COMMANDS=DISABLED");
    else reply("ERROR=UNKNOWN_COMMAND;ALLOWED=PING,INFO,STATUS");
  }
};

void setup() {
  Serial.begin(115200);
  BLEDevice::init("NiceMCU-32S-Diag");
  BLEServer *server = BLEDevice::createServer();
  BLEService *service = server->createService(SERVICE_UUID);
  BLECharacteristic *command = service->createCharacteristic(CMD_UUID, BLECharacteristic::PROPERTY_WRITE);
  responseChar = service->createCharacteristic(RESP_UUID, BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);
  responseChar->addDescriptor(new BLE2902());
  command->setCallbacks(new CommandCallbacks());
  responseChar->setValue("READY;ALLOWED=PING,INFO,STATUS");
  service->start();
  BLEAdvertising *advertising = BLEDevice::getAdvertising();
  advertising->addServiceUUID(SERVICE_UUID);
  advertising->setScanResponse(true);
  BLEDevice::startAdvertising();
  Serial.println("NiceMCU diagnostics BLE ready");
}

void loop() { delay(1000); }

#include <Arduino.h>
#include "Esp32UsbHost.h"

// Instantiate the USB Host object
Esp32UsbHost usbHost;

// Callback routine triggered when a physical USB hardware handshake completes
void onDeviceConnected() {
  Serial.println("\n==================================================");
  Serial.println("SUCCESS: PocketMaster detected on Core 1!");
  Serial.println("==================================================");
}

// Callback routine triggered when the USB cable is disconnected
void onDeviceDisconnected() {
  Serial.println("\n==================================================");
  Serial.println("NOTICE: PocketMaster disconnected.");
  Serial.println("==================================================");
}

// Test MIDI parameters
uint8_t testChannel = 1;
uint8_t testControl = 7; // Volume control
uint8_t testValue = 64;  // Middle value
bool increasing = true;
unsigned long lastMidiTime = 0;
const unsigned long midiInterval = 1000; // Send MIDI every second

// Dedicated FreeRTOS thread worker function for USB Host processing
void usbHostCoreTask(void *pvParameters) {
  Serial.printf("[CORE] USB Daemon Thread successfully booted on Core: %d\n", xPortGetCoreID());

  while (1) {
    // handler on Core 1
    usbHost.task();
    
    vTaskDelay(pdMS_TO_TICKS(1)); 
  }
}

void setup() {
  
  Serial.begin(115200);
  delay(2000); 
  
  Serial.println("=== ESP32-S3 USB HOST DIAGNOSTIC TEST ===");
  Serial.println("Target: Sonicake PocketMaster MIDI Controller (Core 1)");
  Serial.println("===========================================");
  
  // Display system information and build configuration
  Serial.println("\n[SYSTEM INFO]");
  Serial.println("Board: ESP32-S3 DevKitC-1");
  Serial.println("USB Host Pins: GPIO 19 (D-), GPIO 20 (D+)");
  Serial.println("Built-in USB Port: Yes");
  
  // Display build configuration
  #ifdef ARDUINO_USB_MODE
    Serial.printf("ARDUINO_USB_MODE: %d\n", ARDUINO_USB_MODE);
  #else
    Serial.println("ARDUINO_USB_MODE: NOT DEFINED");
  #endif
  
  #ifdef ARDUINO_USB_CDC_ON_BOOT
    Serial.printf("ARDUINO_USB_CDC_ON_BOOT: %d\n", ARDUINO_USB_CDC_ON_BOOT);
  #else
    Serial.println("ARDUINO_USB_CDC_ON_BOOT: NOT DEFINED");
  #endif
  
  #ifdef CONFIG_USB_HOST
    Serial.println("CONFIG_USB_HOST: ENABLED");
  #else
    Serial.println("CONFIG_USB_HOST: NOT ENABLED");
  #endif
  
  // Register local callback structures into the USB Host core engine
  usbHost.onDeviceConnected(onDeviceConnected);
  usbHost.onDeviceDisconnected(onDeviceDisconnected);

  Serial.println("\n[INITIALIZING USB HOST]");
  // Initialize the low-level Espressif USB Host peripheral registers
  usbHost.begin();
  
  // Run diagnostic test
  usbHost.testUsbHost();
  
  // --- SPAWN BACKGROUND TASK ON CORE 1 ---
  xTaskCreatePinnedToCore(
    usbHostCoreTask,     // Function to run
    "usb_core1_worker",  // Name of task
    4096,                // Stack size allocation
    NULL,                // Parameter input pointer
    3,                   // Priority rank (higher handles interrupts better)
    NULL,                // Task handle
    1                    // Pin explicitly to Core 1
  );
  
  Serial.println("\n[SYSTEM READY] Waiting for USB device connection...");
}

void loop() {
  // The main loop running on Core 1 handles app logic (OLED/MIDI) 
  // without stalling the underlying USB hardware state machine
  if (usbHost.isConnected()) {
    unsigned long currentTime = millis();
    if (currentTime - lastMidiTime >= midiInterval) {
      lastMidiTime = currentTime;
      
      // Send MIDI Control Change message
      usbHost.sendMIDI_CC(testControl, testValue, testChannel);
      Serial.printf("[MIDI CC] Sent -> CC:%d, Val:%d, Ch:%d\n", testControl, testValue, testChannel);
      
      // Update test value for next time (bounce between 0 and 127)
      if (increasing) {
        testValue += 8;
        if (testValue >= 120) {
          testValue = 120;
          increasing = false;
        }
      } else {
        testValue -= 8;
        if (testValue <= 8) {
          testValue = 8;
          increasing = true;
        }
      }
      
      // Cycle through different controls
      //testControl++;
      //if (testControl > 119) testControl = 0;
      testControl = 1;
      
      // Cycle through channels 1-16
      testChannel++;
      if (testChannel > 16) testChannel = 1;
    }
  }
  
  delay(10);
}
/*
Copyright (c) 2019 Jakub Mandula

Permission is hereby granted, free of charge, to any person obtaining a copy of
this software and associated documentation files (the “Software”), to deal in
the Software without restriction, including without limitation the rights to
use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of
the Software, and to permit persons to whom the Software is furnished to do so,
subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED “AS IS”, WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS
FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

Custom modifications have been made to the original code by NeuBolt Energy Services, and the modified code is licensed under the same terms as the original MIT License.
*/

/*
 * NB2.h
 *
 * Interface library for the upgraded version of NB2 v1.0
 *
 *
 */

#ifndef NB2_H
#define NB2_H

#if defined(ARDUINO) && ARDUINO >= 100
#include "Arduino.h"
#else
#include "WProgram.h"
#endif

/* Disable Software Serial completely by defining: */
// #define NB2_NO_SWSERIAL

#if (not defined(NB2_NO_SWSERIAL) && (defined(__AVR__) || defined(ESP8266)) && not defined(ESP32))
/* Software serial is only available for AVRs and ESP8266 */
#define NB2_SOFTSERIAL
#endif

#if defined(NB2_SOFTSERIAL)
#include <SoftwareSerial.h>
#endif

#define NB2_DEFAULT_ADDR 0x04  // Default working address
#define NB2_BAUD_RATE 9600

class NB2
{
public:
#if defined(NB2_SOFTSERIAL)
    /* This will be deprecated */
    [[deprecated("Replaced by NB2(SoftwareSerial& port, uint8_t addr). Please pass the SoftwareSerial object instead: NB2(RX, TX)=>NB2(SWSerial)")]]
    NB2(uint8_t receivePin, uint8_t transmitPin, uint8_t addr = NB2_DEFAULT_ADDR);

    /* SoftwareSerial version calls begin method */
    /* Stream version doesn't */
    NB2(SoftwareSerial &port, uint8_t addr = NB2_DEFAULT_ADDR);
    NB2(Stream &port, uint8_t addr = NB2_DEFAULT_ADDR);

#endif

#if defined(ESP32)
    /* ESP32 Hardware serial interface requires the receive and transmit pin specified */
    NB2(HardwareSerial &port, uint8_t receivePin, uint8_t transmitPin, uint8_t addr = NB2_DEFAULT_ADDR);

    // Deprecate passing pointer
    [[deprecated("Replaced by NB2(HardwareSerial& port, uint8_t receivePin, uint8_t transmitPin, uint8_t addr). Please pass a reference instead of a pointer: NB2(&SerialX)=>NB2(SerialX)")]]
    NB2(HardwareSerial *port, uint8_t receivePin, uint8_t transmitPin, uint8_t addr = NB2_DEFAULT_ADDR) : NB2(*port, receivePin, transmitPin, addr) {};
#else
    NB2(HardwareSerial &port, uint8_t addr = NB2_DEFAULT_ADDR);

    // Deprecate passing pointer
    [[deprecated("Replaced by NB2(HardwareSerial& port, uint8_t addr). Please pass a reference instead of a pointer: NB2(&SerialX)=>NB2(SerialX)")]]
    NB2(HardwareSerial *port, uint8_t addr = NB2_DEFAULT_ADDR) : NB2(*port, addr) {};
#endif
    // Empty constructor for creating arrays
    NB2() {};

    ~NB2();

    float voltage_1();
    float voltage_2();
    float voltage_3();
    float current_1();
    float current_2();
    float current_3();
    float power_1();
    float power_2();
    float power_3();
    float total_power();
    float pf_1();
    float pf_2();
    float pf_3();
    float thdv_1();
    float thdv_2();
    float thdv_3();
    float thdi_1();
    float thdi_2();
    float thdi_3();

    float frequency();
    float energyp();
    float energyn();

    float getVoltage_1();
    float getCurrent_1();
    float getPower_1();
    float getthdv_1();
    float getthdi_1();
    float getVoltage_2();
    float getCurrent_2();
    float getPower_2();
    float getthdv_2();
    float getthdi_2();
    float getVoltage_3();
    float getCurrent_3();
    float getPower_3();
    float getthdv_3();
    float getthdi_3();
    float gettotal_power();
    float getEnergyP();
    float getEnergyN();
    float getFrequency();
    float getPF_1();
    float getPF_2();
    float getPF_3();

    uint16_t getStatusWork();
    uint16_t getStatusFault();
    uint16_t getLeakageVal();
    float getChipTemp();

    bool setAddress(uint8_t addr);
    uint8_t getAddress();
    uint8_t readAddress(bool update = false);

    bool setPowerAlarm(uint16_t watts);
    bool getPowerAlarm();

    bool openBreaker();
    bool closeBreaker();

    bool resetEnergy();

    void search();
    
    // Exposed for raw modbus testing commands
    bool sendCmd8(uint8_t cmd, uint16_t rAddr, uint16_t val, bool check = false, uint16_t slave_addr = 0xFFFF); // Send 8 byte command
    bool sendCmd10(uint16_t rAddr, uint16_t val, bool check = false, uint16_t slave_addr = 0xFFFF); // Send 11 byte command (Function 0x10)

private:
    Stream *_serial; // Serial interface
    bool _isSoft;    // Is serial interface software

// TODO: if we remove the Local SW serial handling, we can get rid of this trash
#if defined(NB2_SOFTSERIAL)
    SoftwareSerial *localSWserial = nullptr; // Pointer to the Local SW serial object
#endif

    uint8_t _addr; // Device address

    bool _isConnected; // Flag set on successful communication

    struct
    {
        float voltage_1;
        float current_1;
        float power_1;
        float thdv_1;
        float thdi_1;
        float voltage_2;
        float current_2;
        float power_2;
        float thdv_2;
        float thdi_2;
        float voltage_3;
        float current_3;
        float power_3;
        float thdv_3;
        float thdi_3;
        float total_power;
        float energyP;
        float energyN;
        float frequency;
        float pf_1;
        float pf_2;
        float pf_3;
        uint16_t alarms;
        uint16_t status_work;
        uint16_t status_fault;
        uint16_t leakage_val;
        float chip_temp;
    } _currentValues; // Measured values

    uint64_t _lastRead; // Last time values were updated

    void init(Stream *port, bool isSoft, uint8_t addr); // Init common to all constructors

    bool updateValues(); // Get most up to date values from device registers and cache them
      //  bool updateharmonics(); // Get most up to date values from device registers and cache them
    float safePF(float power, float voltage, float current);
    float bytesToFloat(uint8_t *bytes);
    uint16_t receive(uint8_t *resp, uint16_t len); // Receive len bytes into a buffer

    void setCRC(uint8_t *buf, uint16_t len);         // Set the CRC for a buffer
    bool checkCRC(const uint8_t *buf, uint16_t len); // Check CRC of buffer

    uint16_t CRC16(const uint8_t *data, uint16_t len); // Calculate CRC of buffer
};

// Define for setting debug level verbosity
// #define NB2_DEBUG 0

#ifdef NB2_DEBUG

// For configuring custom serial debug interface, default: Serial
#ifndef NB2_DEBUG_SERIAL
#define NB2_DEBUG_SERIAL Serial
#endif

// For debugging
extern HardwareSerial NB2_DEBUG_SERIAL;

// Debugging function;
void printBuf(uint8_t *buffer, uint16_t len)
{
    for (uint16_t i = 0; i < len; i++)
    {
        char temp[6];
        sprintf(temp, "%.2x ", buffer[i]);
        NB2_DEBUG_SERIAL.print(temp);
    }
    NB2_DEBUG_SERIAL.println();
}
#define DEBUG(...) NB2_DEBUG_SERIAL.print(__VA_ARGS__)
#define DEBUGLN(...) NB2_DEBUG_SERIAL.println(__VA_ARGS__)
#define DEBUGBUF(buf, len) printBuf(buf, len)

#else
// Debugging mode off, disable the macros
#define DEBUG(...)
#define DEBUGLN(...)
#define DEBUGBUF(buf, len)
#endif

#endif // NB2_H

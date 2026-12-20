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
*/

#include "NB2.h"
#include <stdio.h>

// --- Voltage (16-bit, UINT16, Unit: 0.01V) ---
#define REG_VOLTAGE_L1      0x0048 
#define REG_VOLTAGE_L2      0x0049 
#define REG_VOLTAGE_L3      0x004A 

// --- Current (32-bit, UINT32, Unit: 0.001A) ---
#define REG_CURRENT_L1_H    0x0040 
#define REG_CURRENT_L1_L    0x0041 
#define REG_CURRENT_L2_H    0x0042 
#define REG_CURRENT_L2_L    0x0043 
#define REG_CURRENT_L3_H    0x0044 
#define REG_CURRENT_L3_L    0x0045 

// --- Power (32-bit, INT32, Unit: 0.01W) ---
#define REG_POWER_L1_H      0x0051 
#define REG_POWER_L1_L      0x0052 
#define REG_POWER_TOTAL_H   0x0057 
#define REG_POWER_TOTAL_L   0x0058 

// --- Energy (32-bit, UINT32, Unit: Wh) ---
#define REG_ENERGY_TOTAL_H  0x0059 
#define REG_ENERGY_TOTAL_L  0x005A 

// --- Frequency & PF (16-bit, UINT16) ---
#define REG_FREQUENCY       0x004F // Unit: 0.01Hz [cite: 110]
#define REG_PF_TOTAL        0x004E // Unit: 0.01 [cite: 110]

// --- Status & Alarms (16-bit BIT16) ---
#define REG_STATUS_WORK     0x0020 // Close/Open, Manual/Auto [cite: 45]
#define REG_STATUS_FAULT    0x0021 // OV, UV, Leakage, Overload [cite: 45]
#define REG_LEAKAGE_VAL     0x0050 // Real-time leakage (mA) [cite: 110]

#define DEFAULT_DEVICE_ADDR 0x03   // Factory default [cite: 4]
#define BROADCAST_ADDR      0x00   // [cite: 4]
#define READ_TIMEOUT        500    // Recommended for mechanical breakers
#define UPDATE_TIME         1000   // Typical polling interval

// Modbus RTU Command Codes (NB2 Compliant)
#define CMD_RHR             0x03   // Read Holding Registers
#define CMD_WSR             0x06   // Write Single Register
#define CMD_WMR             0x10   // Write Multiple Registers
#define CMD_RDI             0x11   // Read Device Information

// Register Addresses (NB2 Configuration registers)
#define WREG_ADDR           0x0100 // Modbus Address Register [cite: configuration]
#define WREG_ALARM_THR      0x0107 // Over-undervoltage Action Threshold [cite: configuration]

// Invalid address marker
#define INVALID_ADDRESS     0xFF

#if defined(NB2_SOFTSERIAL)
/*!
 * NB2::NB2
 *
 * Software Serial constructor (WARNING: Will be deprecated)
 *
 * @param receivePin RX pin
 * @param transmitPin TX pin
 * @param addr Slave address of device
 */
NB2::NB2(uint8_t receivePin, uint8_t transmitPin, uint8_t addr)
{
    localSWserial = new SoftwareSerial(receivePin, transmitPin); // We will need to clean up in destructor
    localSWserial->begin(NB2_BAUD_RATE);

    init((Stream *)localSWserial, true, addr);
}

/*!
 * NB2::NB2
 *
 * Software Serial constructor for SoftwareSerial instance
 *
 * @param port Software serial port instance
 * @param addr Slave address of device
 */
NB2::NB2(SoftwareSerial &port, uint8_t addr)
{
    port.begin(NB2_BAUD_RATE);
    init((Stream *)&port, true, addr);
}

/*!
 * NB2::NB2
 *
 * Software Serial constructor for Stream instance
 *
 * @param port Stream instance
 * @param addr Slave address of device
 */
NB2::NB2(Stream &port, uint8_t addr)
{
    init(&port, true, addr);
}

#endif

/*!
 * NB2::NB2
 *
 * Hardware serial constructor
 *
 * @param port Hardware serial to use
 * @param receivePin (Only ESP32) receive Pin to use
 * @param transmitPin (Only ESP32) transmit Pin to use
 * @param addr Slave address of device
 */
#if defined(ESP32)

NB2::NB2(HardwareSerial &port, uint8_t receivePin, uint8_t transmitPin, uint8_t addr)
{
    port.begin(NB2_BAUD_RATE, SERIAL_8E1, receivePin, transmitPin);
    init((Stream *)&port, false, addr);
}
#else

NB2::NB2(HardwareSerial &port, uint8_t addr)
{
    port.begin(NB2_BAUD_RATE);
    init((Stream *)&port, false, addr);
}
#endif

/*!
 * NB2::~NB2
 *
 * Destructor deleting software serial
 *
 */
NB2::~NB2()
{
    // TODO: Remove local SW serial
    // This is not the correct way to do it.
    // Best solution would be to completely remove local SW serial instance and not deal with it.
#if defined(NB2_SOFTSERIAL)
    if (this->localSWserial != nullptr)
    {
        delete this->localSWserial;
    }
#endif
}
float NB2::thdv_1()
{
    if (!updateValues()) // Update vales if necessary
        return NAN;      // Update did not work, return NAN

    return _currentValues.thdv_1;
}
float NB2::thdv_2()
{
    if (!updateValues()) // Update vales if necessary
        return NAN;      // Update did not work, return NAN

    return _currentValues.thdv_2;
}
float NB2::thdv_3()
{
    if (!updateValues()) // Update vales if necessary
        return NAN;      // Update did not work, return NAN

    return _currentValues.thdv_3;
}
float NB2::thdi_1()
{
    if (!updateValues()) // Update vales if necessary
        return NAN;      // Update did not work, return NAN

    return _currentValues.thdi_1;
}
float NB2::thdi_2()
{
    if (!updateValues()) // Update vales if necessary
        return NAN;      // Update did not work, return NAN

    return _currentValues.thdi_2;
}
float NB2::thdi_3()
{
    if (!updateValues()) // Update vales if necessary
        return NAN;      // Update did not work, return NAN

    return _currentValues.thdi_3;
}
float NB2::voltage_1()
{
    if (!updateValues()) // Update vales if necessary
        return NAN;      // Update did not work, return NAN

    return _currentValues.voltage_1;
}
float NB2::voltage_2()
{
    if (!updateValues()) // Update vales if necessary
        return NAN;      // Update did not work, return NAN

    return _currentValues.voltage_2;
}
float NB2::voltage_3()
{
    if (!updateValues()) // Update vales if necessary
        return NAN;      // Update did not work, return NAN

    return _currentValues.voltage_3;
}
float NB2::current_1()
{
    if (!updateValues()) // Update vales if necessary
        return NAN;      // Update did not work, return NAN

    return _currentValues.current_1;
}
float NB2::current_2()
{
    if (!updateValues()) // Update vales if necessary
        return NAN;      // Update did not work, return NAN

    return _currentValues.current_2;
}
float NB2::current_3()
{
    if (!updateValues()) // Update vales if necessary
        return NAN;      // Update did not work, return NAN

    return _currentValues.current_3;
}
float NB2::power_1()
{
    if (!updateValues()) // Update vales if necessary
        return NAN;      // Update did not work, return NAN

    return _currentValues.power_1;
}
float NB2::power_2()
{
    if (!updateValues()) // Update vales if necessary
        return NAN;      // Update did not work, return NAN

    return _currentValues.power_2;
}
float NB2::power_3()
{
    if (!updateValues()) // Update vales if necessary
        return NAN;      // Update did not work, return NAN

    return _currentValues.power_3;
}

float NB2::pf_1()
{
    if (!updateValues()) // Update vales if necessary
        return NAN;      // Update did not work, return NAN

    return _currentValues.pf_1;
}
float NB2::pf_2()
{
    if (!updateValues()) // Update vales if necessary
        return NAN;      // Update did not work, return NAN

    return _currentValues.pf_2;
}
float NB2::pf_3()
{
    if (!updateValues()) // Update vales if necessary
        return NAN;      // Update did not work, return NAN

    return _currentValues.pf_3;
}
float NB2::frequency()
{
    if (!updateValues()) // Update vales if necessary
        return NAN;      // Update did not work, return NAN

    return _currentValues.frequency;
}

float NB2::energyp()
{
    if (!updateValues()) // Update vales if necessary
        return NAN;      // Update did not work, return NAN

    return _currentValues.energyP;
}
float NB2::energyn()
{
    if (!updateValues()) // Update vales if necessary
        return NAN;      // Update did not work, return NAN

    return _currentValues.energyN;
}
float NB2::total_power()
{
    if (!updateValues()) // Update vales if necessary
        return NAN;      // Update did not work, return NAN

    return _currentValues.total_power;
}

float NB2::getVoltage_1()
{
    return _currentValues.voltage_1;
}
float NB2::getVoltage_2()
{
    return _currentValues.voltage_2;
}
float NB2::getVoltage_3()
{
    return _currentValues.voltage_3;
}
float NB2::getCurrent_1()
{
    return _currentValues.current_1;
}
float NB2::getCurrent_2()
{
    return _currentValues.current_2;
}
float NB2::getCurrent_3()
{
    return _currentValues.current_3;
}
float NB2::getPower_1()
{
    return _currentValues.power_1;
}
float NB2::getPower_2()
{
    return _currentValues.power_2;
}
float NB2::getPower_3()
{
    return _currentValues.power_3;
}
float NB2::getEnergyP()
{
    return _currentValues.energyP;
}
float NB2::getEnergyN()
{
    return _currentValues.energyN;
}
float NB2::getFrequency()
{
    return _currentValues.frequency;
}
float NB2::getPF_1()
{
    return _currentValues.pf_1;
}
float NB2::getPF_2()
{
    return _currentValues.pf_2;
}
float NB2::getPF_3()
{
    return _currentValues.pf_3;
}
float NB2::gettotal_power()
{
    return _currentValues.total_power;
}
float NB2::getthdv_1()
{
    return _currentValues.thdv_1;
}
float NB2::getthdv_2()
{
    return _currentValues.thdv_2;
}
float NB2::getthdv_3()
{
    return _currentValues.thdv_3;
}
float NB2::getthdi_1()
{
    return _currentValues.thdi_1;
}
float NB2::getthdi_2()
{
    return _currentValues.thdi_2;
}
float NB2::getthdi_3()
{
    return _currentValues.thdi_3;
}

uint16_t NB2::getStatusWork()
{
    return _currentValues.status_work;
}
uint16_t NB2::getStatusFault()
{
    return _currentValues.status_fault;
}
uint16_t NB2::getLeakageVal()
{
    return _currentValues.leakage_val;
}
float NB2::getChipTemp()
{
    return _currentValues.chip_temp;
}

/*!
 * NB2::sendCmd8
 *
 * Prepares the 8 byte command buffer and sends
 *
 * @param[in] cmd - Command to send (position 1)
 * @param[in] rAddr - Register address (postion 2-3)
 * @param[in] val - Register value to write (positon 4-5)
 * @param[in] check - perform a simple read check after write
 *
 * @return success
 */
bool NB2::sendCmd8(uint8_t cmd, uint16_t rAddr, uint16_t val, bool check, uint16_t slave_addr)

{

    uint8_t sendBuffer[8]; // Send buffer

    uint8_t respBuffer[8]; // Response buffer (only used when check is true)



    if ((slave_addr == 0xFFFF) ||

        (slave_addr < 0x01) ||

        (slave_addr > 0xF7))

    {

        slave_addr = _addr;

    }



    sendBuffer[0] = slave_addr; // Set slave address

    sendBuffer[1] = cmd;        // Set command



    sendBuffer[2] = (rAddr >> 8) & 0xFF; // Set high byte of register address

    sendBuffer[3] = (rAddr) & 0xFF;      // Set low byte =//=



    sendBuffer[4] = (val >> 8) & 0xFF; // Set high byte of register value

    sendBuffer[5] = (val) & 0xFF;      // Set low byte =//=



    setCRC(sendBuffer, 8); // Set CRC of frame
//    Serial.printf("send buffer is %02X %02X %02X %02X %02X %02X %02X %02X\n", sendBuffer[0],sendBuffer[1],sendBuffer[2],sendBuffer[3],
//     sendBuffer[4],sendBuffer[5],sendBuffer[6],sendBuffer[7]);

_serial->write(sendBuffer, 8); // send frame

    if (check)
    {
        uint16_t rx_bytes = receive(respBuffer, 8);
        if (rx_bytes == 0)
        {
            log_w("Modbus timeout or CRC fail on address 0x%02X, CMD: 0x%02X", sendBuffer[0], sendBuffer[1]);
            return false;
        }

        // Check if response is same as send
        for (uint8_t i = 0; i < 8; i++)
        {
            if (sendBuffer[i] != respBuffer[i])
            {
                log_w("Modbus reply mismatch! Bytes read: %d", rx_bytes);
                log_w("Sent: %02X %02X %02X %02X %02X %02X %02X %02X", sendBuffer[0], sendBuffer[1], sendBuffer[2], sendBuffer[3], sendBuffer[4], sendBuffer[5], sendBuffer[6], sendBuffer[7]);
                if (rx_bytes == 5) {
                    log_w("Recv Error (Modbus Exception): %02X %02X %02X %02X %02X", respBuffer[0], respBuffer[1], respBuffer[2], respBuffer[3], respBuffer[4]);
                } else if (rx_bytes == 8) {
                    log_w("Recv Bytes: %02X %02X %02X %02X %02X %02X %02X %02X", respBuffer[0], respBuffer[1], respBuffer[2], respBuffer[3], respBuffer[4], respBuffer[5], respBuffer[6], respBuffer[7]);
                }
                return false;
            }
        }
    }
    return true;
}

/*!
 * NB2::setAddress
 *
 * Set a new device address and update the device
 * WARNING - should be used to set up devices once.
 * Code initializtion will still have old address on next run!
 *
 * @param[in] addr New device address 0x01-0xF7
 *
 * @return success
 */
bool NB2::setAddress(uint8_t addr)
{
    if (addr < 0x01 || addr > 0xF7) // sanity check
        return false;

    // Write the new address to the address register
    if (!sendCmd8(CMD_WSR, WREG_ADDR, addr, true))
        return false;

    _addr = addr; // If successful, update the current slave address

    return true;
}

/*!
 * NB2::readAddress()
 *
 * Read address from the device memory
 * @return success
 */
uint8_t NB2::readAddress(bool update)
{
    static uint8_t response[7];
    uint8_t addr = 0;
    // Read 1 register
    if (!sendCmd8(CMD_RHR, WREG_ADDR, 0x01, false))
        return INVALID_ADDRESS;

    if (receive(response, 7) != 7)
    { // Something went wrong
        return INVALID_ADDRESS;
    }

    // Get the current address
    addr = ((uint32_t)response[3] << 8 | // Raw address
            (uint32_t)response[4]);

    // Update the internal address if desired
    if (update)
    {
        _addr = addr;
    }
    return addr;
}

/*!
 * NB2::getAddress
 *
 * Get the current device address
 *
 * @return address
 */
uint8_t NB2::getAddress()
{
    return _addr;
}

/*!
 * NB2::setPowerAlarm
 *
 * Set power alarm threshold in watts
 *
 * @param[in] watts Alamr theshold
 *
 * @return success
 */
bool NB2::setPowerAlarm(uint16_t watts)
{
    if (watts > 25000)
    { // Sanitych check
        watts = 25000;
    }

    // Write the watts threshold to the Alarm register
    if (!sendCmd8(CMD_WSR, WREG_ALARM_THR, watts, true))
        return false;

    return true;
}

/*!
 * NB2::getPowerAlarm
 *
 * Is the power alarm set
 *
 *
 * @return arlam triggerd
 */
bool NB2::getPowerAlarm()
{
    if (!updateValues()) // Update vales if necessary
        return NAN;      // Update did not work, return NAN

    return _currentValues.alarms != 0x0000;
}

/*!
 * NB2::init
 *
 * initialization common to all consturctors
 *
 * @param[in] addr - device address
 *
 * @return success
 */
void NB2::init(Stream *port, bool isSoft, uint8_t addr)
{
    if (addr < 0x01 || addr > 0xF8) // Sanity check of address
        addr = NB2_DEFAULT_ADDR;
    _addr = addr;

    this->_serial = port;
    this->_isSoft = isSoft;

    // Set initial lastRed time so that we read right away
    _lastRead = 0;
    _lastRead -= UPDATE_TIME;

    _isConnected = false; // We have not received anything yet...
}
// Helper function to convert 4 bytes to IEEE 754 float (Big-Endian)
float NB2::bytesToFloat(uint8_t *bytes)
{
    union
    {
        uint8_t b[4];
        float f;
    } u;

    // Big-Endian byte order (MSB first)
    u.b[3] = bytes[0]; // Most significant byte
    u.b[2] = bytes[1];
    u.b[1] = bytes[2];
    u.b[0] = bytes[3]; // Least significant byte

    return u.f;
}

float NB2::safePF(float power, float voltage, float current)
{
    // If voltage or current is invalid, PF cannot be computed
    if (voltage <= 0 || current <= 0)
    {
        return 0.0f;
    }

    float denom = voltage * current;

    // Extra protection
    if (denom == 0 || isnan(denom) || isinf(denom))
    {
        return 0.0f;
    }

    float pf = power / denom; // <-- negative power produces negative PF automatically

    // Cleanup invalid results
    if (isnan(pf) || isinf(pf))
        return 0.0f;

    // Clamp PF to [-1, 1] range
    if (pf > 1.0f)
        pf = 1.0f;
    if (pf < -1.0f)
        pf = -1.0f;

    return pf;
}

/*!
 * NB2::updateValues
 *
 * Read all registers of device and update the local values
 *
 * @return success
 */
bool NB2::updateValues()
{
    static uint8_t response[57];
    static uint8_t response1[21];
    static uint8_t response2[17];

    // If we read before the update time limit, do not update
    if (_lastRead + UPDATE_TIME > millis())
    {
        return true;
    }

    DEBUGLN("Updating Values");

    // Read 26 registers starting at 0x0040 (voltage, current, power parameters)
    // Function code 0x03 = Read Holding Registers
    // Expected response: 1(addr) + 1(func) + 1(bytecount) + 52(data) + 2(crc) = 57 bytes
    sendCmd8(CMD_RHR, 0x0040, 0x1A, false);

    if (receive(response, 57) != 57)
    {
        return false;
    }

    // Parse 32-bit UINT32 for Current (Unit: 0.001A) - Starts at Reg 0x0040 (Bytes 3-14)
    _currentValues.current_1 = ((uint32_t)response[3] << 24 | (uint32_t)response[4] << 16 | (uint32_t)response[5] << 8 | response[6]) * 0.001f;
    _currentValues.current_2 = ((uint32_t)response[7] << 24 | (uint32_t)response[8] << 16 | (uint32_t)response[9] << 8 | response[10]) * 0.001f;
    _currentValues.current_3 = ((uint32_t)response[11] << 24 | (uint32_t)response[12] << 16 | (uint32_t)response[13] << 8 | response[14]) * 0.001f;

    // Parse 16-bit UINT16 for Voltage (Unit: 0.01V) - Starts at Reg 0x0048 (Bytes 19-24)
    _currentValues.voltage_1 = ((uint16_t)response[19] << 8 | response[20]) * 0.01f;
    _currentValues.voltage_2 = ((uint16_t)response[21] << 8 | response[22]) * 0.01f;
    _currentValues.voltage_3 = ((uint16_t)response[23] << 8 | response[24]) * 0.01f;

    // Parse 32-bit INT32 for Power (Unit: 0.1W) - Starts at Reg 0x0051 (Bytes 37-48)
    _currentValues.power_1 = ((int32_t)response[37] << 24 | (int32_t)response[38] << 16 | (int32_t)response[39] << 8 | response[40]) * 0.1f;
    _currentValues.power_2 = ((int32_t)response[41] << 24 | (int32_t)response[42] << 16 | (int32_t)response[43] << 8 | response[44]) * 0.1f;
    _currentValues.power_3 = ((int32_t)response[45] << 24 | (int32_t)response[46] << 16 | (int32_t)response[47] << 8 | response[48]) * 0.1f;
    
    // Parse Total Power - Starts at Reg 0x0057 (Bytes 49-52)
    _currentValues.total_power = ((int32_t)response[49] << 24 | (int32_t)response[50] << 16 | (int32_t)response[51] << 8 | response[52]) * 0.1f;
    
    _currentValues.pf_1 = safePF(_currentValues.power_1, _currentValues.voltage_1, _currentValues.current_1);
    _currentValues.pf_2 = safePF(_currentValues.power_2, _currentValues.voltage_2, _currentValues.current_2);
    _currentValues.pf_3 = safePF(_currentValues.power_3, _currentValues.voltage_3, _currentValues.current_3);

    // Read 8 registers starting at 0x004E (power factor, frequency, energy)
    // Expected response: 1(addr) + 1(func) + 1(bytecount) + 16(data) + 2(crc) = 21 bytes
    sendCmd8(CMD_RHR, 0x004E, 0x08, false);

    if (receive(response1, 21) != 21)
    {
        return false;
    }

    // Parse IEEE 754 floats (Big-Endian)
    _currentValues.frequency = bytesToFloat(&response1[3]);      // Bytes 3-6
    _currentValues.energyP = bytesToFloat(&response1[7]);        // Bytes 7-10
    _currentValues.energyN = bytesToFloat(&response1[11]);       // Bytes 11-14

    // Read 6 registers starting at 0x0250 (THD values - voltage and current harmonics)
    // Expected response: 1(addr) + 1(func) + 1(bytecount) + 12(data) + 2(crc) = 17 bytes
    sendCmd8(CMD_RHR, 0x0250, 0x06, false);

    if (receive(response2, 17) != 17)
    {
        return false;
    }

    // Parse U16 values for THD (resolution: 0.01)
    uint16_t raw;

    raw = (response2[3] << 8) | response2[4];
    _currentValues.thdv_1 = raw * 0.01f;

    raw = (response2[5] << 8) | response2[6];
    _currentValues.thdv_2 = raw * 0.01f;

    raw = (response2[7] << 8) | response2[8];
    _currentValues.thdv_3 = raw * 0.01f;

    raw = (response2[9] << 8) | response2[10];
    _currentValues.thdi_1 = raw * 0.01f;

    raw = (response2[11] << 8) | response2[12];
    _currentValues.thdi_2 = raw * 0.01f;

    raw = (response2[13] << 8) | response2[14];
    _currentValues.thdi_3 = raw * 0.01f;

    // Read Status and Fault registers (0x0020, 0x0021)
    uint8_t response_status[9];
    sendCmd8(CMD_RHR, 0x0020, 0x02, false);
    if (receive(response_status, 9) == 9)
    {
        _currentValues.status_work = (response_status[3] << 8) | response_status[4];
        _currentValues.status_fault = (response_status[5] << 8) | response_status[6];
    }

    // Read Leakage Value (0x0050)
    uint8_t response_leakage[7];
    sendCmd8(CMD_RHR, 0x0050, 0x01, false);
    if (receive(response_leakage, 7) == 7)
    {
        _currentValues.leakage_val = (response_leakage[3] << 8) | response_leakage[4];
    }
    
    // ChipTemp placeholder (not defined in standard NB2 registers)
    _currentValues.chip_temp = 0.0f;

    // Record current time as _lastRead
    _lastRead = millis();

    return true;
}



// bool NB2::updateharmonics()
// {



//     // If we read before the update time limit, do not update
//     if (_lastRead + UPDATE_TIME > millis())
//     {
//         return true;
//     }

//     DEBUGLN("Updating Values")

//     // requesting distortions
//     sendCmd8(0x04, 0x0250, 0x06, false);

 



//     if (receive(response2, 17) != 17)
//     { // Something went wrong
//         Serial.printf("\n[ERROR]:response is not 17\n");
//         return false;
//     }


//     log_i("thdv1 %.2f,thdv2 %.2f,thdv2 %.2f ,thi1 %.2f thi2 %.2f thi3 %.2f", _currentValues.thdv_1, _currentValues.thdv_2, _currentValues.thdv_3,
//           _currentValues.thdi_1, _currentValues.thdi_2, _currentValues.thdi_3);

//     // Record current time as _lastRead
//     _lastRead = millis();

//     return true;
// }
/*!
 * NB2::sendCmd10
 *
 * Prepares the 11 byte command buffer for Write Multiple Registers (FC 0x10) for 1 register
 *
 * @param[in] rAddr - Register address
 * @param[in] val - Register value to write
 * @param[in] check - perform a simple read check after write
 *
 * @return success
 */
bool NB2::sendCmd10(uint16_t rAddr, uint16_t val, bool check, uint16_t slave_addr)
{
    uint8_t sendBuffer[11]; // Send buffer for 1 register
    uint8_t respBuffer[8];  // Response buffer (FC 10 returns 8 bytes)

    if ((slave_addr == 0xFFFF) || (slave_addr < 0x01) || (slave_addr > 0xF7))
    {
        slave_addr = _addr;
    }

    sendBuffer[0] = slave_addr;    // Slave address
    sendBuffer[1] = CMD_WMR;       // Command 0x10 (Write Multiple Registers)
    sendBuffer[2] = (rAddr >> 8) & 0xFF; // Register address High
    sendBuffer[3] = (rAddr) & 0xFF;      // Register address Low
    sendBuffer[4] = 0x00;          // Quantity of registers High
    sendBuffer[5] = 0x01;          // Quantity of registers Low (1 register)
    sendBuffer[6] = 0x02;          // Byte count (2 bytes per register)
    sendBuffer[7] = (val >> 8) & 0xFF; // Register value High
    sendBuffer[8] = (val) & 0xFF;      // Register value Low

    setCRC(sendBuffer, 11); // Set CRC

    _serial->write(sendBuffer, 11); // send frame

    if (check)
    {
        uint16_t rx_bytes = receive(respBuffer, 8);
        if (rx_bytes != 8)
        {
            log_w("Modbus FC10 timeout/CRC fail on address 0x%02X", slave_addr);
            return false;
        }

        // Verify response (Echoes back the first 6 bytes: Addr, Func, rAddrH, rAddrL, CountH, CountL)
        for (uint8_t i = 0; i < 6; i++)
        {
            if (sendBuffer[i] != respBuffer[i])
            {
                log_w("Modbus FC10 reply mismatch!");
                return false;
            }
        }
    }
    return true;
}

/*!
 * NB2::openBreaker
 *
 * Open (Trip) the breaker
 *
 * @return success
 */
bool NB2::openBreaker()
{
    // Remote Opening: Write Multiple Registers (FC 0x10) to Address 0x0000, Value 0x0007
    return sendCmd10(0x0000, 0x0007, true);
}

/*!
 * NB2::closeBreaker
 *
 * Close the breaker
 *
 * @return success
 */
bool NB2::closeBreaker()
{
    // Remote Closing: Step 1 (Unlock) using Multi Register Write (FC 0x10) to Address 0x0000, Value 0x0002
    sendCmd10(0x0000, 0x0002, true);
    
    // Allow brief time for breaker to process unlock
    vTaskDelay(50 / portTICK_PERIOD_MS); 

    // Step 2 (Close command) to Address 0x0000, Value 0x0006
    return sendCmd10(0x0000, 0x0006, true);
}

/*!
 * NB2::resetEnergy
 *
 * Reset the Energy counter on the device
 *
 * @return success
 */
bool NB2::resetEnergy()
{
    uint8_t buffer[] = {0x00, CMD_RDI, 0x00, 0x00};
    uint8_t reply[5];
    buffer[0] = _addr;

    setCRC(buffer, 4);
    _serial->write(buffer, 4);

    uint16_t length = receive(reply, 5);

    if (length != 5)
    {
        return false;
    }

    return true;
}

/*!
 * NB2::receive
 *
 * Receive data from serial with buffer limit and timeout
 *
 * @param[out] resp Memory buffer to hold response. Must be at least `len` long
 * @param[in] len Max number of bytes to read
 *
 * @return number of bytes read
 */
uint16_t NB2::receive(uint8_t *resp, uint16_t len)
{
    //* This has to only be enabled for Software serial
#if (defined(NB2_SOFTSERIAL) && (defined(__AVR__)) || defined(ESP8266))
    if (_isSoft)
        ((SoftwareSerial *)_serial)->listen(); // Start software serial listen
#endif
    unsigned long startTime = millis(); // Start time for Timeout
    uint8_t index = 0;                  // Bytes we have read
    while ((index < len) && (millis() - startTime < READ_TIMEOUT))
    {
        if (_serial->available() > 0)
        {
            uint8_t c = (uint8_t)_serial->read();

            resp[index++] = c;
        }
        yield(); // do background netw tasks while blocked for IO (prevents ESP watchdog trigger)
    }

    // Check CRC with the number of bytes read
    if (!checkCRC(resp, index))
    {
        _isConnected = false; // We are no longer connected
        return 0;
    }
    delay(150);

    _isConnected = true; // We received a reply
    return index;
}
/*!
 * NB2::checkCRC
 *
 * Performs CRC check of the buffer up to len-2 and compares check sum to last two bytes
 *
 * @param[in] data Memory buffer containing the frame to check
 * @param[in] len  Length of the respBuffer including 2 bytes for CRC
 *
 * @return is the buffer check sum valid
 */
bool NB2::checkCRC(const uint8_t *buf, uint16_t len)
{
    if (len <= 2) // Sanity check
        return false;

    uint16_t crc = CRC16(buf, len - 2); // Compute CRC of data
    return ((uint16_t)buf[len - 2] | (uint16_t)buf[len - 1] << 8) == crc;
}

/*!
 * NB2::setCRC
 *
 * Set last two bytes of buffer to CRC16 of the buffer up to byte len-2
 * Buffer must be able to hold at least 3 bytes
 *
 * @param[out] data Memory buffer containing the frame to checksum and write CRC to
 * @param[in] len  Length of the respBuffer including 2 bytes for CRC
 *
 */
void NB2::setCRC(uint8_t *buf, uint16_t len)
{
    if (len <= 2) // Sanity check
        return;

    uint16_t crc = CRC16(buf, len - 2); // CRC of data

    // Write high and low byte to last two positions
    buf[len - 2] = crc & 0xFF;        // Low byte first
    buf[len - 1] = (crc >> 8) & 0xFF; // High byte second
}

// Pre computed CRC table
static const uint16_t crcTable[] PROGMEM = {
    0X0000, 0XC0C1, 0XC181, 0X0140, 0XC301, 0X03C0, 0X0280, 0XC241,
    0XC601, 0X06C0, 0X0780, 0XC741, 0X0500, 0XC5C1, 0XC481, 0X0440,
    0XCC01, 0X0CC0, 0X0D80, 0XCD41, 0X0F00, 0XCFC1, 0XCE81, 0X0E40,
    0X0A00, 0XCAC1, 0XCB81, 0X0B40, 0XC901, 0X09C0, 0X0880, 0XC841,
    0XD801, 0X18C0, 0X1980, 0XD941, 0X1B00, 0XDBC1, 0XDA81, 0X1A40,
    0X1E00, 0XDEC1, 0XDF81, 0X1F40, 0XDD01, 0X1DC0, 0X1C80, 0XDC41,
    0X1400, 0XD4C1, 0XD581, 0X1540, 0XD701, 0X17C0, 0X1680, 0XD641,
    0XD201, 0X12C0, 0X1380, 0XD341, 0X1100, 0XD1C1, 0XD081, 0X1040,
    0XF001, 0X30C0, 0X3180, 0XF141, 0X3300, 0XF3C1, 0XF281, 0X3240,
    0X3600, 0XF6C1, 0XF781, 0X3740, 0XF501, 0X35C0, 0X3480, 0XF441,
    0X3C00, 0XFCC1, 0XFD81, 0X3D40, 0XFF01, 0X3FC0, 0X3E80, 0XFE41,
    0XFA01, 0X3AC0, 0X3B80, 0XFB41, 0X3900, 0XF9C1, 0XF881, 0X3840,
    0X2800, 0XE8C1, 0XE981, 0X2940, 0XEB01, 0X2BC0, 0X2A80, 0XEA41,
    0XEE01, 0X2EC0, 0X2F80, 0XEF41, 0X2D00, 0XEDC1, 0XEC81, 0X2C40,
    0XE401, 0X24C0, 0X2580, 0XE541, 0X2700, 0XE7C1, 0XE681, 0X2640,
    0X2200, 0XE2C1, 0XE381, 0X2340, 0XE101, 0X21C0, 0X2080, 0XE041,
    0XA001, 0X60C0, 0X6180, 0XA141, 0X6300, 0XA3C1, 0XA281, 0X6240,
    0X6600, 0XA6C1, 0XA781, 0X6740, 0XA501, 0X65C0, 0X6480, 0XA441,
    0X6C00, 0XACC1, 0XAD81, 0X6D40, 0XAF01, 0X6FC0, 0X6E80, 0XAE41,
    0XAA01, 0X6AC0, 0X6B80, 0XAB41, 0X6900, 0XA9C1, 0XA881, 0X6840,
    0X7800, 0XB8C1, 0XB981, 0X7940, 0XBB01, 0X7BC0, 0X7A80, 0XBA41,
    0XBE01, 0X7EC0, 0X7F80, 0XBF41, 0X7D00, 0XBDC1, 0XBC81, 0X7C40,
    0XB401, 0X74C0, 0X7580, 0XB541, 0X7700, 0XB7C1, 0XB681, 0X7640,
    0X7200, 0XB2C1, 0XB381, 0X7340, 0XB101, 0X71C0, 0X7080, 0XB041,
    0X5000, 0X90C1, 0X9181, 0X5140, 0X9301, 0X53C0, 0X5280, 0X9241,
    0X9601, 0X56C0, 0X5780, 0X9741, 0X5500, 0X95C1, 0X9481, 0X5440,
    0X9C01, 0X5CC0, 0X5D80, 0X9D41, 0X5F00, 0X9FC1, 0X9E81, 0X5E40,
    0X5A00, 0X9AC1, 0X9B81, 0X5B40, 0X9901, 0X59C0, 0X5880, 0X9841,
    0X8801, 0X48C0, 0X4980, 0X8941, 0X4B00, 0X8BC1, 0X8A81, 0X4A40,
    0X4E00, 0X8EC1, 0X8F81, 0X4F40, 0X8D01, 0X4DC0, 0X4C80, 0X8C41,
    0X4400, 0X84C1, 0X8581, 0X4540, 0X8701, 0X47C0, 0X4680, 0X8641,
    0X8201, 0X42C0, 0X4380, 0X8341, 0X4100, 0X81C1, 0X8081, 0X4040};

/*!
 * NB2::CRC16
 *
 * Calculate the CRC16-Modbus for a buffer
 * Based on https://www.modbustools.com/modbus_crc16.html
 *
 * @param[in] data Memory buffer containing the data to checksum
 * @param[in] len  Length of the respBuffer
 *
 * @return Calculated CRC
 */
uint16_t NB2::CRC16(const uint8_t *data, uint16_t len)
{
    uint8_t nTemp;         // CRC table index
    uint16_t crc = 0xFFFF; // Default value

    while (len--)
    {
        nTemp = *data++ ^ crc;
        crc >>= 8;
        crc ^= (uint16_t)pgm_read_word(&crcTable[nTemp]);
    }
    return crc;
}

/*!
 * NB2::search
 *
 * Search for available devices. This should be used only for debugging!
 * Prints any found device addresses on the bus.
 * Can be disabled by defining NB2_DISABLE_SEARCH
 */
void NB2::search()
{
#if (not defined(NB2_DISABLE_SEARCH))
    static uint8_t response[7];
    for (uint16_t addr = 0x01; addr <= 0xF8; addr++)
    {
        // Try to read 1 register from address 0x0000 using function code 0x03 (Read Holding Registers)
        sendCmd8(CMD_RHR, 0x0000, 0x01, false, addr);

        if (receive(response, 7) != 7)
        { // Something went wrong
            continue;
        }
        else
        {
            Serial.print("Device on addr: ");
            Serial.println(addr);
        }
    }
#endif
}

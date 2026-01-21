#pragma once

#include "up3d_cmd.h"
#include <stdint.h>
#include "USBTransfer.h"

class UP3DTransfer
{
private:
    /* data */
public:
    UP3DTransfer(/* args */);
    ~UP3DTransfer();

    bool open(void);
    bool close(void);
    bool isOpen(void);

public:
    bool sendCmd(uint8_t *pkg_req, uint8_t *pkg_resp, size_t timeout_ms);
    size_t readImage(uint8_t *data, size_t len);


    bool getComm(uint8_t cmd, uint8_t* data, size_t len);
    bool setComm(uint8_t cmd, uint8_t* data, size_t len);
    // CMD
    bool streamCtrl(bool enable);

    bool getMPUData(struct UP3DMPUData &mpu_data);
    bool setScannerHeaderTemprature(float temprature);
    bool getScannerHeaderTemprature(float &temprature);
    bool setFanSpeed(uint32_t speed);
    bool getFanSpeed(uint32_t &speed);
    bool getScannerHeaderType(uint8_t &type);
    bool getKeyStatus(uint8_t &status);
    bool setFPGAStatus(uint8_t status);
    bool getFPGAStatus(uint8_t &status);
    bool setDLPCStatus(uint8_t status);
    bool getDLPCStatus(uint8_t &status);
    bool getPeripheralsStatus(struct UP3DPeripheralsStatus &status);

    bool flashSelect(UP3DCmdFlashType_t type);
    bool flashErase(uint16_t sector_index, uint16_t sector_count);
    bool flashWrite(uint32_t addr, uint8_t *data, uint32_t len);
    bool flashRead(uint32_t addr, uint8_t *data, uint32_t len);
    bool flashVerify(uint32_t addr, uint32_t len, uint8_t *verify_data, uint32_t verify_len);

    bool getVersionInfo(struct UP3DVersionInfo &ver_info);


private:
    USBTransfer usbTransfer_;
    bool is_open_ = false;
    uint8_t *cmd_out_buf_;
    uint8_t *cmd_in_buf_;
    size_t cmd_buf_size_;

    uint8_t stream_ep_ = 0x03;
    uint8_t cmd_ep_ = 0x04;
    const uint16_t VID = 0x04b4;
    const uint16_t PID = 0x00F1;
};

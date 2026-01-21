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
    bool streamCtrl(bool enable);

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

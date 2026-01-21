#pragma once

#include <libusb.h>
#include "up3d_ecode.h"

class USBTransfer {

public:
    USBTransfer();
    ~USBTransfer();

    bool openDevice(uint16_t vid, uint16_t pid);
    bool isOpened(void);
    bool closeDevice();
    UP3D_ECODE_t sendData(uint8_t endpoint, uint8_t* data, size_t length, size_t &sndCnt, uint32_t timeout_ms);
    UP3D_ECODE_t receiveData(uint8_t endpoint, uint8_t* data, size_t length, size_t&recvCnt, uint32_t timeout_ms);
    size_t getEndPointCount(void);
    size_t getEndPointMaxPacketSize(uint8_t ep);

private:
    void getEndpointsDesc(void);

private:
    bool is_open_ = false;
    libusb_context* ctx_ = nullptr;
    libusb_device_handle* handle_ = nullptr;
    libusb_device *dev_ = nullptr;
    struct libusb_config_descriptor *config_ = nullptr;
    struct libusb_device_descriptor device_desc_;
    struct libusb_endpoint_descriptor endpoints_desc_[16];
};
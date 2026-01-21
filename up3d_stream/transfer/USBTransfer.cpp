#include "USBTransfer.h"
#include "log_stream.h"

USBTransfer::USBTransfer() {
    
}

USBTransfer::~USBTransfer() {
    
}

void USBTransfer::getEndpointsDesc(void)
{
    if(config_) {
        libusb_free_config_descriptor(config_);
        config_ = nullptr;
    }

    int r = libusb_get_active_config_descriptor(dev_, &config_);
    if (r != 0) {
        LOG_E("Get config failed: %d", r);
        return;
    }

    for (int i = 0; i < config_->bNumInterfaces; i++) {
        const struct libusb_interface *iface = &config_->interface[i];

        for (int j = 0; j < iface->num_altsetting; j++) {
            const struct libusb_interface_descriptor *alt = &iface->altsetting[j];

            printf("Interface %d Alt %d\n", alt->bInterfaceNumber, alt->bAlternateSetting);

            for (int k = 0; k < alt->bNumEndpoints; k++) {
                endpoints_desc_[k] = alt->endpoint[k];
                const struct libusb_endpoint_descriptor *ep = endpoints_desc_ + k;

                uint8_t addr = ep->bEndpointAddress;
                uint8_t type = ep->bmAttributes & LIBUSB_TRANSFER_TYPE_MASK;

                printf("  EP 0x%02X  %s  ",
                       addr,
                       (addr & LIBUSB_ENDPOINT_IN) ? "IN " : "OUT");

                switch (type) {
                case LIBUSB_TRANSFER_TYPE_CONTROL:     printf("CTRL"); break;
                case LIBUSB_TRANSFER_TYPE_ISOCHRONOUS: printf("ISO "); break;
                case LIBUSB_TRANSFER_TYPE_BULK:        printf("BULK"); break;
                case LIBUSB_TRANSFER_TYPE_INTERRUPT:   printf("INT "); break;
                }

                printf("  MaxPkt=%d  Interval=%d\n",
                       ep->wMaxPacketSize,
                       ep->bInterval);
            }
        }
    }
}

size_t USBTransfer::getEndPointCount(void){
    if(config_) {
        return config_->bNumInterfaces;
    }
    return 0;
}

bool USBTransfer::isOpened(void){
    return is_open_;
}

size_t USBTransfer::getEndPointMaxPacketSize(uint8_t ep){
    for(int i=0; i<16; i++){
        if(endpoints_desc_[i].bEndpointAddress == ep){
            return endpoints_desc_[i].wMaxPacketSize;
        }
    }
    return 0;
}

bool USBTransfer::openDevice(uint16_t vid, uint16_t pid){
    int r;
    r = libusb_init(&ctx_);
    if (r < 0) {
        LOG(ERR) << "Failed to initialize libusb: " << r;
        return false;
    }

    // 注意在WINDOWS下要卸载原来的CYUSB驱动并安装libusb驱动才行
    handle_ = libusb_open_device_with_vid_pid(ctx_, vid, pid);	
    if (!handle_) {
        LOG_E("Device not found (VID: 0x%04X, PID: 0x%04X)", vid, pid);
        libusb_exit(ctx_);
        return false;
    }

    r = libusb_claim_interface(handle_, 0);
    if (r != 0) {
        LOG_E("Make sure the device is not used by another application or driver. RET: %d", r);
        libusb_close(handle_);
        libusb_exit(ctx_);
        return false;
    }

    dev_ = libusb_get_device(handle_);
    r = libusb_get_device_descriptor(dev_, &device_desc_);
    if (r < 0) {
        LOG_E("libusb_get_device_descriptor failed: %d", r);
    } else {
        LOG_I("Device opened successfully!");
        LOG_I("  VID: 0x%04X", device_desc_.idVendor);
        LOG_I("  PID: 0x%04X", device_desc_.idProduct);
        LOG_I("  Manufacturer Index: %d", device_desc_.iManufacturer);
        LOG_I("  Product Index: %d", device_desc_.iProduct);
        LOG_I("  Serial Number Index: %d", device_desc_.iSerialNumber);
    }

    getEndpointsDesc();

    is_open_ = true;

    return true;
}

bool USBTransfer::closeDevice() {
    if (handle_) {
        libusb_release_interface(handle_, 0);
        libusb_close(handle_);
        handle_ = nullptr;
    }
    if (ctx_) {
        libusb_exit(ctx_);
        ctx_ = nullptr;
    }
    is_open_ = false;
    return true;
}

UP3D_ECODE_t USBTransfer::sendData(uint8_t endpoint, uint8_t* data, size_t length, size_t &sndCnt, uint32_t timeout_ms){
    int r;
    int transferred;
    r = libusb_bulk_transfer(handle_,
        endpoint,      
        data,
        length,
        &transferred,
        timeout_ms);
    if (r != 0) {
        LOG_E("Bulk OUT transfer failed: %d", r);
        return UP3D_E_FAIL;
    }

    sndCnt = transferred;
    // LOG(DEBUG) << "Bulk OUT sndCnt " << transferred << " bytes.";

    return UP3D_E_OK;
}

UP3D_ECODE_t USBTransfer::receiveData(uint8_t endpoint, uint8_t* data, size_t length, size_t &recvCnt, uint32_t timeout_ms){
    int r;
    int transferred;
    r = libusb_bulk_transfer(handle_,
        endpoint | 0x80,      
        data,
        length,
        &transferred,
        timeout_ms);
    if (r != 0) {
        LOG_E("Bulk IN transfer failed: %d", r); 
        return UP3D_E_FAIL;
    }

    recvCnt = transferred;
    // LOG(DEBUG) << "Bulk IN transferred " << transferred << " bytes.";

    return UP3D_E_OK;
}

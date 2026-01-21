#include "UP3DTransfer.h"
#include "log_stream.h"

UP3DTransfer::UP3DTransfer(){

}

UP3DTransfer::~UP3DTransfer(){

}

bool UP3DTransfer::open(){
    if(false == usbTransfer_.openDevice(VID, PID)){
        LOG_E("Failed to open USB device! ");
        return false;
    }

    cmd_buf_size_ = usbTransfer_.getEndPointMaxPacketSize(cmd_ep_);
    LOG_I("Command Endpoint Max Packet Size: %zu", cmd_buf_size_);
    cmd_out_buf_ = new uint8_t[cmd_buf_size_];
    cmd_in_buf_ = new uint8_t[cmd_buf_size_];
    
    is_open_ = true;
    return true;
}

bool UP3DTransfer::close(void){
    if(false == usbTransfer_.closeDevice()){
        LOG_E("Failed to close USB device!");
        return false;
    }

    is_open_ = false;

    delete[] cmd_out_buf_;
    delete[] cmd_in_buf_;
    cmd_buf_size_ = 0;

    return true;
}

bool UP3DTransfer::isOpen(void){
    return is_open_;
}

size_t UP3DTransfer::readImage(uint8_t *data, size_t len){
    size_t recvCnt = 0;
    UP3D_ECODE_t ret = usbTransfer_.receiveData(stream_ep_, data, len, recvCnt, 5000);
    if(UP3D_E_OK != ret){
        LOG_E("Failed to read image data! ECODE: %d", ret);
        return 0;
    }

    return recvCnt;
}

// CMD -------------------------------------------------------------------------------------
bool UP3DTransfer::sendCmd(uint8_t *pkg_req, uint8_t *pkg_resp, size_t timeout_ms){
    
    if(false == is_open_){
        LOG_E("Device not open!");
        return false;
    }

    struct UP3DCmdPkg* pkg = (struct UP3DCmdPkg*)pkg_req;
    if(pkg->length + UP3D_CMD_HEADER_SIZE > cmd_buf_size_){
        LOG_E("Command package size exceeds buffer size! Pkg Size: %zu, Buffer MaxSize: %zu", 
            pkg->length + UP3D_CMD_HEADER_SIZE, cmd_buf_size_);
        return false;
    }

    size_t sendCnt = 0;
    UP3D_ECODE_t ret = usbTransfer_.sendData(cmd_ep_, (uint8_t*)pkg, pkg->length + UP3D_CMD_HEADER_SIZE, sendCnt, timeout_ms);
    if(UP3D_E_OK != ret){
        LOG_E("Failed to send command! ECODE: %d", ret);
        return false;
    }

    int retry = 0;
    while(1){
        size_t recvCnt = 0;
        ret = usbTransfer_.receiveData(cmd_ep_, (uint8_t*)pkg_resp, cmd_buf_size_, recvCnt, timeout_ms);
        if(UP3D_E_OK != ret){
            retry++;
            if(retry >= 3){
                LOG_E("Failed to receive command response! ECODE: %d", ret);
                return false;
            }
            LOG_W("Retry to receive command response... Retry Count: %d", retry);
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            continue;
        } else{
            break;
        }
    }
        
    return true;
}

bool UP3DTransfer::getComm(uint8_t cmd, uint8_t* data, size_t len){
    struct UP3DCmdPkg* pkg_req = (struct UP3DCmdPkg*)cmd_out_buf_;
    struct UP3DCmdPkg* pkg_resp = (struct UP3DCmdPkg*)cmd_in_buf_;

    memset(pkg_req, 0, sizeof(struct UP3DCmdPkg));
    memset(pkg_resp, 0, sizeof(struct UP3DCmdPkg));
    pkg_req->header = UP3D_CMD_HEADER;
    pkg_req->cmd = cmd;
    pkg_req->length = 0;

    if(false == sendCmd((uint8_t*)pkg_req, (uint8_t*)pkg_resp, 1000)){
        LOG_E("getComm - Failed to sendCmd ! cmd: 0x%02X", pkg_req->cmd);
        return false;
    }

    if(pkg_resp->status != UP3D_CMD_SUCCESS){
        LOG_E("getComm - sendCmd failed! Status: %d, cmd: 0x%02X", 
            (int)pkg_resp->status, pkg_req->cmd);
        return false;
    }

    if(pkg_resp->length < len){
        LOG_E("getComm - Invalid data length! Length: %zu, Expected Length: %zu cmd: 0x%02X", 
            pkg_resp->length, len, cmd);
        return false;
    }

    memcpy(data, pkg_resp->data, len);

    return true;
}

bool UP3DTransfer::setComm(uint8_t cmd, uint8_t* data, size_t len){
    struct UP3DCmdPkg* pkg_req = (struct UP3DCmdPkg*)cmd_out_buf_;
    struct UP3DCmdPkg* pkg_resp = (struct UP3DCmdPkg*)cmd_in_buf_;

    memset(pkg_req, 0, sizeof(struct UP3DCmdPkg));
    memset(pkg_resp, 0, sizeof(struct UP3DCmdPkg));
    pkg_req->header = UP3D_CMD_HEADER;
    pkg_req->cmd = cmd;
    memcpy(pkg_req->data, data, len);
    pkg_req->length = len;

    if(false == sendCmd((uint8_t*)pkg_req, (uint8_t*)pkg_resp, 1000)){
        LOG_E("setComm - Failed to sendCmd ! cmd: 0x%02X", pkg_req->cmd);
        return false;
    }

    if(pkg_resp->status != UP3D_CMD_SUCCESS){
        LOG_E("setComm - sendCmd failed! Status: %d, cmd: 0x%02X", 
            (int)pkg_resp->status, pkg_req->cmd);
        return false;
    }

    return true;
}

bool UP3DTransfer::streamCtrl(bool enable){
    return setComm(UP3D_CMD_STREAM_CTRL, (uint8_t*)&enable, sizeof(bool));
}

bool UP3DTransfer::getMPUData(struct UP3DMPUData &mpu_data){
    return getComm(UP3D_CMD_GET_MPU, (uint8_t*)&mpu_data, sizeof(struct UP3DMPUData));
}

bool UP3DTransfer::setScannerHeaderTemprature(float temprature){
    return setComm(UP3D_CMD_SET_SCNNER_HEAD_TEMPERATURE, (uint8_t*)&temprature, sizeof(float));
}

bool UP3DTransfer::getScannerHeaderTemprature(float &temprature){
    return getComm(UP3D_CMD_GET_SCNNER_HEAD_TEMPERATURE, (uint8_t*)&temprature, sizeof(float));
}

bool UP3DTransfer::setFanSpeed(uint32_t speed){
    return setComm(UP3D_CMD_SET_FAN_SPEED, (uint8_t*)&speed, sizeof(uint32_t));
}

bool UP3DTransfer::getFanSpeed(uint32_t &speed){
    return getComm(UP3D_CMD_GET_FAN_SPEED, (uint8_t*)&speed, sizeof(uint32_t));
}

bool UP3DTransfer::getScannerHeaderType(uint8_t &type){
    return getComm(UP3D_CMD_GET_SCNNER_HEAD_TYPE, (uint8_t*)&type, sizeof(uint8_t));
}

bool UP3DTransfer::getKeyStatus(uint8_t &status){
    return getComm(UP3D_CMD_GET_KEY_STATUS, (uint8_t*)&status, sizeof(uint8_t));
}

bool UP3DTransfer::setFPGAStatus(uint8_t status){
    return setComm(UP3D_CMD_SET_FPGA_STATUS, (uint8_t*)&status, sizeof(uint8_t));
}

bool UP3DTransfer::getFPGAStatus(uint8_t &status){
    return getComm(UP3D_CMD_GET_FPGA_STATUS, (uint8_t*)&status, sizeof(uint8_t));
}

bool UP3DTransfer::setDLPCStatus(uint8_t status){
    return setComm(UP3D_CMD_SET_DLPC_STATUS, (uint8_t*)&status, sizeof(uint8_t));
}

bool UP3DTransfer::getDLPCStatus(uint8_t &status){
    return getComm(UP3D_CMD_GET_DLPC_STATUS, (uint8_t*)&status, sizeof(uint8_t));
}

bool UP3DTransfer::getPeripheralsStatus(struct UP3DPeripheralsStatus &status){
    return getComm(UP3D_CMD_GET_MIXED_STATUS, (uint8_t*)&status, sizeof(struct UP3DPeripheralsStatus));
}


bool UP3DTransfer::flashSelect(UP3DCmdFlashType_t type){
    return setComm(UP3D_CMD_FLASH_SELECT, (uint8_t*)&type, sizeof(UP3DCmdFlashType_t));
}

bool UP3DTransfer::flashErase(uint16_t sector_index, uint16_t sector_count){
    struct UP3DCmdPkg* pkg_req = (struct UP3DCmdPkg*)cmd_out_buf_;
    struct UP3DCmdPkg* pkg_resp = (struct UP3DCmdPkg*)cmd_in_buf_;

    pkg_req->header = UP3D_CMD_HEADER;
    pkg_req->cmd = UP3D_CMD_FLASH_ERASE;
    uint16_t *p = (uint16_t*)pkg_req->data;
    p[0] = sector_index;
    p[1] = sector_count;
    pkg_req->length = 4;

    if(false == sendCmd((uint8_t*)pkg_req, (uint8_t*)pkg_resp, 1000)){
        LOG_E("flashErase - Failed to sendCmd ! cmd: 0x%02X", pkg_req->cmd);
        return false;
    }

    if(pkg_resp->status != UP3D_CMD_SUCCESS){
        LOG_E("flashErase - sendCmd failed! Status: %d, cmd: 0x%02X", 
            (int)pkg_resp->status, pkg_req->cmd);
        return false;
    }

    return true;
}

bool UP3DTransfer::flashWrite(uint32_t addr, uint8_t *data, uint32_t len){
    struct UP3DCmdPkg* pkg_req = (struct UP3DCmdPkg*)cmd_out_buf_;
    struct UP3DCmdPkg* pkg_resp = (struct UP3DCmdPkg*)cmd_in_buf_;

    if(cmd_buf_size_ < sizeof(uint32_t) + len + UP3D_CMD_HEADER_SIZE){
        LOG_E("flashWrite - Data length exceeds command buffer size! Data Length: %u, Buffer MaxSize: %zu", 
            len, cmd_buf_size_ - UP3D_CMD_HEADER_SIZE - sizeof(uint32_t));
        return false;
    }

    pkg_req->header = UP3D_CMD_HEADER;
    pkg_req->cmd = UP3D_CMD_FLASH_WRITE;
    uint32_t *p = (uint32_t*)pkg_req->data;
    p[0] = addr;
    p[1] = len;
    memcpy(pkg_req->data + 8, data, len);
    pkg_req->length = 8 + len;

    if(false == sendCmd((uint8_t*)pkg_req, (uint8_t*)pkg_resp, 1000)){
        LOG_E("flashWrite - Failed to sendCmd ! cmd: 0x%02X", pkg_req->cmd);
        return false;
    }

    if(pkg_resp->status != UP3D_CMD_SUCCESS){
        LOG_E("flashWrite - sendCmd failed! Status: %d, cmd: 0x%02X", 
            (int)pkg_resp->status, pkg_req->cmd);
        return false;
    }

    return true;
}

bool UP3DTransfer::flashRead(uint32_t addr, uint8_t *data, uint32_t len){
    struct UP3DCmdPkg* pkg_req = (struct UP3DCmdPkg*)cmd_out_buf_;
    struct UP3DCmdPkg* pkg_resp = (struct UP3DCmdPkg*)cmd_in_buf_;

    if(cmd_buf_size_ < sizeof(uint32_t) + len + UP3D_CMD_HEADER_SIZE){
        LOG_E("flashRead - Data length exceeds command buffer size! Data Length: %u, Buffer MaxSize: %zu", 
            len, cmd_buf_size_ - UP3D_CMD_HEADER_SIZE - sizeof(uint32_t));
        return false;
    }
    
    pkg_req->header = UP3D_CMD_HEADER;
    pkg_req->cmd = UP3D_CMD_FLASH_READ;
    uint32_t *p = (uint32_t*)pkg_req->data;
    p[0] = addr;
    p[1] = len;
    pkg_req->length = 8;

    if(false == sendCmd((uint8_t*)pkg_req, (uint8_t*)pkg_resp, 1000)){
        LOG_E("flashRead - Failed to sendCmd ! cmd: 0x%02X", pkg_req->cmd);
        return false;
    }

    if(pkg_resp->status != UP3D_CMD_SUCCESS){
        LOG_E("flashRead - sendCmd failed! Status: %d, cmd: 0x%02X", 
            (int)pkg_resp->status, pkg_req->cmd);
        return false;
    }

    memcpy(data, pkg_resp->data, len);

    return true;
}

bool UP3DTransfer::flashVerify(uint32_t addr, uint32_t len, uint8_t *verify_data, uint32_t verify_len){
    struct UP3DCmdPkg* pkg_req = (struct UP3DCmdPkg*)cmd_out_buf_;
    struct UP3DCmdPkg* pkg_resp = (struct UP3DCmdPkg*)cmd_in_buf_;

    if(cmd_buf_size_ < sizeof(uint32_t) + len + UP3D_CMD_HEADER_SIZE){
        LOG_E("flashVerify - Data length exceeds command buffer size! Data Length: %u, Buffer MaxSize: %zu", 
            verify_len, cmd_buf_size_ - UP3D_CMD_HEADER_SIZE - 3*sizeof(uint32_t));
        return false;
    }

    pkg_req->header = UP3D_CMD_HEADER;
    pkg_req->cmd = UP3D_CMD_FLASH_VERIFY;
    uint32_t *p = (uint32_t*)pkg_req->data;
    p[0] = addr;
    p[1] = len;
    p[2] = verify_len;
    memcpy(pkg_req->data + 3*sizeof(uint32_t), verify_data, verify_len);
    pkg_req->length = 3*sizeof(uint32_t) + verify_len;

    if(false == sendCmd((uint8_t*)pkg_req, (uint8_t*)pkg_resp, 1000)){
        LOG_E("flashVerify - Failed to sendCmd ! cmd: 0x%02X", pkg_req->cmd);
        return false;
    }

    if(pkg_resp->status != UP3D_CMD_SUCCESS){
        LOG_E("flashVerify - sendCmd failed! Status: %d, cmd: 0x%02X", 
            (int)pkg_resp->status, pkg_req->cmd);
        return false;
    }

    return true;
}

bool UP3DTransfer::getVersionInfo(struct UP3DVersionInfo &ver_info){
    return getComm(UP3D_CMD_GET_VERSION, (uint8_t*)&ver_info, sizeof(struct UP3DVersionInfo));
}

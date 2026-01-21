#include "UP3DTransfer.h"
#include "log_stream.h"

UP3DTransfer::UP3DTransfer(){

}

UP3DTransfer::~UP3DTransfer(){

}

bool UP3DTransfer::open(){
    if(false == usbTransfer_.openDevice(VID, PID)){
        LOG(ERR) << "Failed to open USB device!";
        return false;
    }

    cmd_buf_size_ = usbTransfer_.getEndPointMaxPacketSize(cmd_ep_);
    LOG(INFO) << "Command Endpoint Max Packet Size: " <<  cmd_buf_size_;
    cmd_out_buf_ = new uint8_t[cmd_buf_size_];
    cmd_in_buf_ = new uint8_t[cmd_buf_size_];
    
    is_open_ = true;
    return true;
}

bool UP3DTransfer::close(void){
    if(false == usbTransfer_.closeDevice()){
        LOG(ERR) << "Failed to close USB device!";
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

bool UP3DTransfer::sendCmd(uint8_t *pkg_req, uint8_t *pkg_resp, size_t timeout_ms){
    
    if(false == is_open_){
        LOG(ERR) << "Device not open!";
        return false;
    }

    struct up3d_cmd* pkg = (struct up3d_cmd*)pkg_req;
    if(pkg->length + UP3D_CMD_HEADER_SIZE > cmd_buf_size_){
        LOG(ERR) << "Command package size exceeds buffer size! Pkg Size: " 
            << pkg->length + UP3D_CMD_HEADER_SIZE 
            << ", Buffer MaxSize: " << cmd_buf_size_;
        return false;
    }

    size_t sendCnt = 0;
    UP3D_ECODE_t ret = usbTransfer_.sendData(cmd_ep_, (uint8_t*)pkg, pkg->length + UP3D_CMD_HEADER_SIZE, sendCnt, timeout_ms);
    if(UP3D_E_OK != ret){
        LOG(ERR) << "Failed to send command! ECODE: " << ret;
        return false;
    }

    size_t recvCnt = 0;
    ret = usbTransfer_.receiveData(cmd_ep_, (uint8_t*)pkg_resp, cmd_buf_size_, recvCnt, timeout_ms);
    if(UP3D_E_OK != ret){
        LOG(ERR) << "Failed to receive command response! ECODE: " << ret;
        return false;
    }

    return true;
}

bool UP3DTransfer::streamCtrl(bool enable){
    struct up3d_cmd* pkg_req = (struct up3d_cmd*)cmd_out_buf_;
    struct up3d_cmd* pkg_resp = (struct up3d_cmd*)cmd_in_buf_;

    pkg_req->header = UP3D_CMD_HEADER;
    pkg_req->cmd = UP3D_CMD_STREAM_CTRL;
    pkg_req->data[0] = enable ? 1 : 0;
    pkg_req->length = 1;

    if(false == sendCmd((uint8_t*)pkg_req, (uint8_t*)pkg_resp, 1000)){
        LOG(ERR) << "Failed to send stream control command!";
        return false;
    }

    if(pkg_resp->status != UP3D_CMD_SUCCESS){
        LOG(ERR) << "Stream control command failed! Status: " << (int)pkg_resp->status;
        return false;
    }

    return true;
}

size_t UP3DTransfer::readImage(uint8_t *data, size_t len){
    size_t recvCnt = 0;
    UP3D_ECODE_t ret = usbTransfer_.receiveData(stream_ep_, data, len, recvCnt, 5000);
    if(UP3D_E_OK != ret){
        LOG(ERR) << "Failed to read image data! ECODE: " << ret;
        return 0;
    }

    return recvCnt;
}

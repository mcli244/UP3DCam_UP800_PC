// UP3DCam_FX5.cpp : 此文件包含 "main" 函数。程序执行将在此处开始并结束。
//

#include <iostream>
#include <thread>
#include "UP3DTransfer.h"
#include "Up3dDatCircularBuffer.h"
#include "log_stream.h"

using namespace up3d;

const int Up3dDatCircularBufferCNT = 30;
const int Up3dDatCircularBufferSize = 640 * 480 * 2;
std::unique_ptr<Up3dDatCircularBuffer> up3dDatCulbuf;
UP3DTransfer up3dTransfer;


size_t recv_bytes = 0;

void calFPS(int id){
    LOG_I("Thread %d is running.", id);
    size_t last_bytes = 0;
    while (1) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        size_t current_bytes = recv_bytes;
        size_t diff = current_bytes - last_bytes;
        last_bytes = current_bytes;
        double fps = diff / 1024.0; 
        LOG_I("Thread %d - Current Speed: %.2f KB/s BufferCntMax:%d BufferCnt:%d", 
            id, fps, up3dDatCulbuf->getUesedCntMax(), up3dDatCulbuf->getUesedCnt());
    }
}

void consumer(int id){
    LOG_I("Thread %d is running.", id);
    struct up3d_dat_buf* pBuf;
    while(1){
        pBuf = up3dDatCulbuf->popBuffer();
        if(pBuf){
            up3dDatCulbuf->putBuffer(pBuf);
        } else {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }
}

void producer(int id) {
    LOG_I("Thread %d is running.", id);

    struct up3d_dat_buf* pBuf;
    while (1) {
        pBuf = up3dDatCulbuf->getBuffer();
        int r = up3dTransfer.readImage(pBuf->buf, pBuf->bufSize);
        if (r != 0) {
            recv_bytes += r;
            pBuf->valid = true;
            pBuf->bufBytesUsed = r;
            up3dDatCulbuf->pushBuffer(pBuf);
        } else {
            LOG_E("Thread %d - Failed to read image data!", id);
        }
    }

    LOG_I("Thread %d is exiting.", id);
}

void UP3DTransferCmdTest(void){
    struct UP3DMPUData mpu_data;
    struct UP3DPeripheralsStatus periph_status;
    float temprature = 38.5;
    uint32_t speed = 12345;
    uint8_t type;
    uint8_t status = 0xA5;
    uint8_t data[1024];
    struct UP3DVersionInfo version;

    if(true == up3dTransfer.getMPUData(mpu_data)){
        LOG_I("MPU Data: ax=%.2f ay=%.2f az=%.2f gx=%.2f gy=%.2f gz=%.2f",
            mpu_data.accel_x, mpu_data.accel_y, mpu_data.accel_z,
            mpu_data.gyro_x, mpu_data.gyro_y, mpu_data.gyro_z);
    } else {
        LOG_E("Failed to get MPU data!");
    }
    
    
    #if 1
    if(up3dTransfer.setScannerHeaderTemprature(temprature)){
        LOG_I("Set scanner header temperature to %.2f successfully.", temprature);
    } else {
        LOG_E("Failed to set scanner header temperature!");
    }
    

    if(up3dTransfer.getScannerHeaderTemprature(temprature)){
        LOG_I("Current scanner header temperature: %.2f", temprature);
    } else {
        LOG_E("Failed to get scanner header temperature!");
    }
    

    if(up3dTransfer.setFanSpeed(speed)){
        LOG_I("Set fan speed to %u successfully.", speed);
    } else {
        LOG_E("Failed to set fan speed!");
    }
    

    if(up3dTransfer.getFanSpeed(speed)){
        LOG_I("Current fan speed: %u", speed);
    } else {
        LOG_E("Failed to get fan speed!");
    }
    

    if(up3dTransfer.getScannerHeaderType(type)){
        LOG_I("Current scanner header type: %u", type);
    } else {
        LOG_E("Failed to get scanner header type!");
    }
    

    if(up3dTransfer.getKeyStatus(status)){
        LOG_I("Current key status: %u", status);
    } else {
        LOG_E("Failed to get key status!");
    }
    

    if(up3dTransfer.setFPGAStatus(status)){
        LOG_I("Set FPGA status to %u successfully.", status);
    } else {
        LOG_E("Failed to set FPGA status!");
    }
    

    if(up3dTransfer.getFPGAStatus(status)){
        LOG_I("Current FPGA status: %u", status);
    } else {
        LOG_E("Failed to get FPGA status!");
    }
    

    if(up3dTransfer.setDLPCStatus(status)){
        LOG_I("Set DLPC status to %u successfully.", status);
    } else {
        LOG_E("Failed to set DLPC status!");
    }
    

    if(up3dTransfer.getDLPCStatus(status)){
        LOG_I("Current DLPC status: %u", status);
    } else {
        LOG_E("Failed to get DLPC status!");
    }
    

    if(up3dTransfer.getPeripheralsStatus(periph_status)){
        LOG_I("Peripherals Status: \r\nscanner_head_temperature=%.2f \r\nfan_speed=%u \r\nscanner_head_type=%u \r\nkey_status=%u \r\nfpga_status=%u \r\ndlpc_status=%u",
            periph_status.scanner_head_temperature,
            periph_status.fan_speed,
            periph_status.scanner_head_type,
            periph_status.key_status,
            periph_status.fpga_status,
            periph_status.dlpc_status);
    } else {
        LOG_E("Failed to get peripherals status!");
    }
    

    if(up3dTransfer.getVersionInfo(version)){
        LOG_I("Version Info: FPGA=%02X%02X DLPC=%02X%02X FX5=%02X%02X",
            version.fpga[0], version.fpga[1],
            version.dlpc[0], version.dlpc[1],
            version.fx5[0], version.fx5[1]);
    } else {
        LOG_E("Failed to get version info!");
    }
    

    //FLASH -----------------------------------------------
    if(up3dTransfer.flashSelect(UP3D_FLASH_DLPC_FIRMWARE)){
        LOG_I("Selected DLPC firmware flash successfully.");
    } else {
        LOG_E("Failed to select DLPC firmware flash!");
    }
    

    if(up3dTransfer.flashErase(0, 16)){
        LOG_I("Erased flash successfully.");
    } else {
        LOG_E("Failed to erase flash!");
    }
    

    if(up3dTransfer.flashWrite(0, data, 512)){
        LOG_I("Wrote data to flash successfully.");
    } else {
        LOG_E("Failed to write data to flash!");
    }
    

    if(up3dTransfer.flashRead(0, data, 512)){
        LOG_I("Read data from flash successfully.");
    } else {
        LOG_E("Failed to read calibration data from flash!");
    }
    

    if(up3dTransfer.flashVerify(0, 512, data, 32)){
        LOG_I("Verified flash data successfully.");
    } else {
        LOG_E("Failed to verify flash data!");
    }
    

    #endif
}

void UP3DTransferTest(void){

    if(false == up3dTransfer.open()){
        LOG_E("Failed to open UP3DTransfer!");
        return;
    }
    LOG_I("UP3DTransfer opened successfully.");
    
    UP3DTransferCmdTest();

    // Start streaming
    up3dTransfer.streamCtrl(true);
    std::unique_ptr<Up3dDatCircularBuffer> _up3dDatCulbuf(new Up3dDatCircularBuffer(Up3dDatCircularBufferCNT, Up3dDatCircularBufferSize));
    up3dDatCulbuf = std::move(_up3dDatCulbuf);
    std::thread t1(producer, 1);
    std::thread t2(calFPS, 2);
    std::thread t3(consumer, 3);
    t3.detach();
    t2.detach();
    t1.join();

    if(false == up3dTransfer.close()){
        LOG_E("Failed to close UP3DTransfer!");
        return;
    }
}

int main()
{
    std::cout << "Hello World!" << std::endl;

    Logger::getInstance().setLogFile("up3d_drv.log");
    Logger::getInstance().setConsoleOutput(true);
    Logger::getInstance().setAsyncOutput(true);
    Logger::getInstance().setOutputLevel(LogLevel::INFO);
    UP3DTransferTest();
}

// 运行程序: Ctrl + F5 或调试 >“开始执行(不调试)”菜单
// 调试程序: F5 或调试 >“开始调试”菜单

// 入门使用技巧: 
//   1. 使用解决方案资源管理器窗口添加/管理文件
//   2. 使用团队资源管理器窗口连接到源代码管理
//   3. 使用输出窗口查看生成输出和其他消息
//   4. 使用错误列表窗口查看错误
//   5. 转到“项目”>“添加新项”以创建新的代码文件，或转到“项目”>“添加现有项”以将现有代码文件添加到项目
//   6. 将来，若要再次打开此项目，请转到“文件”>“打开”>“项目”并选择 .sln 文件

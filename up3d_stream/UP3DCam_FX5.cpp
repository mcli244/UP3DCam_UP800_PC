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


void UP3DTransferTest(void){

    if(false == up3dTransfer.open()){
        LOG_E("Failed to open UP3DTransfer!");
        return;
    }
    LOG_I("UP3DTransfer opened successfully.");
    
    // up3dTransfer.streamCtrl(true);
    // up3dTransfer.streamCtrl(false);

    struct UP3DMPUData mpu_data;
    struct UP3DPeripheralsStatus periph_status;
    float temprature = 38.5;
    uint32_t speed = 12345;
    uint8_t type;
    uint8_t status;
    uint8_t data[1024];
    struct UP3DVersionInfo version;

    up3dTransfer.getMPUData(mpu_data);
    // up3dTransfer.setScannerHeaderTemprature(temprature);
    // up3dTransfer.getScannerHeaderTemprature(temprature);
    // up3dTransfer.setFanSpeed(speed);
    // up3dTransfer.getFanSpeed(speed);
    // up3dTransfer.getScannerHeaderType(type);
    // up3dTransfer.getKeyStatus(status);
    // up3dTransfer.setFPGAStatus(status);
    // up3dTransfer.getFPGAStatus(status);
    // up3dTransfer.setDLPCStatus(status);
    // up3dTransfer.getDLPCStatus(status);
    // up3dTransfer.getPeripheralsStatus(periph_status);

    // up3dTransfer.flashSelect(UP3D_FLASH_DLPC_FIRMWARE);
    // up3dTransfer.flashErase(0x11, 0x22);
    // up3dTransfer.flashWrite(0x12345678, data, 512);
    // up3dTransfer.flashRead(0x12345678, data, 512);
    // up3dTransfer.flashVerify(0x12345678, 0x11223344, data, 32);

    // up3dTransfer.getVersionInfo(version);

    // std::unique_ptr<Up3dDatCircularBuffer> _up3dDatCulbuf(new Up3dDatCircularBuffer(Up3dDatCircularBufferCNT, Up3dDatCircularBufferSize));
    // up3dDatCulbuf = std::move(_up3dDatCulbuf);
    // std::thread t1(producer, 1);
    // std::thread t2(calFPS, 2);
    // std::thread t3(consumer, 3);
    // t3.detach();
    // t2.detach();
    // t1.join();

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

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
    LOG(INFO) << "Thread " << id << " is running.";
    size_t last_bytes = 0;
    while (1) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        size_t current_bytes = recv_bytes;
        size_t diff = current_bytes - last_bytes;
        last_bytes = current_bytes;
        double fps = diff / 1024.0; 
        LOG(INFO) << "Thread " << id << " - Current Speed: " 
            << fps << " KB/s" 
            <<  " BufferCntMax:" << up3dDatCulbuf->getUesedCntMax() 
            << " BufferCnt:" << up3dDatCulbuf->getUesedCnt();
    }
}

void consumer(int id){
    LOG(INFO) << "Thread " << id << " is running.";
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
    LOG(INFO) << "Thread " << id << " is running.";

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
            LOG(ERR) << "Bulk IN transfer failed: " << r;
        }
    }

    LOG(INFO) << "Thread " << id << " finished.";
}


void UP3DTransferTest(void){

    if(false == up3dTransfer.open()){
        LOG(ERR) << "Failed to open UP3DTransfer!";
        return;
    }
    LOG(INFO) << "UP3DTransfer opened successfully!";
    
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
        LOG(ERR) << "Failed to close UP3DTransfer!";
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

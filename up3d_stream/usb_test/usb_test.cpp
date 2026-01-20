
#if 0
#include <stdio.h>

#include "libusb.h"

static void print_devs(libusb_device** devs)
{
	libusb_device* dev;
	int i = 0, j = 0;
	uint8_t path[8];

	while ((dev = devs[i++]) != NULL) {
		struct libusb_device_descriptor desc;
		int r = libusb_get_device_descriptor(dev, &desc);
		if (r < 0) {
			fprintf(stderr, "failed to get device descriptor");
			return;
		}

		printf("%04x:%04x (bus %d, device %d)",
			desc.idVendor, desc.idProduct,
			libusb_get_bus_number(dev), libusb_get_device_address(dev));

		r = libusb_get_port_numbers(dev, path, sizeof(path));
		if (r > 0) {
			printf(" path: %d", path[0]);
			for (j = 1; j < r; j++)
				printf(".%d", path[j]);
		}
		printf("\n");
	}
}

int usb_test(void)
{
	libusb_device** devs;
	int r;
	ssize_t cnt;

	r = libusb_init(NULL);
	if (r < 0)
		return r;

	cnt = libusb_get_device_list(NULL, &devs);
	if (cnt < 0)
		return (int)cnt;

	print_devs(devs);
	libusb_free_device_list(devs, 1);

	system("pause");

	libusb_exit(NULL);
	return 0;
}

#else

#include <stdio.h>
#include <stdlib.h>
#include "libusb.h"
#include "up3d_cmd.h"

#include <iostream>
#include <thread>
#include <vector>

#include "Up3dDatCircularBuffer.h"

#define TIMEOUT 5000        // 超时(ms)
#define BUF_SIZE 512        // 缓冲区大小，可根据设备端点调整

libusb_device_handle *gl_usbhandle;
size_t recv_bytes = 0;
using namespace std;
using namespace up3d;

const int Up3dDatCircularBufferCNT = 30;
const int Up3dDatCircularBufferSize = 640 * 480 * 2;

std::unique_ptr<Up3dDatCircularBuffer> up3dDatCulbuf;

void calFPS(int id){
    std::cout << "Thread " << id << " is running." << std::endl;
    size_t last_bytes = 0;
    while (1) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        size_t current_bytes = recv_bytes;
        size_t diff = current_bytes - last_bytes;
        last_bytes = current_bytes;
        double fps = diff / 1024.0; // 转换为KB/s
        std::cout << "Thread " << id << " - Current Speed: " 
            << fps << " KB/s" 
            <<  " BufferCntMax" << up3dDatCulbuf->getUesedCntMax() 
            << " BufferCnt" << up3dDatCulbuf->getUesedCnt()
            << std::endl;
    }
}

void consume(int id){
    std::cout << "Thread " << id << " is running." << std::endl;
    struct up3d_dat_buf* pBuf;
    //std::this_thread::sleep_for(std::chrono::milliseconds(200));
    while(1){
        pBuf = up3dDatCulbuf->popBuffer();
        if(pBuf){
            // 处理数据
            // printf("Consumed buffer of size: %d\n", pBuf->bufSize);
            up3dDatCulbuf->putBuffer(pBuf);
        } else {
            // 没有可用数据，稍作等待
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }
}

void threadFunc(int id) {
    std::cout << "Thread " << id << " is running." << std::endl;
    int buf_size = 128 * 1024;
    std::vector<uint8_t> in_buf(buf_size); // 自动管理内存
    int transferred;

    struct up3d_dat_buf* pBuf;
    while (1) {
        pBuf = up3dDatCulbuf->getBuffer();
        int r = libusb_bulk_transfer(gl_usbhandle,
                                     0x83,  // IN端点
                                     pBuf->buf,
                                     pBuf->bufSize,
                                     &transferred,
                                     TIMEOUT);
        if (r == 0) {
            //printf("Bulk IN received %d bytes\n", transferred);
            recv_bytes += transferred;
            pBuf->valid = true;
            pBuf->bufBytesUsed = transferred;
            up3dDatCulbuf->pushBuffer(pBuf);
        } else {
            printf("Bulk IN transfer failed: %d\n", r);
        }

        // std::this_thread::sleep_for(std::chrono::milliseconds(100)); // 调节速率
    }

    std::cout << "Thread " << id << " exiting." << std::endl;
}

void ep_test(libusb_device_handle *dev_handle)
{
	int r;
    unsigned char out_buf[BUF_SIZE];
    unsigned char in_buf[BUF_SIZE];

    // ----- Bulk OUT 写数据 -----
    struct up3d_cmd *pkg = (struct up3d_cmd *)out_buf;
	pkg->header = UP3D_CMD_HEADER;
	pkg->cmd = UP3D_CMD_TEST;
	memset(pkg->data, 0xA5, 4);
	pkg->length = 4;

    int transferred;
    r = libusb_bulk_transfer(dev_handle,
        0x04,      
        out_buf,
        pkg->length + UP3D_CMD_HEADER_SIZE,
        &transferred,
        TIMEOUT);
    if (r == 0) {
        printf("Bulk OUT sent %d bytes\n", transferred);
    }
    else {
        printf("Bulk OUT transfer failed: %d\n", r);
    }

    // ----- Bulk IN 读数据 -----
    r = libusb_bulk_transfer(dev_handle,
        0x84,     
        in_buf,
        BUF_SIZE,
        &transferred,
        TIMEOUT);
    if (r == 0) {
        printf("Bulk IN received %d bytes: ", transferred);
        for (int i = 0; i < transferred; i++) {
            printf("%02X ", in_buf[i]);
        }
        printf("\n");
    }
    else {
        printf("Bulk IN transfer failed: %d\n", r);
    }
}

void stream_on(libusb_device_handle *dev_handle)
{
	int r;
    unsigned char out_buf[BUF_SIZE];
    unsigned char in_buf[BUF_SIZE];

    // ----- Bulk OUT 写数据 -----
    struct up3d_cmd *pkg = (struct up3d_cmd *)out_buf;
	pkg->header = UP3D_CMD_HEADER;
	pkg->cmd = UP3D_CMD_STREAM_CTRL;
	pkg->data[0] = 1; // Start streaming
	pkg->length = 1;

    int transferred;
    r = libusb_bulk_transfer(dev_handle,
        0x04,      
        out_buf,
        pkg->length + UP3D_CMD_HEADER_SIZE,
        &transferred,
        TIMEOUT);
    if (r == 0) {
        printf("Bulk OUT sent %d bytes\n", transferred);
    }
    else {
        printf("Bulk OUT transfer failed: %d\n", r);
    }

    // ----- Bulk IN 读数据 -----
    r = libusb_bulk_transfer(dev_handle,
        0x84,     
        in_buf,
        BUF_SIZE,
        &transferred,
        TIMEOUT);
    if (r == 0) {
        printf("Bulk IN received %d bytes: ", transferred);
        for (int i = 0; i < transferred; i++) {
            printf("%02X ", in_buf[i]);
        }
        printf("\n");
    }
    else {
        printf("Bulk IN transfer failed: %d\n", r);
    }
}


int usb_test(void)
{
    libusb_context *ctx = NULL;
    libusb_device_handle *handle;
    int r;

    std::cout << "All threads finished." << std::endl;


    r = libusb_init(&ctx);
    if (r < 0) {
        fprintf(stderr, "Failed to initialize libusb: %d\n", r);
        return r;
    }

    uint16_t vid = 0x04b4;
    uint16_t pid = 0x00F1; 
    handle = libusb_open_device_with_vid_pid(ctx, vid, pid);	// 注意在WINDOWS下要卸载原来的CYUSB驱动并安装libusb驱动才行
    if (!handle) {
        printf("Device not found (VID: %04x, PID: %04x)\n", vid, pid);
        libusb_exit(ctx);
        return -1;
    }

    printf("Device opened successfully!\n");

    if (libusb_kernel_driver_active(handle, 0) == 1) {
        libusb_detach_kernel_driver(handle, 0);
    }

    r = libusb_claim_interface(handle, 0);
    if (r != 0) {
        fprintf(stderr, "Failed to claim interface: %d\n", r);
        libusb_close(handle);
        libusb_exit(ctx);
        return r;
    }

 
    struct libusb_device_descriptor desc;
    libusb_device *dev = libusb_get_device(handle);
    r = libusb_get_device_descriptor(dev, &desc);
    if (r < 0) {
        fprintf(stderr, "Failed to get device descriptor\n");
    } else {
        printf("Vendor ID : %04x\n", desc.idVendor);
        printf("Product ID: %04x\n", desc.idProduct);
        printf("Num Configs: %d\n", desc.bNumConfigurations);
        printf("Device Class: %02x\n", desc.bDeviceClass);
    }

	ep_test(handle);
    stream_on(handle);

    std::unique_ptr<Up3dDatCircularBuffer> _up3dDatCulbuf(new Up3dDatCircularBuffer(Up3dDatCircularBufferCNT, Up3dDatCircularBufferSize));
    up3dDatCulbuf = std::move(_up3dDatCulbuf);
    gl_usbhandle = handle;
    std::thread t1(threadFunc, 1);
    std::thread t2(calFPS, 2);
    std::thread t3(consume, 3);
    t3.detach();
    t2.detach();
    t1.join();

    libusb_release_interface(handle, 0);
    libusb_close(handle);
    libusb_exit(ctx);

    printf("Device closed and resources freed.\n");

    system("pause");
    return 0;
}

#endif
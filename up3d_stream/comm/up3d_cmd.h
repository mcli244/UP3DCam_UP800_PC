#ifndef __UP3D_CMD_H__
#define __UP3D_CMD_H__

#include <stdint.h>

/*************************************
 * header(2B) | cmd(1B) | status(1B) | length(2B) |  | data(nB) |
 * | 0xAA3D | cmd  | status | length | data |
 */

#define UP3D_CMD_HEADER            0xAA3D
#define UP3D_CMD_HEADER_H      ((uint8_t)((UP3D_CMD_HEADER >> 8) & 0xFF))
#define UP3D_CMD_HEADER_L      ((uint8_t)(UP3D_CMD_HEADER & 0xFF))
#define UP3D_CMD_HEADER_SIZE       6

typedef enum
{
    UP3D_CMD_SUCCESS = 0x00U,        /**< Successful */
    UP3D_CMD_FAILD = 0x01U,     /**< One or more invalid parameters */
} UP3DCmdStatus_t;

typedef enum
{
    UP3D_FLASH_FPGA_FIRMWARE    = 0x00,
    UP3D_FLASH_DLPC_FIRMWARE    = 0x01,
    UP3D_FLASH_CALIBRATION_DATA = 0x02,
    UP3D_FLASH_BUSINESS_INFO    = 0x03
} UP3DCmdFlashType_t;

struct UP3DCmdPkg
{
    uint16_t header;
    uint8_t  cmd;
    uint8_t  status;
    uint16_t length;
    uint8_t  data[1];
};

struct UP3DPeripheralsStatus
{
    float scanner_head_temperature;
    uint32_t fan_speed;
    uint8_t scanner_head_type;
    uint8_t key_status;
    uint8_t fpga_status;
    uint8_t dlpc_status;
};

struct UP3DMPUData
{
    float accel_x;
    float accel_y;
    float accel_z;
    float gyro_x;
    float gyro_y;
    float gyro_z;
};

/********************************************
 * Byte[0]:0x18 = 24 年
 * Byte[1]:0x93 = 9月第3周
 *********************************************/
struct UP3DVersionInfo
{
    uint8_t fpga[2];
    uint8_t dlpc[2];
    uint8_t fx5[2];
};

typedef enum
{
    // 0x00 - 0x0F: reserved

    // ------------------- Transfer ---------------------------
    UP3D_CMD_I2C_WRITE                = 0x10,
    UP3D_CMD_I2C_READ                 = 0x11,
    UP3D_CMD_STREAM_CTRL              = 0x12,
    // 0x13 - 0x1F: reserved

    // ------------------- Data Operation ------------------------
    UP3D_CMD_FLASH_SELECT              = 0x20,  // See UP3DCmdFlashType_t
    UP3D_CMD_FLASH_ERASE               = 0x21,
    UP3D_CMD_FLASH_WRITE               = 0x22,
    UP3D_CMD_FLASH_READ                = 0x23,
    UP3D_CMD_FLASH_VERIFY              = 0x24,
    UP3D_CMD_GET_VERSION               = 0x25,
    // 0x25 - 0x2F: reserved

    // ------------------- Peripheral Control ------------------------
    UP3D_CMD_GET_MPU                        = 0x31,
    UP3D_CMD_SET_SCNNER_HEAD_TEMPERATURE    = 0x32,
    UP3D_CMD_GET_SCNNER_HEAD_TEMPERATURE    = 0x33,
    UP3D_CMD_SET_FAN_SPEED                  = 0x34,
    UP3D_CMD_GET_FAN_SPEED                  = 0x35,
    UP3D_CMD_GET_SCNNER_HEAD_TYPE           = 0x36,
    UP3D_CMD_GET_KEY_STATUS                 = 0x37,
    UP3D_CMD_SET_FPGA_STATUS                = 0x38,
    UP3D_CMD_GET_FPGA_STATUS                = 0x39,
    UP3D_CMD_SET_DLPC_STATUS                = 0x3a,
    UP3D_CMD_GET_DLPC_STATUS                = 0x3B,
    UP3D_CMD_GET_MIXED_STATUS               = 0x3F,

    UP3D_CMD_TEST                           = 0xFF,
} UP3DCmdCode_t;


#endif /*__UP3D_CMD_H__*/

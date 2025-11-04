/* This program/file is responsible for handling I2C communication and Register Operations */

/* Dev Notes: Raspberry Pi's I2C bus is available as /dev/i2c-n device files in Linux
 * Each Slave Device on that bus has its own address, like each sensor
 *
 * Way to talk to I2C slave device -> open the device file, write to it the register we want to read,
 * and then read back bytes
 * */

#include "../include/icm20948.h"
#include "../include/ak09916_magnetometer.h"
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdint.h>
#include <sys/ioctl.h>
#include <string.h>
#include <linux/i2c-dev.h>

int i2c_fd = -1;
uint8_t dev_addr = ICM20948_ADDR;

// Write Bytes Helper -> writes a register + payload to whatever slave is currently selected
static int write_bytes(uint8_t reg, const uint8_t *buf, size_t len)
{
    uint8_t tmp[1 + len];
    tmp[0] = reg;
    memcpy(tmp + 1, buf, len);
    ssize_t w = write(i2c_fd, tmp, 1 + len);

    if (w != (ssize_t)(1 + len))
    {
        perror("i2c write_bytes");
        return -1;
    }
    return 0;
}
/* by default, all the sensor blocks are sleeping on the ICM20948 chip, thus making all register operations yield zeros (ref: ICM20948 DataSheet)
* Sequence to wake:
1. Select Bank0
2. Reset and Wake the Chip (PWR_MGMT_1)
3. Enable all axes (PWR_MGMT_2)
4. Configure Accel and Gyro Ranges on Bank2
*/
int icm20948_device_config()
{
    /* ----------------------  DEVICE CONFIG ---------------------- */

    uint8_t bank;

    // Select Bank 0
    bank = 0x00;
    write_bytes(0x7F, &bank, 1);

    // Reset device
    uint8_t rst = 0x80; // bit7 = DEVICE_RESET
    write_bytes(0x06, &rst, 1);
    usleep(100000); // wait 100 ms

    // Wake up and select auto clock source
    uint8_t pwr_mgmt_1 = 0x01;
    write_bytes(0x06, &pwr_mgmt_1, 1);
    usleep(10000);

    // Enable all accel + gyro axes
    uint8_t pwr_mgmt_2 = 0x00;
    write_bytes(0x07, &pwr_mgmt_2, 1);

    // Select Bank 2 to configure accel range
    bank = 0x20;
    write_bytes(0x7F, &bank, 1);

    uint8_t accel_config = 0x00; // ±2 g, no DLPF
    write_bytes(0x14, &accel_config, 1);

    // Return to Bank 0
    bank = 0x00;
    write_bytes(0x7F, &bank, 1);

    return 0;
}

int icm20948_init(const char *i2c_device, uint8_t addr)
{
    dev_addr = addr;

    if ((i2c_fd = open(i2c_device, O_RDWR)) < 0)
    {
        perror("open i2c device");
        return -1;
    }

    if (ioctl(i2c_fd, I2C_SLAVE, dev_addr) < 0)
    {
        perror("ioctl I2C_SLAVE");
        close(i2c_fd);
        return -1;
    }

    printf("ICM20948 initialized at address 0x%02X on %s\n", dev_addr, i2c_device);

    icm20948_device_config();

    return 0;
}

/* This function writes to the device file the register that needs to be read,
 * and then reads the bytes being streamed back to the call by it */
extern int read_bytes(uint8_t reg, uint8_t *buf, size_t len)
{
    if (write(i2c_fd, &reg, 1) != 1)
        return -1;

    if (read(i2c_fd, buf, len) != (int)len)
        return -1;
    return 0;
}

int icm20948_read_accel(vec3f_t *out)
{
    // 1. Ensure Bank 0
    uint8_t bank = 0x00;
    if (write_bytes(0x7F, &bank, 1) < 0)
    {
        fprintf(stderr, "Failed to select bank 0\n");
        return -1;
    }

    // 2. Read 6 bytes: ACCEL_XOUT_H (0x2D) .. ACCEL_ZOUT_L (0x32)
    uint8_t raw[6];
    if (read_bytes(0x2D, raw, 6) < 0)
    {
        fprintf(stderr, "Failed to read accel data registers\n");
        return -1;
    }

    int16_t ax = (raw[0] << 8) | raw[1];
    int16_t ay = (raw[2] << 8) | raw[3];
    int16_t az = (raw[4] << 8) | raw[5];

    // 3. Convert to g units (assuming ±2 g full-scale → 16384 LSB/g)
    out->x = ax / 16384.0f;
    out->y = ay / 16384.0f;
    out->z = az / 16384.0f;

    return 0;
}

int icm20948_read_gyro(vec3f_t *out)
{
    uint8_t raw[6];

    // TODO: to be replaced with actual register addresses for the gyroscope on chip
    if (read_bytes(0x33, raw, 6) < 0)
        return -1;

    int16_t gx = (raw[0] << 8) | raw[1];
    int16_t gy = (raw[2] << 8) | raw[3];
    int16_t gz = (raw[4] << 8) | raw[5];

    out->x = gx / 131.0f; // assuming ±250 dps
    out->y = gy / 131.0f;
    out->z = gz / 131.0f;
    printf("check - %f", out->x);
    return 0;
}

int icm20948_read_magneto(vec3f_t *out)
{
    uint8_t raw[6];

    // TODO: to be replaced with actual register addresses for the gyroscope on chip
    if (read_bytes(0x33, raw, 6) < 0)
        return -1;

    int16_t gx = (raw[0] << 8) | raw[1];
    int16_t gy = (raw[2] << 8) | raw[3];
    int16_t gz = (raw[4] << 8) | raw[5];

    out->x = gx / 131.0f; // assuming ±250 dps
    out->y = gy / 131.0f;
    out->z = gz / 131.0f;
    return 0;
}

int icm20948_read_temp(float *temp)
{
    uint8_t raw[2];

    // TODO: Replace with actual temp register on the chip
    if (read_bytes(0x39, raw, 2) < 0)
        return -1;

    int16_t t = (raw[0] << 8) | raw[1];
    *temp = ((float)t - 21.0f) / 333.87f + 21.0f; // per datasheet formula
    return 0;
}

int icm20948_read_all(imu_data_t *out)
{
    // TODO: temporary fix for Gyro Data - remove later or correct maintaining sensor state
    uint8_t bank0 = 0x00;
    write_bytes(0x7F, &bank0, 1); // ensure Bank 0 before reading data

    if (icm20948_read_accel(&out->accel) < 0)
        return -1;
    if (icm20948_read_gyro(&out->gyro) < 0)
        return -1;
    if (icm20948_read_magneto(&out->magneto) < 0)
        return -1;
    if (icm20948_read_temp(&out->temp) < 0)
        return -1;
    return 0;
}

void icm20948_close(void)
{
    if (i2c_fd >= 0)
        close(i2c_fd);
}

int icm20948_check_sensor_state(icm20948_status_t *status)
{
    uint8_t val;

    if (read_bytes(0x00, &val, 1) < 0)
    {
        fprintf(stderr, "ICM20948: failed to read WHO_AM_I\n");
        return -1;
    }

    if (val != 0xEA)
        fprintf(stderr, "ICM20948: unexpected WHO_AM_I=0x%02X (expected 0xEA)\n", val);

    // --- Read PWR_MGMT_1 (sleep bit) ---
    if (read_bytes(0x06, &val, 1) < 0)
        return -1;
    status->device_awake = ((val & 0x40) == 0); // bit6 = SLEEP, 0=awake

    // --- Read PWR_MGMT_2 (sensor enables) ---
    if (read_bytes(0x07, &val, 1) < 0)
        return -1;
    status->gyro_enabled = ((val & 0x38) == 0);  // bits[5:3] gyro disable
    status->accel_enabled = ((val & 0x07) == 0); // bits[2:0] accel disable

    return 0;
}

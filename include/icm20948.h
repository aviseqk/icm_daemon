/*
 * The public interface between the hardware (ICM-20948) and the daemon (or any other client)
 * */

#ifndef ICM20948_H
#define ICM20948_H

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stddef.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>

#define ICM20948_ADDR 0x69 // default I2C address
#define ICM20948_I2C_DEV "/dev/i2c-1"

typedef struct vec3f_t
{
    float x, y, z;
} vec3f_t;

typedef struct imu_data_t
{
    vec3f_t accel;
    vec3f_t gyro;
    vec3f_t magneto;
    float temp; // TODO: check for the temp value in the hardware data line
} imu_data_t;

typedef struct icm20948_status_t
{
    int device_awake;
    int accel_enabled;
    int gyro_enabled;
} icm20948_status_t;

// Helper Functions
extern int read_bytes(uint8_t reg, uint8_t *buf, size_t len);

// Status Check Functions
int icm20948_check_sensor_state(icm20948_status_t *status);

// API Definitions
int icm20948_init(const char *i2c_device, uint8_t addr);
int icm20948_read_accel(vec3f_t *out);
int icm20948_read_gyro(vec3f_t *out);
int icm20948_read_temp(float *out);
int icm20948_read_all(imu_data_t *out);

void icm20948_close(void);

#endif

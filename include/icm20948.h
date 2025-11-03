/*
 * The public interface between the hardware (ICM-20948) and the daemon (or any other client)
 * */

#ifndef ICM20948_H
#define ICM20948_H

#include <stdint.h>

#define ICM20948_ADDR       0x69    // default I2C address
#define ICM20948_I2C_DEV    "/dev/i2c-1"


typedef struct vec3f_t {
    float x, y, z;
} vec3f_t;

typedef struct imu_data_t {
    vec3f_t accel;
    vec3f_t gyro;
    vec3f_t magneto;
    float temp;     //TODO: check for the temp value in the hardware data line
} imu_data_t;


// API Definitions
int icm20948_init(const char *i2c_device, uint8_t addr);
int icm20948_read_accel(vec3f_t *out);
int icm20948_read_gyro(vec3f_t *out);
int icm20948_read_magneto(vec3f_t *out);
int icm20948_read_temp(float *out);
int icm20948_read_all(imu_data_t *out);

void icm20948_close(void);

#endif

/* This file is responsible for talking to AK09916, the external chip on the ICM20948 as a pass-through using the same I2C interface, 
 * as if the Magnetometer was another I2C device on the same bus */

/* Dev Notes:
 * The magnetometer i.e. AK09916 inside of ICM20948 is not directly on the same I2C register map as the accel/gyro sensor
 * This chip is like an external device connected to ICM20948 via an internal I2C master-slave controller
 *
 * Reading Options: 
 * 1. Bypass Mode -> make ICM20948 as pass-through and talk directly to onboard AK09916 by setting address 0x0C, and then.
 * 2. Embedded I2C Mode -> Make ICM20948's internal I2C master fetch data from AK09916, store into shadow registers, and read from those registers
 *
 * Choice: **Bypass Mode**
 *
 * refer to (AK09916 Datasheet (TDK-InvenSense, 2017))
 * */

#ifndef AK09916_H
#define AK09916_H

#include "icm20948.h"
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stddef.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>

// AK09916 default I2C address when exposed via Bypass Mode
#define AK09916_I2C_ADDR 0x0C


int icm20948_enable_bypass_mode(void);
int ak09916_init(const char *i2c_device, uint8_t ak_addr);
int ak09916_read_mag(vec3f_t *out);
int ak09916_close(void);

#endif

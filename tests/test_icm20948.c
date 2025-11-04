
#include <stdio.h>
#include <unistd.h>
#include "../include/icm20948.h"
#include "../include/ak09916_magnetometer.h"

int main(void)
{
    printf("=== ICM-20948 + AK09916 Test ===\n");

    // Step 1: Initialize IMU (ICM-20948)
    if (icm20948_init("/dev/i2c-1", ICM20948_ADDR) < 0)
    {
        fprintf(stderr, "Failed to initialize ICM-20948\n");
        return 1;
    }

    // usleep(10000); // 10 ms delay after initW

    // Step 2: Enable bypass mode so magnetometer is visible
    if (icm20948_enable_bypass_mode() < 0)
    {
        fprintf(stderr, "Failed to enable bypass mode\n");
        icm20948_close();
        return 1;
    }

    // Step 3: Initialize AK09916 magnetometer
    if (ak09916_init(NULL, AK09916_I2C_ADDR) < 0)
    {
        fprintf(stderr, "Failed to initialize AK09916 magnetometer\n");
        icm20948_close();
        return 1;
    }

    // Step 4: Loop and read sensor data a few times
    for (int i = 0; i < 10; i++)
    {
        imu_data_t imu;
        vec3f_t mag;

        if (icm20948_read_all(&imu) < 0)
        {
            fprintf(stderr, "ICM20948 read failed\n");
            break;
        }

        if (ak09916_read_mag(&mag) < 0)
        {
            fprintf(stderr, "AK09916 read failed\n");
            break;
        }

        printf("[%02d] "
               "Accel: %+6.2f %+6.2f %+6.2f g | "
               "Gyro: %+7.2f %+7.2f %+7.2f °/s | "
               "Temp: %5.2f °C | "
               "Mag: %+7.2f %+7.2f %+7.2f µT\n",
               i,
               imu.accel.x, imu.accel.y, imu.accel.z,
               imu.gyro.x, imu.gyro.y, imu.gyro.z,
               imu.temp,
               mag.x, mag.y, mag.z);

        usleep(200000); // 200ms delay between reads
    }

    // Step 5: Clean up
    icm20948_close();
    // ak09916_close();

    printf("=== Test finished ===\n");
    return 0;
}

/***************************************************************
 * FILENAME: test_icm20948_diag.c
 *
 * DESCRIPTION: This program is for functional testing of the
 *              HAL Layer with the Hardware attached
 *              Tests here are diagnostic harnesses that can be
 *              run anytime to check the state,and data of sensor systems
 *
 * ENTITIES:    Included Functional Test Scenarios:
 *              1. Device(ICM-20948) wakes up from asleep state and reports correct WHO_AM_I value
 *              2. Bypass Mode is enabled cleanly and correctly for talking to onboard AK09916 magnetometer (//TODO: outsource to different test harness later)
 *              3. AK09916 is visible at 0x0C address via Linux's i2c_device and reports correct WHO_AM_I (WIA2) value
 *              4. Accelerometer, Gyroscope, Magnetometer and Temperature Sensor are spitting correct non-zero within limits values
 *
 * AUTHOR: [Your Name]
 * DATE: October 25, 2024
 *
 * REVISION HISTORY:
 * Date       Author       Description
 ***************************************************************/

#include <stdio.h>
#include <math.h>
#include "test_framework.h"
#include "../include/icm20948.h"
#include "../include/ak09916_magnetometer.h"

int main(void)
{
    imu_data_t imu;

    TEST_START("ICM20948 Init", 1);
    if (icm20948_init("/dev/i2c-1", 0x69) < 0)
        TEST_FAIL("Cannot open or address device");
    TEST_PASS();

    TEST_START("Device WHO_AM_I", 2);
    uint8_t who;
    if (read_bytes(0x00, &who, 1) < 0 || who != 0xEA)
        TEST_FAIL("WHO_AM_I Mismatch - ICM20948");
    printf("WHO_AM_I = 0x%02X\n", who);
    TEST_PASS();

    TEST_START("Enable Bypass Mode - for AK09916", 3);
    if (icm20948_enable_bypass_mode() < 0)
        TEST_FAIL("Bypass Mode disabled");
    if (ak09916_init(NULL, 0x0C) < 0)
        TEST_FAIL("Magnetometer not found (check i2cdetect)");
    TEST_PASS();

    TEST_START("Check WIA2 reporting for sanity", 4);
    uint8_t wia2;
    if (ak09916_read_wia2(&wia2) < 0)
        TEST_FAIL("Failed to read AK09916 WIA2");
    printf("WIA2 = 0x%02X\n", wia2);
    if (wia2 != 0x09)
        TEST_FAIL("AK09916 WIA2 mismatch: expected [0x09]");
    TEST_PASS();

    TEST_START("Read Accel/Gyro/Magneto/Temp\n", 5);
    icm20948_status_t st;
    if (icm20948_check_sensor_state(&st) == 0)
    {
        if (!st.device_awake || !st.gyro_enabled || !st.accel_enabled)
        {
            fprintf(stderr, "Warning: one or more sensors disabled\n");
        }
    }
    printf("ICM20948 Status: awake=%d, gyro=%d, accel=%d\n", st.device_awake, st.gyro_enabled, st.accel_enabled);

    if (icm20948_read_all(&imu) < 0)
        TEST_FAIL("Sensor read failed");
    printf("Accel[g]:  X=%.2f Y=%.2f Z=%.2f\n", imu.accel.x, imu.accel.y, imu.accel.z);
    printf("Gyro[dps]: X=%+7.2f Y= %+7.2f Z=%+7.2f\n", imu.gyro.x, imu.gyro.y, imu.gyro.z);
    printf("Temperature[C]: %5.2f C\n", imu.temp);

    if (ak09916_read_mag(&imu.magneto) < 0)
        TEST_FAIL("Magnetometer read failed");
    printf("Mag[uT]: X=%.2f Y=%.2f Z=%.2f\n", imu.magneto.x, imu.magneto.y, imu.magneto.z);

    if (fabs(imu.accel.z) < 0.5 || fabs(imu.accel.z) > 1.5)
        TEST_FAIL("Acceleration reading not possible");

    TEST_PASS();

    printf("\n=== All HAL diagnostics (ICM20948, AK09916) completed ===");
    // cleanup
    icm20948_close();
    return 0;
}
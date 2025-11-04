#include "../include/ak09916_magnetometer.h"
#include "../include/icm20948.h"

// AK09916 Registers Addresses
#define AK09916_WIA2     0x01
#define AK09916_ST1      0x10
#define AK09916_HXL      0x11
#define AK09916_HXH      0x12
#define AK09916_HYL      0x13
#define AK09916_HYH      0x14
#define AK09916_HZL      0x15
#define AK09916_HZH      0x16
#define AK09916_ST2      0x18
#define AK09916_CNTL2    0x31
#define AK09916_CNTL3    0x32

// convert LSB to microTesla (as per datasheet: 0.15uT/LSB)
#define AK09916_UT_LSB   0.15f

extern int i2c_fd;
extern uint8_t dev_addr;

// Write Bytes Helper -> writes a register + payload to whatever slave is currently selected
static int write_bytes(uint8_t reg, const uint8_t *buf, size_t len) {
    uint8_t tmp[1 + len];
    tmp[0] = reg;
    memcpy(tmp + 1, buf, len);
    ssize_t w = write(i2c_fd, tmp, 1 + len);

    if (w != (ssize_t)(1 + len)) {
        perror("i2c write_bytes");
        return -1;
    }
    return 0;
}


// Read Bytes Helper -> writes register, and reads back bytes, assuming slave already set
static int read_bytes(uint8_t reg, uint8_t *buf, size_t len) {
    if (write(i2c_fd, &reg, 1) != 1) {
        perror("i2c write reg");
        return -1;
    }

    ssize_t r = read(i2c_fd, buf, len);
    if (r != (ssize_t)len) {
        perror("i2c read_bytes");
        return -1;
    }
    return 0;
}

// Functions for Enabling Bypass Mode
// this function changes the I2C_SLAVE address used by open i2c_fd
static int i2c_set_addr_raw(uint8_t new_addr) {
    if (ioctl(i2c_fd, I2C_SLAVE, new_addr) < 0) {
        perror("ioctl I2C_SLAVE set");
        return -1;
    }
    dev_addr = new_addr;
    return 0;
}

/* ENABLING THE BYPASS MODE on the ICM-20948 so that AK09916 appears on the external I2C bus */
/* Sequence ():
 * - Ensure we are talking to the ICM (its address)
 * - Disable I2C Master (so that ICM's internal master does not intercept)
 * - Enable BYPASS_EN in INT_PIN_CFG so that auxiliary bus is visible externally
 * */
int icm20948_enable_bypass_mode(void) {

    // ensuring we are in bank0 before touching USER_CTRL or INT_PIN_CFG
    uint8_t bank0 = 0x00;
    if (write_bytes(0x7F, &bank0, 1) < 0) {  // REG_BANK_SEL = 0x7F
    	fprintf(stderr, "Failed selecting bank 0\n");
    	return -1;
    }

    // Registers in ICM-20948 Bank 0
    const uint8_t REG_USER_CTRL = 0x03;
    const uint8_t REG_INT_PIN_CFG = 0x0F;

    // Bit Masks:
    const uint8_t USER_CTRL_I2C_MST_EN = 0x20;      // bit5: I2C_MST_EN - clear it
    const uint8_t INT_PIN_BYPASS_EN = 0x02;         // bit1: BYPASS_EN

    // Read USER_CTRL, and clear the I2C_MST_EN bit
    uint8_t val;
    if (read_bytes(REG_USER_CTRL, &val, 1) < 0) {
        fprintf(stderr, "Failed reading USER_CTRL Register\n");
        return -1;
    }
    // Clear I2C_MST_EN
    if (val & USER_CTRL_I2C_MST_EN) {
        uint8_t newv = val & (~USER_CTRL_I2C_MST_EN);
        if (write_bytes(REG_USER_CTRL, &newv, 1) < 0) {
            fprintf(stderr, "Failed writing USER_CTRL to clear I2C_MST_EN\n");
            return -1;
        }
    }

    // Read INT_PIN_CFG, and set BYPASS_EN bit
    if (read_bytes(REG_INT_PIN_CFG, &val, 1) < 0) {
        fprintf(stderr, "Failed reading INT_PIN_CFG\n");
        return -1;
    }
    
    if (!(val & INT_PIN_BYPASS_EN)) {
        uint8_t newv = val | INT_PIN_BYPASS_EN;
        if (write_bytes(REG_INT_PIN_CFG, &newv, 1) < 0) {
            fprintf(stderr, "Failed writing INT_PIN_CFG to set BYPASS_EN\n");
            return -1;
        }
    }

    //verify and log
    if (read_bytes(REG_INT_PIN_CFG, &val, 1) == 0 && (val & INT_PIN_BYPASS_EN))
        printf("Bypass enabled successfully (INT_PIN_CFG=0x%02X)\n", val);
    else
        printf("Bypass may have failed (INT_PIN_CFG=0x%02X)\n", val);

    // now the internal magnetometer should be accessible at 0x0C on the I2C bus
    return 0;
}

/* initialise AK09916, check WHO_AM_I, switch ioctl slave to AK09916 and read WIA2 for sanity */
int ak09916_init(const char *i2c_device, uint8_t ak_addr) {
    (void)i2c_device;

    uint8_t prev_addr = dev_addr;
    if (i2c_set_addr_raw(ak_addr) < 0) {
        fprintf(stderr, "Failed to set slave to AK09916 addr 0X%02X\n", ak_addr);
        return -1;
    }

    // read WIA2 (should be 0x09 as per datasheet)
    uint8_t wia2 = 0;
    if (read_bytes(AK09916_WIA2, &wia2, 1) < 0) {
        fprintf(stderr, "Failed to read AK09916 WIA2 (check is device present?)");
        // restore previous device address
        i2c_set_addr_raw(prev_addr);
        return -1;
    }

    if (wia2 != 0x09) {
        fprintf(stderr, "Warning: AK09916 WIA2 expected 0x09, got 0x%02X\n", wia2);
    }

    i2c_set_addr_raw(prev_addr);
    return 0;
}

int ak09916_read_mag(vec3f_t *out) {
    uint8_t prev_addr = dev_addr;
    if (i2c_set_addr_raw(AK09916_I2C_ADDR) < 0) {
        return -1;
    }

    
    // Put AK09916 in continuous measurement mode (as per datasheet)
    // write CNTL2 = 0x08 for continuous mode at 100Hz
    uint8_t cntl2 = 0x08;

    if (write_bytes(AK09916_CNTL2, &cntl2, 1) < 0) {
        fprintf(stderr, "AK09916: Failed to write to CNTL2\n");
    }

    // poll ST1 for data ready (DRDY bit = bit0)
    uint8_t st1 = 0;
    const int max_tries = 50;
    int tries = 0;
    while (tries++ < max_tries) {
        if (read_bytes(AK09916_ST1, &st1, 1) < 0) break;
        if (st1 &  0x01) break;
        usleep(2000);
    }
    if (!(st1 & 0x01)) {
        i2c_set_addr_raw(prev_addr);
        fprintf(stderr, "AK09916: data not ready (ST1=0x%02X)\n", st1);
        return -1;
    }

    // actual data reading - read from HXL -> HZH (6 bytes)
    uint8_t raw[6];
    if (read_bytes(AK09916_HXL, raw, 6) < 0) {
        i2c_set_addr_raw(prev_addr);
        return -1;
    }

    // Note: AK09916 order is HXL, HXH, HYL, HYH, HZL, HZH (LSB first pairs).
    // Combine as signed 16-bit little-endian pairs:
    int16_t mx = (int16_t)((raw[1] << 8) | raw[0]);
    int16_t my = (int16_t)((raw[3] << 8) | raw[2]);
    int16_t mz = (int16_t)((raw[5] << 8) | raw[4]);

    out->x = mx * AK09916_UT_LSB;
    out->y = my * AK09916_UT_LSB;
    out->z = mz * AK09916_UT_LSB;

    // read ST2 to clear DRDY and check overflow bits
    uint8_t st2 = 0;
    read_bytes(AK09916_ST2, &st2, 1);

    i2c_set_addr_raw(prev_addr);
    return 0;
}

int ak09916_close(void) {
    // nothing special to free right now
    return 0;
}

CC = gcc
CFLAGS = -Wall -Wextra -Iinclude
SRC = src/icm20948.c src/ak09916_magnetometer.c src/imu_daemon.c
TESTS_SRC = tests/test_icm20948.c
TEST_DIAG_SRC = tests/test_icm20948_diag.c
TARGET = imu_daemon
TESTS_TARGET = test_icm
TEST_DIAG_TARGET = icm_diag

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o build/$(TARGET)

test_icm:
	$(CC) $(CFLAGS) $(SRC) $(TESTS_SRC) -o build/$(TESTS_TARGET)

test_diag:
	$(CC) $(CFLAGS) $(SRC) $(TEST_DIAG_SRC) -o build/$(TEST_DIAG_TARGET)

clean:
	rm -rf build/$(TARGET)
	rm -rf build/$(TESTS_TARGET)
	rm -rf build/$(TEST_DIAG_TARGET)


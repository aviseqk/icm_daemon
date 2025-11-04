CC = gcc
CFLAGS = -Wall -Wextra -Iinclude
SRC = src/icm20948.c src/imu_daemon.c
TARGET = imu_daemon

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o build/$(TARGET)

test_icm:
	$(CC) $(CFLAGS) $(SRC) src/ak09916_magnetometer.c tests/test_icm20948.c -o build/test_icm

clean:
	rm -rf build/$(TARGET)
	rm -rf build/*

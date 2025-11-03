CC = gcc
CFLAGS = -Wall -Wextra -Iinclude
SRC = src/icm20948.c src/imu_daemon.c
TARGET = imu_daemon

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o build/$(TARGET)

clean:
	rm -rf build/$(TARGET)

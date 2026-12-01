# main.py - Bad Breath Competition firmware
# Board : any MicroPython board with a Qwiic connector
# Sensor: SparkFun Bad Breath Gas Sensor GM-512B (Qwiic, I2C 0x56)
#
# Needs SparkFun's qwiic_i2c package on the board (one time):
#   mpremote mip install github:sparkfun/qwiic_i2c_py
#
# The board just streams data; all game logic (including the Start button)
# lives in the laptop page bad_breath_dashboard.html. Serial lines, 115200 baud:
#   D,<raw>        sensor reading 0..1023, 10x per second
#   E,<message>    error / status
#
# Wiring: just the Qwiic cable from the sensor to the board.

import time
from gm512b import GM512B

SAMPLE_MS = 100  # 10 Hz stream

sensor = GM512B()

while not sensor.is_connected():
    print("E,sensor not found at 0x56 - check Qwiic cable")
    time.sleep(1)

print("E,ready")

while True:
    t0 = time.ticks_ms()
    try:
        print("D,{:.1f}".format(sensor.read_avg(4)))
    except OSError:
        print("E,i2c read failed")
    time.sleep_ms(max(0, SAMPLE_MS - time.ticks_diff(time.ticks_ms(), t0)))

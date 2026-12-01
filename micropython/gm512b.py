# gm512b.py - minimal driver for the SparkFun Bad Breath Gas Sensor

# The board's sensor output is read by a TI ADC101C021 10-bit I2C ADC at
# default address 0x56. It converts on every read of the conversion register,
# so there is nothing to configure: just read 2 bytes from register 0x00.
# Result format: [alert | 3 reserved | D9..D0 | 2 zero bits]

import qwiic_i2c

ADC_REG_CONVERSION = 0x00
DEFAULT_ADDR = 0x56
VREF = 3.3  # ADC reference = its supply (3.3 V from Qwiic)


class GM512B:
    def __init__(self, addr=DEFAULT_ADDR, i2c_driver=None):
        # No pins needed: qwiic_i2c picks the board's Qwiic port by default
        self._i2c = i2c_driver or qwiic_i2c.get_i2c_driver()
        self.addr = addr

    def is_connected(self):
        return self._i2c.is_device_connected(self.addr)

    def read_raw(self):
        """One 10-bit reading, 0..1023. Higher = more gas (H2S, NH3, alcohol...)."""
        b = self._i2c.read_block(self.addr, ADC_REG_CONVERSION, 2)
        return ((b[0] << 8 | b[1]) >> 2) & 0x3FF

    def read_avg(self, n=4):
        return sum(self.read_raw() for _ in range(n)) / n

    @staticmethod
    def to_volts(raw):
        return raw * VREF / 1023
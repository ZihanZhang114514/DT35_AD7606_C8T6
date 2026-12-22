from serial import *
SERIAL_PORT = "COM3"
DATA_NUM=5  #接收几个项目取平均

# 初始化串口（115200,8N1）
try:
    ser = Serial(
        port=SERIAL_PORT,
        baudrate=115200,
        bytesize=8,
        parity='N',
        stopbits=1,
        timeout=1
    )
except Exception as e:
    print(e)
    print("Serial port not found")

ser.open()

while True:
    ser.reset_input_buffer()

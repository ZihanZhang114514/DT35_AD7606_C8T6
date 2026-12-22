from serial import *
import keyboard
SERIAL_PORT = "COM3"
DATA_NUM=5  #接收几个项目取平均
read_buffer = []
average = 0.0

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

def save_data():
    global average
    d = input("请输入距离(mm): ")
    with open("data.csv","a") as f:
        w_buf = f"{d},{average}\n"
        f.write(w_buf)

# 初始化文件
with open("data.csv","w") as f:
    f.write("距离（mm）,电压（mV）\n")

def data_processing():
    global read_buffer
    global average #平均数全局变量
    av_lv = 0.0 #平均数局部变量，防止污染总体数据
    for b in read_buffer:
        tx_num = float(b)
        print(tx_num)
        av_lv = av_lv + float(tx_num)
    av_lv /= len(read_buffer)
    average = av_lv #传入全局变量
    print("average =",average)
    print("-"*20)

while True:
    if keyboard.is_pressed('s'):
        print("s被按下，保存数据")
        save_data()
    ser.reset_input_buffer()
    for i in range(DATA_NUM):
        read_buffer.append(ser.read_until())
    #print(read_buffer)
    data_processing()
    read_buffer = []
    #print('-'*20)

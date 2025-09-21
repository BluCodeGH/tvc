import argparse
from enum import Enum
import queue
import threading
import time
import serial
import struct
import sys


class MsgType(Enum):
    TELEM = 1
    TELEM_META = 2


class ChannelType(Enum):
    UINT8 = 0
    UINT16 = 1
    UINT32 = 2
    BOOL = 3
    TXT = 4


class ByteStream:
    def __init__(self, data):
        self.data = data
        self.i = 0

    def unpack(self, fmt):
        size = struct.calcsize(fmt)
        if len(self) < size:
            raise ValueError(f"Not enough bytes remaining: {self}")
        res = struct.unpack(fmt, self.data[self.i:self.i+size])
        self.i += size
        if len(res) == 1:
            return res[0]
        return res

    def hex(self):
        return self.data[self.i:].hex()

    def __len__(self):
        return len(self.data) - self.i

    def __repr__(self):
        return str(self.data[self.i:])

def cobs_decode(payload):
    res = bytearray(payload[1:-1])
    counter = 0
    while True:
        counter += payload[counter]
        if counter == len(payload) - 1:
            break
        res[counter - 1] = 0
    return ByteStream(res)


class TelemParser:
    def __init__(self):
        self.channels = {}
        self.types = {}

    def parse(self, packet):
        match MsgType(packet.unpack(">B")):
            case MsgType.TELEM: self.parse_telem(packet)
            case MsgType.TELEM_META: self.parse_meta(packet)

    def parse_telem(self, packet):
        res = {}
        while packet:
            channel = packet.unpack(">B")
            if channel not in self.types:
                print(f"Unknown type for channel {channel}, remaining: {packet.hex()}")
                return
            match self.types[channel]:
                case ChannelType.UINT8: res[channel] = packet.unpack(">B")
                case ChannelType.UINT16: res[channel] = packet.unpack(">H")
                case ChannelType.UINT32: res[channel] = packet.unpack(">I")
                case ChannelType.TXT:
                    len = packet.unpack(">B")
                    res[channel] = packet.unpack(f">{len}s").decode("ascii")
        for c, v in res.items():
            print(f"{self.channels[c]:<15}  {v}")

    def parse_meta(self, packet):
        while packet:
            channel, ctype, name_len = packet.unpack(">BBB")
            name = packet.unpack(f">{name_len}s")
            self.channels[channel] = name.decode("ascii")
            self.types[channel] = ChannelType(ctype)


def input_thread(queue):
    while True:
        queue.put(sys.stdin.read(1))

def main():
    argparser = argparse.ArgumentParser()
    argparser.add_argument('port', type=str,
                           help='the serial port to read from')
    argparser.add_argument('baud', type=int, nargs='?', default=115200,
                           help='the baud rate to use')
    args = argparser.parse_args()
    port = serial.Serial(args.port, args.baud, timeout=0.1)
    parser = TelemParser()

    input = queue.Queue()
    thread = threading.Thread(target=input_thread, args=(input,))
    thread.daemon = True
    thread.start()

    while True:
        buf = port.read(256)
        i = buf.find(0)
        if i < 0:
            continue
        buf = buf[i + 1:]
        break

    while True:
        try:
            buf += port.read(256)
        except serial.SerialException:
            print("Failed to read from port, retrying...")
            port.close()
            time.sleep(1)
            try:
                port = serial.Serial(args.port, args.baud, timeout=0.1)
            except:
                pass
            continue
        while True:
            i = buf.find(0)
            if i < 0:
                break
            packet = buf[:i + 1]
            buf = buf[i + 1:]
            try:
                packet = cobs_decode(packet)
                parser.parse(packet)
            except Exception as e:
                print(e)
                print(f"Warning: Malformed packet {packet}")
                pass
        send = ""
        while not input.empty():
            send += input.get()
        if send:
            port.write(send.encode("ascii"))

if __name__ == "__main__":
    main()

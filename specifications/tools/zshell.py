#!/usr/bin/env python3
"""Send Zephyr shell commands over a CDC-ACM port and print the replies."""
import os, re, sys, termios, time, select, fcntl
port = os.environ.get("PORT") or sorted(__import__("glob").glob("/dev/serial/by-id/usb-Zephyr_Project_*"))[0]
fd = os.open(port, os.O_RDWR | os.O_NOCTTY)
a = termios.tcgetattr(fd); a[0]=a[1]=a[3]=0; a[2] |= termios.CLOCAL | termios.CREAD
a[6][termios.VMIN]=0; a[6][termios.VTIME]=0; termios.tcsetattr(fd, termios.TCSANOW, a)
fcntl.ioctl(fd, termios.TIOCMBIS, (termios.TIOCM_DTR).to_bytes(4, "little"))
def rd(t):
    out=b""; end=time.time()+t
    while time.time()<end:
        r,_,_=select.select([fd],[],[],0.05)
        if r:
            d=os.read(fd,4096); out+=d; end=max(end,time.time()+0.3)
    return re.sub(rb"\x1b\[[0-9;]*[A-Za-z]", b"", out).decode(errors="replace")
rd(0.5); os.write(fd,b"\r"); rd(0.5)
for c in sys.argv[1:]:
    os.write(fd,(c+"\r").encode()); print(rd(float(os.environ.get("T","1.5"))).replace("\r",""))

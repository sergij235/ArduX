# ArduLinux
### What is this?
Its an "operating system" for Arduino and ATmega328P(ATmega328PB) chips.
### Build & Run
To build and load it just run build.sh from a root of project.

If theres an error like:
```OS error: cannot open port /dev/ttyACM0: No such file or directory Error: unable to open port /dev/ttyACM0 for programmer arduino``` 

just replace port /dev/ttyACM0 in build.sh with your own. To find out which port your Arduino is connected to, run the following command:
```ls /dev/ttyUSB* /dev/ttyACM* 2>/dev/null```
### Connecting
Run connect.sh OR picocom -b 9600 *your port*

If connect.sh has error ```cannot open port /dev/ttyACM0: No such file or directory``` replace /dev/ttyACM0 to your port of ATmega368P
## Third-party components

### FatFs
- Author: ChaN
- Website: http://elm-chan.org/fsw/ff/
- License: FatFs License (BSD-style) (src/FatFs/LICENSE.txt)

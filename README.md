# RC remote

A two-stick remote and a receiver for an RC car, made from two ESP32-C3 SuperMini boards. No router, no internet.

## Parts

2 x ESP32-C3 SuperMini, 2 x joystick module, 1 x 18650 cell, 1 x TP4056 charging board, 1 x switch.
In the car: a servo for the steering, an ESC with a 5V output (BEC), a motor and its battery.

## Connection diagram

![Connection diagram of the remote and the car](wiring.png)

A dot means the wires are joined. Without a dot they only cross.

## Wiring: remote

| From | To |
|---|---|
| Both joysticks, +5V pin | board **3.3** (never 5V) |
| Both joysticks, GND | board G |
| Left joystick VRx | 0 |
| Left joystick VRy | 1 |
| Right joystick VRx | 3 |
| Right joystick VRy | 4 |
| Cell + and - | TP4056 B+ and B- |
| TP4056 OUT+ | switch, then board 5V |
| TP4056 OUT- | board G |

## Wiring: car

| From | To |
|---|---|
| Steering servo, signal | 3 |
| ESC, signal | 1 |
| ESC, red (5V) | board 5V and servo red |
| ESC, black | board G and servo brown |
| Car battery | ESC |
| Motor | ESC (never the board) |

Pins 0 and 4 are free: a servo there follows the other direction of the left and the right stick.

## Setup

1. Arduino IDE: File > Preferences > Additional boards manager URLs:
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
2. Boards Manager: install **esp32** by Espressif Systems, version 4.0.0 or newer.
3. Tools > Board: **ESP32C3 Dev Module**. Tools > USB CDC On Boot: **Enabled**.
4. Before a USB cable goes into a board: remote switch OFF, car battery unplugged.
5. Upload `car.ino` to the car board. Open the Serial Monitor (115200) and copy the address it prints.
6. Paste it into `carAddress` in `remote.ino`. Upload that to the remote board.
7. Lift the car so that its wheels turn freely. Switch the remote on without touching the sticks, then connect the car battery.
   Blue lamp on the remote's board: ready. Blue lamp on the car's board: connected.

Left stick, left and right: steering. Right stick, up and down: speed. Something moves the wrong way: change its `FLIP_` line in `remote.ino` to `true`.
Motor does not start: calibrate the ESC as its manual says.

## Safety and range

- No signal for half a second: the motor goes off. The car rolls to a stop.
- Range is up to about 60 metres in the open. Test it on foot first. Walls make it shorter.
- Not for planes: without a signal a plane falls.

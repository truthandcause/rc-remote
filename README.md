# RC remote

A two-stick remote and a receiver for an RC car, made from two ESP32-C3 SuperMini boards. No router, no internet.

## Parts

**Remote:** 1 x ESP32-C3 SuperMini, 2 x joystick module (KY-023), 1 x 18650 cell, 1 x switch, 1 x TP4056 charging board **with protection** (it has six pads: OUT+, OUT-, B+, B- and two for the input).

**Car:** 1 x ESP32-C3 SuperMini, a steering servo, a brushed motor and its battery, and the right ESC:

- **Made for RC cars, with forward and reverse.** An ESC for planes or drones is wrong and dangerous here: the motor can start by itself.
- **Its red wire gives 5V.** Up to 6V works. Over 6V destroys the board: read the label or measure it before you connect it.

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

- Go by the names printed on your parts, not by their order.
- Both joysticks have their pins to the middle of the box, as in the video and the diagram.
- Check + and - of the cell twice. The wrong way round destroys the charging board.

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

## Two safety rules

1. **Before a USB cable goes into a board: remote switch OFF, car battery unplugged.** With the switch on, USB would push 5V straight into the cell.
2. **Charge the remote only through the TP4056 board's own socket, with the switch OFF.**

## Setup

1. Arduino IDE: File > Preferences > Additional boards manager URLs:
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
2. Boards Manager: install **esp32** by Espressif Systems, version **3.3.13**. Version 4.0.0 fails on some Windows PCs, for example when the user name has a space in it. Version 2 is too old.
3. Tools > Board: **ESP32C3 Dev Module**. Tools > USB CDC On Boot: **Enabled**.
4. Upload `car/car.ino` to the car board. Open the Serial Monitor (115200) and copy the address it prints.
5. Paste it into `carAddress` in `remote/remote.ino`. Upload that to the remote board.
6. Lift the car so that its wheels turn freely. Switch the remote on without touching the sticks, then connect the car battery. Wait 5 seconds.
   Blue lamp on the remote's board: it is running. Blue lamp on the car's board: connected.

Left stick, left and right: steering. Right stick, up and down: speed.

## If something does not work

| What you see | What to do |
|---|---|
| Upload fails | Hold BOOT, press and release RST, release BOOT, upload again |
| No address in the Serial Monitor | Remote off, press RST on the car board |
| Remote lamp on, car lamp off | `carAddress` is wrong or still zeros |
| Remote lamp stays off | A stick is touched or not wired: the Serial Monitor names the pin |
| Remote does nothing with a new cell | Plug the charger in once: it wakes the protection |
| Something moves the wrong way | Change its `FLIP_` line in `remote.ino` from true to false, or from false to true |
| Motor does not start | Let go of the speed stick once. Still nothing: calibrate the ESC as its manual says |
| No reverse | Many car ESCs brake first: pull back, let go, pull back again |
| Car resets when it steers | The servo takes too much power: add a 470 uF capacitor (16V) between board 5V and G |
| Car creeps, or the remote resets | The cell is low: charge it, then switch the remote off and on |

LiPo battery in the car: set the ESC to LiPo as its manual says, or it empties the battery too far.

## Safety and range

- No signal for half a second: the motor goes off. The car rolls to a stop. When the signal is back, let go of the speed stick once and drive on.
- Range is up to about 60 metres in the open. Test it on foot first. Walls make it shorter.
- Not for planes: without a signal a plane falls.

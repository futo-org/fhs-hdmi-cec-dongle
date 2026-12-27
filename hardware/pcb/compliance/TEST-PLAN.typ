#import "board.typ": document-style, firmware, product, rev
#import "setup-diagram.typ": setup-diagram

#show: document-style.with("EMC Test Plan")

= #product EMC Test Plan

This plan tells the test laboratory what the device is, how to operate it during each test, and how
to decide if it passes. The _EMC Test Guide_ gives the operator steps.

== Device under test

#table(
  columns: (38mm, 1fr),
  [*Product*], [#product, a USB to HDMI-CEC adapter],
  [*Manufacturer*], [FUTO],
  [*Hardware*], [FHS-CEC #rev],
  [*Firmware*], [#firmware, release build. The test page shows the version.],
  [*Use*], [Consumer, home],
  [*Markets*], [United States, Canada, European Union],
  [*Power*], [5 V DC from USB-C. The device requests 100 mA maximum. It has no battery and no AC adapter.],
  [*Highest clock*], [48 MHz, from an RC oscillator in the microcontroller. There is no crystal.],
  [*Radios*], [None],
  [*Retail box*], [The dongle and one USB cable],
)

== Operation

The dongle lets a computer without HDMI-CEC hardware control a TV. It plugs into the HDMI output of the
computer. The HDMI cable to the TV plugs into the other end. A USB cable connects the dongle to the
computer for power and data.

- *HDMI video.* Copper traces connect the plug to the receptacle. The dongle does not receive, amplify
  or generate video.
- *HDMI-CEC.* The dongle sends and receives messages on the CEC line. This is a one-wire bus with a
  bit period of 2.4 ms.
- *DDC.* The dongle reads the display identification data (EDID) from the TV over I#super[2]C, at
  approximately 5 kHz.
- *USB.* USB 2.0 full speed, 12 Mbit/s.
- *HDMI +5 V.* This line goes from the plug to the receptacle. It does not supply the dongle.

The power supply on the board is a linear 3.3 V regulator. There is no switching converter. The
_Block Diagram_ and the _Schematic_ show the circuit.

== Ports

#table(
  columns: (auto, auto, 1fr),
  table.header([*Port*], [*Connects to*], [*Cable in the test*]),
  [HDMI plug (J1)], [Laptop HDMI output], [None. The dongle plugs directly into the laptop.],
  [HDMI receptacle (J2)], [TV HDMI input], [Standard HDMI cable, supplied with the samples. Not in the retail box.],
  [USB-C (J3)], [Laptop USB port], [USB cable from the retail box],
)

== Test setup

#figure(setup-diagram, caption: [Test setup. All three ports of the dongle are in use.])

#table(
  columns: (auto, 1fr),
  table.header([*Equipment*], [*Function*]),
  [2 dongles], [Device under test. Test one dongle. Keep the other as a spare.],
  [Laptop, AC adapter], [Ubuntu 26.04 with Google Chrome. Supplies the video, the USB power and the test page.],
  [TV], [HDMI-CEC display, 1920 × 1080 at 60 Hz],
  [USB cable, HDMI cable], [As shown in the port table],
)

The laptop and the TV are support equipment. Record their model and serial numbers, and the length of
each cable, in the test report.

== Operating mode

Use one operating mode for all tests: *Run continuously* on the test page, with video on the TV. This
mode uses all functions of the dongle at the same time. The page repeats this cycle without a pause:

+ Read the firmware information and the status counters over USB.
+ Send three CEC messages to the TV: a poll, a request for its address and a request for its CEC version.
+ Read the EDID from the TV over DDC.

The page counts the cycles that pass. It also records the start time, the end time and the cause of each
failure. After a failure, it connects to the dongle again automatically.

A CEC message passes when the dongle sends it correctly, also if the TV does not acknowledge it. The
page shows `OK` for an acknowledged message and `NACK` for one that is not acknowledged. The EDID read
passes only if the TV answers with correct data.

== Emission tests

#table(
  columns: (1fr, auto, 1.2fr),
  table.header([*Test*], [*Limit*], [*Standard*]),
  [Radiated emissions], [Class B], [FCC 47 CFR 15.109, ICES-003, EN 55032],
  [Conducted emissions, at the AC input of the laptop adapter], [Class B], [FCC 47 CFR 15.107, ICES-003, EN 55032],
)

The page must show *Running* during each scan. If it does not, do the scan again.

If a scan is above the limit, do it again with the dongle removed and the laptop connected directly to
the TV. This shows if the emission comes from the support equipment.

#pagebreak()

== Immunity tests

The laboratory selects the tests and the levels from EN 55035. This table gives the performance criterion
for each type of disturbance.

#table(
  columns: (1fr, auto, auto),
  table.header([*Disturbance*], [*Basic standard*], [*Criterion*]),
  [Electrostatic discharge], [EN 61000-4-2], [B],
  [Radiated RF field], [EN 61000-4-3], [A],
  [Electrical fast transients], [EN 61000-4-4], [B],
  [Surge], [EN 61000-4-5], [B],
  [Conducted RF], [EN 61000-4-6], [A],
  [Voltage dips and interruptions], [EN 61000-4-11], [As given in EN 55035],
)

If EN 55035 gives a more strict criterion for a test, use the criterion in the standard.

#table(
  columns: (auto, 1fr, 1fr),
  table.header([*Criterion*], [*During the disturbance*], [*After the disturbance*]),
  [*A*], [The page shows *Running*. The failure count does not increase. The TV shows the picture without interruption.], [The same],
  [*B*], [Failures and picture loss are permitted.], [In 60 seconds, the page shows *Running* and the picture is correct, without operator action.],
  [*C*], [Failures and picture loss are permitted.], [The dongle operates correctly after the operator does the recovery steps in the _EMC Test Guide_.],
)

The 60 seconds include a full restart of the dongle. If its firmware stops, a watchdog and the bootloader
start it again in approximately 45 seconds.

The dongle fails if it does not operate after the recovery steps, or if the firmware version on the page
changes.

If a failure occurs, find which equipment caused it before you record a result. The TV or the laptop can
also cause a failure on the page.

== Records

For each test, record:

- The serial number that the page shows below _Connect to the dongle_
- The firmware version
- The start time, the run time, the passed cycles and the failures
- A photo or a screenshot of the page at the end of the test

== Points for the laboratory to confirm

+ *Upper frequency limit.* The highest clock in the dongle is 48 MHz, which gives an upper limit of 1 GHz.
  The laptop also sends HDMI video through the dongle. At 1920 × 1080 and 60 Hz, the HDMI clock is
  148.5 MHz and each data pair carries 1.485 Gbit/s. Tell us if these signals increase the upper limit.
+ *Video mode.* The TV supports 1920 × 1080 at 60 Hz. Tell us if you need a higher resolution.
+ *Picture.* The TV shows the same picture as the laptop, which is the test page. Tell us if you need a
  different picture, such as color bars with a moving element.
+ *Immunity tests.* Tell us which tests in EN 55035 apply to the ports of the dongle.

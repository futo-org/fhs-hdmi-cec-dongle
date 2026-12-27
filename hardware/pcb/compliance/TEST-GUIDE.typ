#import "board.typ": document-style, firmware, product
#import "setup-diagram.typ": setup-diagram

#show: document-style.with("EMC Test Guide")

= #product EMC Test Guide

These are the steps to connect and operate the dongle. The _EMC Test Plan_ gives the tests and the pass
criteria.

== Connect the equipment

#setup-diagram

+ Connect the TV to AC power. Set it to on.
+ Plug the dongle directly into the HDMI port of the laptop.
+ Connect the HDMI cable from the other end of the dongle to an HDMI input of the TV.
+ Connect the USB cable from the dongle to the laptop.
+ Connect the AC adapter to the laptop. Set the laptop to on.

== Prepare the TV

+ Select the HDMI input that you connected.
+ In the TV settings, set HDMI-CEC to on. Some TVs call it "Control other devices".
+ Set all automatic power-off and power-saving timers to off.

== Prepare the laptop

+ Set airplane mode to on. The test page operates without a network connection.
+ Push *Super + P* and select *Mirror*. The TV shows the same picture as the laptop.
+ Make sure that the display mode is 1920 × 1080 at 60 Hz. It is in *Settings > Displays*.
+ Chrome opens the test page automatically. If it does not, open Chrome and go to
  `https://cec.futohome.com/emc`.

#pagebreak()

== Start the test

+ Click *Run once*. If Chrome asks for a device, select *#product* and click *Connect*.
+ Make sure that the page shows *All tests passed* and firmware #firmware.
+ Click *Run continuously*.
+ Make sure that the page shows *Running* and that *Passed cycles* increases.

The dongle now operates in the test mode. Keep the page open and visible for the full test.

#figure(
  image("images/test-page.png", width: 82%),
  caption: [Example of the page after one failure and an automatic recovery. Your values are different.],
)

#table(
  columns: (auto, 1fr),
  table.header([*The page shows*], [*Meaning*]),
  [*Running*, green], [The dongle operates correctly.],
  [*Not responding*, red], [The last cycle failed. The page tries to connect again each second.],
  [*Failures*], [The number of failures since the start. The list below it gives the times and the cause.],
  [*Stopped*], [The operator stopped the test. The values stay on the page until the next start.],
)

#pagebreak()

== Stop the test

+ Record the values on the page.
+ Click *Stop*.

CAUTION: If you load the page again, you lose the values. Record them first.

== Recover from a failure

Wait 60 seconds first. The dongle can restart automatically. If the page continues to show *Not
responding*, do these steps in sequence. Stop when the page shows *Running*. Record the step that
corrected the problem.

+ Make sure that the TV is on and shows the picture.
+ Disconnect the USB cable from the laptop. Wait 5 seconds. Connect it again.
+ Record the values. Load the page again and click *Run continuously*.
+ Set the TV to off and on again.
+ Start the laptop again. Do the steps in _Start the test_.
+ Load the page again. Connect the other dongle. Do the steps in _Start the test_. If it operates correctly, the first dongle is defective.

== Causes of failures

#table(
  columns: (1fr, 1.3fr),
  table.header([*Message*], [*Probable cause*]),
  [`dongle not found on USB`], [The USB cable is disconnected, or the dongle has no power.],
  [`The device was disconnected.`], [The USB connection stopped, or the dongle restarted.],
  [`no CEC interface on this device`], [The dongle restarted and is in its bootloader. Wait 60 seconds.],
  [`timed out`], [The dongle has power but does not answer.],
  [`EDID block 0: request GET_EDID stall`], [The TV did not answer. Make sure that it is on and that the HDMI cable is connected.],
  [`LOW DRIVE`, `ARB LOST` or `ERROR`], [There was a disturbance on the CEC line.],
)

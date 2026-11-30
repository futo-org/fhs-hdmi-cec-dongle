#import "@preview/fletcher:0.5.8" as fletcher: diagram, node, edge

#let schematic = read("../hdmi-cec.kicad_sch")
#let title-field(name) = schematic.match(regex("\(" + name + " \"([^\"]*)\"\)")).captures.first()
#let title = title-field("title")
#let rev = title-field("rev")

#set document(title: title + " " + rev + " Block Diagram")
#set page(paper: "a4", flipped: true, margin: 14mm, numbering: "1 / 1")
#set text(font: "Libertinus Serif", size: 10pt)

#let internal = rgb("#eef3fb")
#let external = luma(245)
#let rail = rgb("#b03a2e")
#let part(ref, name, detail) = [*#ref* #name \ #text(size: 8pt, detail)]
#let onboard(pos, body, name) = node(pos, body, name: name, fill: internal)
#let outside(pos, body, name) = node(pos, body, name: name, fill: external, stroke: (dash: "dashed"))

= #title #rev Block Diagram

#align(center, diagram(
  spacing: (16mm, 9mm),
  node-stroke: 0.6pt,
  node-inset: 6pt,
  node-corner-radius: 2pt,
  edge-stroke: 0.7pt,
  label-size: 8pt,

  outside((0, 1), [Host PC \ #text(size: 8pt)[USB 2.0 FS]], <host>),
  onboard((1, 1), part("J3", "USB-C", [receptacle, \ CC 5k1 to GND]), <usb>),
  onboard((2, 1), part("U3", "USBLC6-2SC6", "USB ESD protection"), <esd>),
  onboard((2, 2.4), part("U2", "ME6211C33", "3.3 V LDO"), <ldo>),
  onboard((2, -0.4), part("JP1", "DFU jumper", "BOOT0 to 3.3 V"), <dfu>),
  node((3, 1), part("U1", "STM32F072CBU6", [Cortex-M0, 48 MHz \ HSI48 internal RC, \ no crystal]), name: <mcu>, fill: internal, height: 28mm),
  onboard((3, -0.4), [SWD / UART \ #text(size: 8pt)[test points]], <tp>),
  onboard((3, 2.4), part("D3", "Blue LED", "status"), <led>),

  onboard((4, 0), part("Q1", "BSS138W", "CEC level shift"), <cec>),
  onboard((4, 1), part("U4", "PCA9306", "DDC level shift"), <ddc>),
  onboard((4, 2), part("U5", "SN74LVC1G17", "HPD Schmitt buffer"), <hpd>),

  node(
    enclose: ((5, -0.4), (5, 2.4)),
    align(center + horizon, rotate(-90deg, reflow: true)[
      HDMI pass-through \ #text(size: 8pt)[TMDS ×4 pairs, +5 V, HPD, DDC, CEC, Utility]
    ]),
    name: <bus>,
    fill: internal,
    width: 14mm,
  ),
  onboard((6, 0), part("J1", "HDMI-A plug", "to source device"), <j1>),
  onboard((6, 2), part("J2", "HDMI-A receptacle", "to display cable"), <j2>),
  outside((6, -1), [HDMI source], <source>),
  outside((6, 3), [Display], <display>),

  edge(<host>, <usb>, "<|-|>"),
  edge(<usb>, <esd>, "<|-|>", [D+ / D−]),
  edge(<esd>, <mcu>, "<|-|>", [D+ / D−]),
  edge(<usb>, "d", <ldo>, "-|>", [VBUS 5 V], label-side: right, stroke: rail),
  edge(<ldo>, <mcu>, "-|>", [3.3 V], label-side: right, stroke: rail),
  edge(<dfu>, <mcu>, "-|>", [BOOT0]),
  edge(<tp>, <mcu>, "<|-|>"),
  edge(<mcu>, <led>, "-|>", [PB13]),

  edge(<mcu>, <cec>, "<|-|>", [CEC, PB8]),
  edge(<mcu>, <ddc>, "<|-|>", [I2C1, PB6/PB7]),
  edge(<hpd>, <mcu>, "-|>", [HPD, PA0]),

  edge(<cec>, <bus>, "<|-|>", [CEC]),
  edge(<ddc>, <bus>, "<|-|>", [DDC]),
  edge(<bus>, <hpd>, "-|>", [HPD]),

  edge(<j1>, <bus>, "<|-|>"),
  edge(<bus>, <j2>, "<|-|>"),
  edge(<source>, <j1>, "<|-|>"),
  edge(<j2>, <display>, "<|-|>"),
))

#v(4mm)

#table(
  columns: (auto, 1fr),
  inset: 5pt,
  stroke: 0.5pt + luma(180),
  [*Power*], [USB VBUS 5 V from J3. U2 regulates 3.3 V for U1, U4, U5 and the Q1 gate. VBUS also sets U4's 5 V side reference and enable. HDMI +5 V passes J1 to J2 and powers nothing on the board.],
  [*Clocks*], [HSI48 internal RC, 48 MHz: system clock and USB, trimmed by USB SOF (CRS). HSI internal RC, 8 MHz: CEC peripheral. No crystal or external oscillator.],
  [*HDMI*], [TMDS, +5 V, HPD, DDC, CEC and Utility run straight from J1 to J2. The board taps CEC, DDC and HPD; it does not drive TMDS.],
  [*Revision*], [Schematic #rev],
)

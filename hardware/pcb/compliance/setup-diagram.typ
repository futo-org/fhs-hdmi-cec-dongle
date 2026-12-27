#import "@preview/fletcher:0.5.8": diagram, edge, node
#import "board.typ": external, internal

#let equipment(pos, name, detail, label) = node(
  pos,
  [*#name* \ #text(size: 8.5pt, detail)],
  name: label,
  fill: external,
  width: 38mm,
)

#let setup-diagram = align(center, diagram(
  spacing: (26mm, 12mm),
  node-stroke: 0.6pt,
  node-inset: 7pt,
  node-corner-radius: 2pt,
  edge-stroke: 0.8pt,
  label-size: 8.5pt,

  equipment((0, 0), "Laptop", [HDMI source, USB host, \ test page], <laptop>),
  node(
    (1, 0),
    [*Dongle* \ #text(size: 8.5pt)[device under test]],
    name: <dongle>,
    fill: internal,
    stroke: 1.2pt,
    width: 34mm,
  ),
  equipment((2, 0), "TV", [HDMI-CEC display], <tv>),
  node((0, 1), [AC adapter], name: <adapter>, fill: external),
  node((2, 1), [AC mains], name: <mains>, stroke: (dash: "dashed")),

  edge(<laptop>, <dongle>, "-|>", [HDMI, direct plug]),
  edge(<dongle>, <tv>, "-|>", [HDMI cable]),
  edge(<laptop>, <dongle>, "<|-|>", [USB cable], bend: -50deg, label-side: right),
  edge(<adapter>, <laptop>, "-|>"),
  edge(<mains>, <tv>, "-|>"),
  edge(<mains>, <adapter>, "-|>"),
))

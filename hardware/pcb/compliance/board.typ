#let schematic = read("../hdmi-cec.kicad_sch")
#let title-field(name) = schematic.match(regex("\(" + name + " \"([^\"]*)\"\)")).captures.first()
#let title = title-field("title")
#let rev = title-field("rev")

#let product = "FHS CEC Adapter"
#let firmware = json("../../../.release-please-manifest.json").firmware

#let internal = rgb("#eef3fb")
#let external = luma(245)

#let document-style(name, body) = {
  set document(title: product + " " + name)
  set page(paper: "a4", margin: 18mm, numbering: "1 / 1")
  set text(font: "Libertinus Serif", size: 10.5pt)
  set table(inset: 6pt, stroke: 0.5pt + luma(180))
  show table: set block(breakable: false)
  show raw: set text(font: "DejaVu Sans Mono", size: 9pt)
  show heading.where(level: 2): set block(above: 1.4em, below: 0.8em)
  show link: underline
  body
}

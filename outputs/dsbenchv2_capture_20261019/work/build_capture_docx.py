"""Build a faithful Chinese transcript and screenshot archive from JSON.

This prepares content only. The caller must run the artifact-start marker once
before first execution, then render and inspect the DOCX before delivery.
"""
import argparse
import json
from pathlib import Path
from docx import Document
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.shared import Mm, Pt, RGBColor
from PIL import Image


def set_font(style, size, bold=False):
    style.font.name = "Microsoft YaHei"
    style.font.size = Pt(size)
    style.font.bold = bold
    style.font.color.rgb = RGBColor(0, 0, 0)
    rf = style.element.get_or_add_rPr().get_or_add_rFonts()
    for name in ("ascii", "hAnsi", "eastAsia", "cs"):
        rf.set(qn("w:" + name), "Microsoft YaHei")
    style.paragraph_format.line_spacing = 1.25


def format_document(doc):
    section = doc.sections[0]
    section.page_width, section.page_height = Mm(210), Mm(297)
    section.top_margin = section.bottom_margin = Mm(20)
    section.left_margin = section.right_margin = Mm(22)
    for name, size, bold in (
        ("Normal", 10.5, False), ("Title", 23, True),
        ("Subtitle", 11, False), ("Heading 1", 15, True),
        ("Heading 2", 12, True), ("Heading 3", 11, True),
        ("Caption", 9, False), ("List Bullet", 10.5, False),
        ("List Number", 10.5, False),
    ):
        set_font(doc.styles[name], size, bold)
    doc.styles["Normal"].paragraph_format.space_after = Pt(6)
    doc.styles["Title"].paragraph_format.space_after = Pt(14)
    doc.styles["Title"].paragraph_format.keep_with_next = True
    for name in ("Heading 1", "Heading 2", "Heading 3"):
        doc.styles[name].paragraph_format.space_before = Pt(14)
        doc.styles[name].paragraph_format.space_after = Pt(6)
        doc.styles[name].paragraph_format.keep_with_next = True
    doc.styles["Caption"].paragraph_format.space_after = Pt(9)
    doc.styles["Caption"].paragraph_format.keep_with_next = False
    # Remove inherited ornamental title borders and theme colors.
    for name in ("Title", "Subtitle", "Heading 1", "Heading 2", "Heading 3"):
        style = doc.styles[name]
        for el in style.element.xpath("./w:pPr/w:pBdr"):
            el.getparent().remove(el)
        for el in style.element.xpath("./w:rPr/w:color"):
            for attribute in ("themeColor", "themeTint", "themeShade"):
                el.attrib.pop(qn("w:" + attribute), None)


def add_page_number(doc):
    p = doc.sections[0].footer.paragraphs[0]
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    run = p.add_run()
    run.font.size = Pt(9)
    fld = OxmlElement("w:fldSimple")
    fld.set(qn("w:instr"), "PAGE")
    run._r.addnext(fld)


def image_path(block, base):
    path = Path(block["path"])
    return path if path.is_absolute() else base / path


def add_image(doc, block, base):
    path = image_path(block, base)
    with Image.open(path) as im:
        width_px, height_px = im.size
    max_width = block.get("width_mm", 166)
    max_height = block.get("height_mm", 225)
    scale = min(max_width / width_px, max_height / height_px)
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p.paragraph_format.space_after = Pt(4)
    p.paragraph_format.keep_with_next = bool(block.get("caption"))
    shape = p.add_run().add_picture(str(path), width=Mm(width_px * scale))
    shape._inline.docPr.set("descr", block.get("alt", block.get("caption", path.name)))
    if block.get("caption"):
        p = doc.add_paragraph(block["caption"], style="Caption")
        p.alignment = WD_ALIGN_PARAGRAPH.CENTER


def add_table(doc, block):
    headers = block["headers"]
    table = doc.add_table(rows=1, cols=len(headers))
    table.autofit = False
    widths = block.get("widths_mm", [166 / len(headers)] * len(headers))
    for i, text in enumerate(headers):
        table.rows[0].cells[i].text = str(text)
    for row in block["rows"]:
        for i, text in enumerate(row):
            table.add_row().cells[i].text = str(text) if i == 0 else ""
        # Fill one row per source record.
        while len(table.rows) > 1 + block["rows"].index(row) + 1:
            table._tbl.remove(table.rows[-1]._tr)
        for i, text in enumerate(row):
            table.rows[-1].cells[i].text = str(text)
    for ri, row in enumerate(table.rows):
        for ci, cell in enumerate(row.cells):
            cell.width = Mm(widths[ci])
            tcpr = cell._tc.get_or_add_tcPr()
            borders = OxmlElement("w:tcBorders")
            for edge in ("top", "left", "bottom", "right"):
                e = OxmlElement("w:" + edge)
                for k, v in (("val", "single"), ("sz", "4"), ("color", "D9D9D9")):
                    e.set(qn("w:" + k), v)
                borders.append(e)
            tcpr.append(borders)
            margins = OxmlElement("w:tcMar")
            for edge in ("top", "left", "bottom", "right"):
                e = OxmlElement("w:" + edge)
                e.set(qn("w:w"), "100")
                e.set(qn("w:type"), "dxa")
                margins.append(e)
            tcpr.append(margins)
            for p in cell.paragraphs:
                p.paragraph_format.space_after = Pt(4)
                p.paragraph_format.space_before = Pt(4)
                if ri == 0:
                    for run in p.runs:
                        run.bold = True
            if ri == 0:
                shade = OxmlElement("w:shd")
                shade.set(qn("w:fill"), "E8EEF4")
                tcpr.append(shade)
    repeat = OxmlElement("w:tblHeader")
    table.rows[0]._tr.get_or_add_trPr().append(repeat)
    doc.add_paragraph()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("manifest", type=Path)
    ap.add_argument("output", type=Path)
    args = ap.parse_args()
    content = json.loads(args.manifest.read_text(encoding="utf-8-sig"))
    base = args.manifest.resolve().parent
    for block in content["blocks"]:
        if block["type"] == "image":
            path = image_path(block, base)
            if not path.is_file():
                raise FileNotFoundError(path)
    doc = Document()
    format_document(doc)
    doc.core_properties.title = content["title"]
    doc.core_properties.subject = content.get("subject", "")
    doc.core_properties.author = ""
    doc.add_paragraph(content["title"], style="Title")
    if content.get("subtitle"):
        doc.add_paragraph(content["subtitle"], style="Subtitle")
    if content.get("page_numbers", True):
        add_page_number(doc)
    for block in content["blocks"]:
        kind = block["type"]
        if kind == "heading":
            doc.add_heading(block["text"], level=block.get("level", 1))
        elif kind in ("paragraph", "bullet", "numbered", "code"):
            style = {"paragraph": "Normal", "bullet": "List Bullet", "numbered": "List Number", "code": "Normal"}[kind]
            p = doc.add_paragraph(block["text"], style=style)
            if kind == "code":
                for r in p.runs:
                    r.font.name = "Consolas"
                    r.font.size = Pt(9)
                p.paragraph_format.left_indent = Mm(4)
        elif kind == "image":
            add_image(doc, block, base)
        elif kind == "table":
            add_table(doc, block)
        elif kind == "page_break":
            doc.add_page_break()
        else:
            raise ValueError("Unsupported block type: " + kind)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    doc.save(args.output)
    check = Document(args.output)
    print(json.dumps({"output": str(args.output.resolve()), "paragraphs": len(check.paragraphs), "tables": len(check.tables), "images": len(check.inline_shapes), "bytes": args.output.stat().st_size}, ensure_ascii=False))


if __name__ == "__main__":
    main()

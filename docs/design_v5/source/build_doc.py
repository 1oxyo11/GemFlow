# -*- coding: utf-8 -*-
import os
from docx import Document
from docx.shared import Pt, Cm, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH, WD_LINE_SPACING
from docx.enum.table import WD_TABLE_ALIGNMENT
from docx.enum.section import WD_SECTION
from docx.oxml.ns import qn
from docx.oxml import OxmlElement
from docx.enum.text import WD_BREAK

WS = os.path.dirname(os.path.abspath(__file__))  # 模块只提供样式 helper；路径由 render_doc_v5.py 覆盖
FIGS = os.path.join(WS, "diagrams")
OUT = os.path.join(WS, "unused.docx")

INK = RGBColor(0x1f, 0x29, 0x37)
MUT = RGBColor(0x5b, 0x66, 0x75)
ACC = RGBColor(0x1d, 0x4e, 0xd8)
GRAY = RGBColor(0x6b, 0x72, 0x80)

doc = Document()
sec = doc.sections[0]
sec.page_width = Cm(21.0)
sec.page_height = Cm(29.7)
sec.left_margin = Cm(2.6)
sec.right_margin = Cm(2.6)
sec.top_margin = Cm(2.4)
sec.bottom_margin = Cm(2.2)

def set_font(run, name="宋体", size=10.5, bold=False, color=INK, ascii_font=None):
    run.font.name = ascii_font or name
    run.font.size = Pt(size)
    run.font.bold = bold
    run.font.color.rgb = color
    rPr = run._element.get_or_add_rPr()
    rFonts = rPr.find(qn("w:rFonts"))
    if rFonts is None:
        rFonts = OxmlElement("w:rFonts")
        rPr.append(rFonts)
    rFonts.set(qn("w:ascii"), ascii_font or name)
    rFonts.set(qn("w:hAnsi"), ascii_font or name)
    rFonts.set(qn("w:eastAsia"), name)

# ---- 基础样式 ----
normal = doc.styles["Normal"]
normal.font.name = "宋体"
normal.font.size = Pt(10.5)
normal.font.color.rgb = INK
normal.element.rPr.rFonts.set(qn("w:eastAsia"), "宋体")
pf = normal.paragraph_format
pf.line_spacing = 1.6
pf.space_before = Pt(0)
pf.space_after = Pt(6)

def body(text, indent=True, size=10.5, space_after=7):
    p = doc.add_paragraph()
    p.paragraph_format.line_spacing = 1.6
    p.paragraph_format.space_after = Pt(space_after)
    if indent:
        p.paragraph_format.first_line_indent = Pt(size * 2)
    r = p.add_run(text)
    set_font(r, size=size)
    return p

def bullet(text, size=10.5, level=0):
    p = doc.add_paragraph()
    p.paragraph_format.left_indent = Cm(0.75 + level * 0.7)
    p.paragraph_format.first_line_indent = Cm(-0.4)
    p.paragraph_format.space_after = Pt(3)
    p.paragraph_format.line_spacing = 1.5
    r = p.add_run("· ")
    set_font(r, size=size, color=MUT)
    r2 = p.add_run(text)
    set_font(r2, size=size)
    return p

def h1(text, num=None):
    p = doc.add_paragraph()
    p.paragraph_format.space_before = Pt(20)
    p.paragraph_format.space_after = Pt(10)
    p.paragraph_format.keep_with_next = True
    if num:
        r0 = p.add_run(num + "  ")
        set_font(r0, name="微软雅黑", size=16, bold=True, color=ACC)
    r = p.add_run(text)
    set_font(r, name="微软雅黑", size=16, bold=True, color=INK)
    # 下划细线
    pPr = p._element.get_or_add_pPr()
    pbdr = OxmlElement("w:pBdr")
    bottom = OxmlElement("w:bottom")
    bottom.set(qn("w:val"), "single")
    bottom.set(qn("w:sz"), "6")
    bottom.set(qn("w:space"), "4")
    bottom.set(qn("w:color"), "D5DAE1")
    pbdr.append(bottom)
    pPr.append(pbdr)
    return p

def h2(text, num=None):
    p = doc.add_paragraph()
    p.paragraph_format.space_before = Pt(12)
    p.paragraph_format.space_after = Pt(5)
    p.paragraph_format.keep_with_next = True
    if num:
        r0 = p.add_run(num + "  ")
        set_font(r0, name="微软雅黑", size=12, bold=True, color=ACC)
    r = p.add_run(text)
    set_font(r, name="微软雅黑", size=12, bold=True)
    return p

def caption(text, above=False):
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p.paragraph_format.space_before = Pt(4 if above else 3)
    p.paragraph_format.space_after = Pt(10 if above else 8)
    p.paragraph_format.keep_with_next = above
    r = p.add_run(text)
    set_font(r, size=9, color=GRAY)
    return p

def figure(path, cap, width_cm=15.4):
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p.paragraph_format.space_before = Pt(6)
    p.paragraph_format.space_after = Pt(2)
    p.paragraph_format.keep_with_next = True
    p.add_run().add_picture(path, width=Cm(width_cm))
    caption(cap)

def shade(cell, hexcolor):
    tcPr = cell._tc.get_or_add_tcPr()
    shd = OxmlElement("w:shd")
    shd.set(qn("w:val"), "clear")
    shd.set(qn("w:color"), "auto")
    shd.set(qn("w:fill"), hexcolor)
    tcPr.append(shd)

def table(headers, rows, widths, cap=None, size=9.5, align=None):
    if cap:
        caption(cap, above=True)
    t = doc.add_table(rows=1, cols=len(headers))
    t.style = "Table Grid"
    t.alignment = WD_TABLE_ALIGNMENT.CENTER
    t.autofit = False
    hdr = t.rows[0].cells
    for i, h in enumerate(headers):
        hdr[i].text = ""
        p = hdr[i].paragraphs[0]
        p.alignment = WD_ALIGN_PARAGRAPH.CENTER
        p.paragraph_format.space_before = Pt(3)
        p.paragraph_format.space_after = Pt(3)
        r = p.add_run(h)
        set_font(r, name="微软雅黑", size=size, bold=True)
        shade(hdr[i], "F2F4F7")
    for row in rows:
        cells = t.add_row().cells
        for i, v in enumerate(row):
            cells[i].text = ""
            p = cells[i].paragraphs[0]
            p.paragraph_format.space_before = Pt(2.5)
            p.paragraph_format.space_after = Pt(2.5)
            p.paragraph_format.line_spacing = 1.25
            if align and i < len(align):
                p.alignment = align[i]
            r = p.add_run(str(v))
            set_font(r, size=size)
    for r_ in t.rows:
        for i, w in enumerate(widths):
            r_.cells[i].width = Cm(w)
    # 表头重复
    trPr = t.rows[0]._tr.get_or_add_trPr()
    th = OxmlElement("w:tblHeader")
    th.set(qn("w:val"), "true")
    trPr.append(th)
    # 行内不断行，整表尽量不跨页
    for ri, row in enumerate(t.rows):
        rp = row._tr.get_or_add_trPr()
        cs = OxmlElement("w:cantSplit")
        rp.append(cs)
        if ri < len(t.rows) - 1:
            for cell in row.cells:
                for para in cell.paragraphs:
                    para.paragraph_format.keep_with_next = True
    sp = doc.add_paragraph()
    sp.paragraph_format.space_after = Pt(4)
    sp.paragraph_format.line_spacing = 1.0
    for run in sp.runs:
        run.font.size = Pt(2)
    return t

def code(text, cap=None, size=8.5):
    if cap:
        caption(cap, above=True)
    p = doc.add_paragraph()
    p.paragraph_format.left_indent = Cm(0.35)
    p.paragraph_format.right_indent = Cm(0.2)
    p.paragraph_format.space_before = Pt(4)
    p.paragraph_format.space_after = Pt(10)
    p.paragraph_format.line_spacing = 1.15
    pPr = p._element.get_or_add_pPr()
    shd = OxmlElement("w:shd")
    shd.set(qn("w:val"), "clear")
    shd.set(qn("w:color"), "auto")
    shd.set(qn("w:fill"), "F6F7F9")
    pPr.append(shd)
    pbdr = OxmlElement("w:pBdr")
    for side in ("left",):
        el = OxmlElement("w:" + side)
        el.set(qn("w:val"), "single")
        el.set(qn("w:sz"), "18")
        el.set(qn("w:space"), "6")
        el.set(qn("w:color"), "C8D0DB")
        pbdr.append(el)
    pPr.append(pbdr)
    r = p.add_run(text)
    set_font(r, name="Consolas", size=size, ascii_font="Consolas")
    return p

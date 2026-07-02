from pathlib import Path

from pptx import Presentation
from pptx.dml.color import RGBColor
from pptx.enum.text import PP_ALIGN
from pptx.util import Inches, Pt


BASE_DIR = Path(__file__).resolve().parent
OUT_FILE = BASE_DIR / "中期报告_Verilog解析与网表可视化.pptx"


def add_title_slide(prs, title, subtitle):
    slide = prs.slides.add_slide(prs.slide_layouts[0])
    slide.shapes.title.text = title
    slide.placeholders[1].text = subtitle
    return slide


def add_bullet_slide(prs, title, bullets):
    slide = prs.slides.add_slide(prs.slide_layouts[1])
    slide.shapes.title.text = title
    tf = slide.shapes.placeholders[1].text_frame
    tf.clear()

    for i, text in enumerate(bullets):
        p = tf.paragraphs[0] if i == 0 else tf.add_paragraph()
        p.text = text
        p.level = 0
        p.font.size = Pt(22)
    return slide


def add_two_col_slide(prs, title, left_items, right_items, left_title="模块", right_title="职责"):
    slide = prs.slides.add_slide(prs.slide_layouts[5])
    slide.shapes.title.text = title

    left_box = slide.shapes.add_textbox(Inches(0.8), Inches(1.5), Inches(5.8), Inches(4.8))
    right_box = slide.shapes.add_textbox(Inches(6.3), Inches(1.5), Inches(6.0), Inches(4.8))

    ltf = left_box.text_frame
    ltf.clear()
    p = ltf.paragraphs[0]
    p.text = left_title
    p.font.bold = True
    p.font.size = Pt(24)
    p.font.color.rgb = RGBColor(31, 78, 121)
    for item in left_items:
        pi = ltf.add_paragraph()
        pi.text = f"• {item}"
        pi.font.size = Pt(20)

    rtf = right_box.text_frame
    rtf.clear()
    p = rtf.paragraphs[0]
    p.text = right_title
    p.font.bold = True
    p.font.size = Pt(24)
    p.font.color.rgb = RGBColor(31, 78, 121)
    for item in right_items:
        pi = rtf.add_paragraph()
        pi.text = f"• {item}"
        pi.font.size = Pt(20)
    return slide


def add_image_slide(prs, title, image_path, caption):
    slide = prs.slides.add_slide(prs.slide_layouts[5])
    slide.shapes.title.text = title
    if image_path.exists():
        slide.shapes.add_picture(str(image_path), Inches(1.0), Inches(1.4), height=Inches(5.2))
    cap = slide.shapes.add_textbox(Inches(7.0), Inches(1.8), Inches(5.7), Inches(4.8))
    tf = cap.text_frame
    tf.clear()
    p0 = tf.paragraphs[0]
    p0.text = "说明"
    p0.font.bold = True
    p0.font.size = Pt(24)
    p0.font.color.rgb = RGBColor(31, 78, 121)
    for line in caption:
        p = tf.add_paragraph()
        p.text = f"• {line}"
        p.font.size = Pt(20)
    return slide


def add_timeline_slide(prs, title, items):
    slide = prs.slides.add_slide(prs.slide_layouts[5])
    slide.shapes.title.text = title
    box = slide.shapes.add_textbox(Inches(1.0), Inches(1.6), Inches(11.5), Inches(5.2))
    tf = box.text_frame
    tf.clear()
    for i, (stage, content) in enumerate(items):
        p = tf.paragraphs[0] if i == 0 else tf.add_paragraph()
        p.text = f"{stage}：{content}"
        p.font.size = Pt(22)
        p.level = 0
    return slide


def beautify(prs):
    for slide in prs.slides:
        for shape in slide.shapes:
            if not hasattr(shape, "text_frame"):
                continue
            tf = shape.text_frame
            for para in tf.paragraphs:
                if para.font.size is None:
                    para.font.size = Pt(20)
                para.alignment = PP_ALIGN.LEFT


def main():
    prs = Presentation()

    add_title_slide(
        prs,
        "中期报告：Verilog 解析与网表可视化",
        "学生汇报 | 项目阶段成果与关键技术",
    )

    add_bullet_slide(
        prs,
        "一、项目目标",
        [
            "实现一个轻量级 Verilog 前端：读取模块、端口、wire、assign。",
            "将逻辑表达式转换为可计算结构，并映射为 RTLIL 风格网表单元。",
            "输出可视化结果（DOT/PNG），便于验证逻辑连线与中间信号。",
            "形成可运行脚本，支持典型组合逻辑示例快速验证。",
        ],
    )

    add_bullet_slide(
        prs,
        "二、目前已实现的功能",
        [
            "支持模块名、ANSI/非 ANSI 端口声明、wire、assign 语句解析。",
            "支持表达式多操作数链式运算：a & b & c、a + b + c。",
            "支持一元运算 !（含全角 ！）与括号分组。",
            "支持运算符优先级：! > + > & > |。",
            "可生成 RTLIL 文本（.il）与网表图描述（.dot）。",
            "可调用 Graphviz 将 .dot 渲染成 .png。",
        ],
    )

    add_two_col_slide(
        prs,
        "三、项目模块划分",
        ["VerilogParser.parse()", "表达式词法分析", "表达式语法分析", "网表单元生成", "RTLIL 输出", "DOT 输出"],
        [
            "提取模块/端口/线网/assign 等结构化信息。",
            "将表达式字符串切分为 token 序列。",
            "按优先级构建表达式树（Pratt 思路）。",
            "把表达式树递归映射为 $and/$or/$not/$add 单元。",
            "输出可用于后续处理的中间表示文本。",
            "输出电路连接图，支持 Graphviz 渲染。",
        ],
    )

    add_bullet_slide(
        prs,
        "四、关键技术与实现思路",
        [
            "正则+分段预处理：先剥离模块头，再解析 input/output/wire/assign。",
            "Token 化与语法分析分离：降低复杂表达式处理复杂度。",
            "绑定优先级（binding power）控制语义，避免简单 split 带来的歧义。",
            "递归下降式单元生成：表达式树 -> 网表单元链。",
            "图可视化：信号节点 + 单元节点 + A/B/Y 有向边 + assign 虚线连接。",
        ],
    )

    add_bullet_slide(
        prs,
        "五、流程总览",
        [
            "输入 Verilog 文本",
            "模块级解析（module/input/output/wire/assign）",
            "RHS 表达式：tokenize -> parse -> AST",
            "AST 转换为 cells/connects",
            "输出 RTLIL（*.il）",
            "输出 DOT（*.dot）并渲染 PNG（*.png）",
        ],
    )

    add_image_slide(
        prs,
        "六、结果示例（test_my.png）",
        BASE_DIR / "test_my.png",
        [
            "图中矩形为逻辑单元（$and/$or/$not）。",
            "圆形为信号节点（中间线网/临时结果）。",
            "实线表示 A/B/Y 端口连接，虚线表示 assign 连接。",
            "可直观看到组合逻辑的级联关系。",
        ],
    )

    add_bullet_slide(
        prs,
        "七、阶段性问题与优化",
        [
            "当前主要覆盖组合逻辑 assign，语法子集仍有限。",
            "尚未完整支持 always/case/if、参数化、位宽切片等特性。",
            "错误定位信息可进一步细化（行列号、上下文提示）。",
            "可增加测试集与自动回归，提升稳定性。",
        ],
    )

    add_timeline_slide(
        prs,
        "八、后续计划",
        [
            ("短期", "补充语句级 AST（实例化/门级原语），完善端口与连线提取。"),
            ("中期", "扩展时序逻辑子集支持，增加语义检查与报错体系。"),
            ("长期", "对接更完整前端/综合链路，形成教学与实验演示工具。"),
        ],
    )

    add_bullet_slide(
        prs,
        "九、总结",
        [
            "已完成核心链路：Verilog 子集解析 -> 网表生成 -> 图形化展示。",
            "关键技术点已验证可行，具备继续扩展的基础架构。",
            "中期目标达成：功能可演示、结果可视化、代码可迭代。",
            "下一阶段聚焦语法覆盖与工程化质量提升。",
        ],
    )

    beautify(prs)
    prs.save(str(OUT_FILE))
    print(str(OUT_FILE))


if __name__ == "__main__":
    main()

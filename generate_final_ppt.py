from pathlib import Path

from pptx import Presentation
from pptx.dml.color import RGBColor
from pptx.enum.text import PP_ALIGN
from pptx.util import Inches, Pt


BASE_DIR = Path(__file__).resolve().parent
OUT_FILE = BASE_DIR / "期末报告_Verilog编译器与Yosys优化设计.pptx"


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


def add_two_col_slide(prs, title, left_items, right_items, left_title="模块", right_title="说明"):
    slide = prs.slides.add_slide(prs.slide_layouts[5])
    slide.shapes.title.text = title

    left_box = slide.shapes.add_textbox(Inches(0.8), Inches(1.5), Inches(5.7), Inches(4.9))
    right_box = slide.shapes.add_textbox(Inches(6.3), Inches(1.5), Inches(6.0), Inches(4.9))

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


def add_timeline_slide(prs, title, items):
    slide = prs.slides.add_slide(prs.slide_layouts[5])
    slide.shapes.title.text = title
    box = slide.shapes.add_textbox(Inches(1.0), Inches(1.6), Inches(11.0), Inches(5.3))
    tf = box.text_frame
    tf.clear()

    for i, (stage, content) in enumerate(items):
        p = tf.paragraphs[0] if i == 0 else tf.add_paragraph()
        p.text = f"{stage}：{content}"
        p.font.size = Pt(22)
        p.level = 0
    return slide


def add_single_image_slide(prs, title, image_path, caption_lines):
    slide = prs.slides.add_slide(prs.slide_layouts[5])
    slide.shapes.title.text = title

    if image_path.exists():
        slide.shapes.add_picture(str(image_path), Inches(0.8), Inches(1.5), height=Inches(4.9))

    box = slide.shapes.add_textbox(Inches(7.0), Inches(1.6), Inches(5.5), Inches(4.8))
    tf = box.text_frame
    tf.clear()
    p = tf.paragraphs[0]
    p.text = "说明"
    p.font.bold = True
    p.font.size = Pt(24)
    p.font.color.rgb = RGBColor(31, 78, 121)

    for line in caption_lines:
        pi = tf.add_paragraph()
        pi.text = f"• {line}"
        pi.font.size = Pt(20)
    return slide


def add_compare_slide(prs, title, left_image, right_image, left_caption, right_caption, notes):
    slide = prs.slides.add_slide(prs.slide_layouts[5])
    slide.shapes.title.text = title

    if left_image.exists():
        slide.shapes.add_picture(str(left_image), Inches(0.7), Inches(1.5), width=Inches(5.5), height=Inches(3.2))
    if right_image.exists():
        slide.shapes.add_picture(str(right_image), Inches(6.4), Inches(1.5), width=Inches(5.5), height=Inches(3.2))

    left_box = slide.shapes.add_textbox(Inches(0.9), Inches(4.8), Inches(5.1), Inches(0.5))
    left_tf = left_box.text_frame
    left_tf.clear()
    lp = left_tf.paragraphs[0]
    lp.text = left_caption
    lp.font.bold = True
    lp.font.size = Pt(20)
    lp.alignment = PP_ALIGN.CENTER

    right_box = slide.shapes.add_textbox(Inches(6.6), Inches(4.8), Inches(5.1), Inches(0.5))
    right_tf = right_box.text_frame
    right_tf.clear()
    rp = right_tf.paragraphs[0]
    rp.text = right_caption
    rp.font.bold = True
    rp.font.size = Pt(20)
    rp.alignment = PP_ALIGN.CENTER

    note_box = slide.shapes.add_textbox(Inches(0.9), Inches(5.35), Inches(11.2), Inches(1.2))
    note_tf = note_box.text_frame
    note_tf.clear()
    for i, line in enumerate(notes):
        p = note_tf.paragraphs[0] if i == 0 else note_tf.add_paragraph()
        p.text = f"• {line}"
        p.font.size = Pt(18)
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
        "期末报告：Verilog 编译器与 Yosys 优化设计",
        "项目目标、实现过程、结果展示与总结",
    )

    add_bullet_slide(
        prs,
        "一、项目目标",
        [
            "熟悉数字前端设计流程，理解 Verilog 解析、RTLIL 表示与逻辑综合基本原理。",
            "设计并实现一个轻量级 Verilog 前端，完成模块、端口、wire、assign 的解析。",
            "利用 Dot/Graphviz 生成电路网表图，实现逻辑结构的可视化展示。",
            "围绕 Yosys 综合系统完成三类优化验证：表达式化简、逻辑重写、MUX 树剪枝。",
            "形成可演示、可复现、可对比的实验流程，为课程汇报与录屏展示提供支撑。",
        ],
    )

    add_bullet_slide(
        prs,
        "二、完成的任务",
        [
            "完成 Verilog 子集解析器，实现模块、端口、线网和 assign 语句的提取。",
            "完成表达式语法分析与网表生成，支持生成 RTLIL 风格中间表示与 .dot 图。",
            "完成 Graphviz 渲染链路，输出 before/after 的 .png 电路图用于直观展示。",
            "完成 `opt_expr` 实验，验证常量折叠与表达式简化可减少冗余逻辑。",
            "完成 `rewrite/abc` 实验，验证局部逻辑重写可以优化门级结构。",
            "完成 `opt_muxtree` 实验，验证嵌套 MUX 树中的不可达分支与冗余分支消除。",
        ],
    )

    add_two_col_slide(
        prs,
        "三、人员划分",
        [
            "成员 1（姓名可替换）",
            "成员 2（姓名可替换）",
            "成员 3（姓名可替换）",
            "成员 4（姓名可替换）",
        ],
        [
            "负责 Verilog 前端解析、表达式语法分析、RTLIL/.dot 输出。",
            "负责 Graphviz 可视化、示例电路整理、before/after 图像展示。",
            "负责 Yosys 优化脚本设计与 `opt_expr`、`rewrite` 实验验证。",
            "负责 `opt_muxtree` 实验、结果汇总、PPT 制作与录屏演示整合。",
        ],
        left_title="成员",
        right_title="职责",
    )

    add_two_col_slide(
        prs,
        "四、系统组成",
        [
            "VerilogParser",
            "Tokenizer / Parser",
            "Netlist Builder",
            "RTLIL Writer",
            "DOT Writer",
            "Yosys Demo Scripts",
        ],
        [
            "完成模块、端口、wire、assign 等语法子集解析。",
            "对表达式进行 token 化并按优先级构建 AST。",
            "将 AST 递归映射为 $and/$or/$not/$add/$mux 等单元。",
            "输出 `.il` 中间表示，便于后续验证和对比。",
            "输出 `.dot` 网表图并调用 Graphviz 渲染成 `.png`。",
            "统一组织 before/after 运行流程，支撑三类优化演示。",
        ],
        left_title="模块",
        right_title="功能",
    )

    add_bullet_slide(
        prs,
        "五、关键技术与实现思路",
        [
            "语法解析：先进行模块级预处理，再分别解析 input/output/wire/assign，降低整体复杂度。",
            "表达式分析：采用 token 化与优先级驱动的语法分析，正确处理括号、一元运算和链式运算。",
            "网表映射：将表达式树递归转换为逻辑单元和连线，形成 RTLIL 风格中间表示。",
            "图形展示：以信号节点和单元节点构建 Dot 图，通过 A/B/Y 边展示数据流向。",
            "优化验证：结合 Yosys 内置 pass 与脚本化执行，实现可重复的 before/after 对比实验。",
            "结果评估：通过图结构变化、Cell 数量变化和 `.dot` 文件差异共同验证优化效果。",
        ],
    )

    add_timeline_slide(
        prs,
        "六、实现流程",
        [
            ("步骤 1", "输入 Verilog 测试用例，完成模块、端口、线网和赋值语句解析。"),
            ("步骤 2", "对 assign 右侧表达式进行词法分析、语法分析并生成 AST。"),
            ("步骤 3", "将 AST 转换为逻辑单元网络，输出 RTLIL 与 Dot 描述文件。"),
            ("步骤 4", "调用 Graphviz 渲染原始网表图，展示逻辑结构与连线关系。"),
            ("步骤 5", "分别执行 `opt_expr`、`rewrite/abc`、`opt_muxtree` 优化流程。"),
            ("步骤 6", "导出优化后的 Dot/PNG 结果，对比 before/after 结构变化并形成结论。"),
        ],
    )

    add_single_image_slide(
        prs,
        "七、结果实例 1：Verilog 解析与网表可视化",
        BASE_DIR / "test_my.png",
        [
            "基于自研前端，将组合逻辑表达式转换为网表单元与信号连接图。",
            "矩形节点表示逻辑单元，圆形节点表示中间信号或端口。",
            "该结果验证了“Verilog 子集解析 -> 网表生成 -> 图形展示”主流程已经打通。",
        ],
    )

    add_compare_slide(
        prs,
        "八、结果实例 2：opt_expr 表达式优化",
        BASE_DIR / "opt_expr" / "out" / "yosys_before.png",
        BASE_DIR / "opt_expr" / "out" / "yosys_after.png",
        "优化前：存在常量参与的冗余逻辑",
        "优化后：表达式被折叠与简化",
        [
            "`opt_expr` 主要处理 `a&1 -> a`、`a|0 -> a`、`a&0 -> 0` 等局部重写。",
            "优化后网表层级更浅、冗余 Cell 更少，便于展示表达式化简效果。",
            "该实验对应课程中的常量传播与表达式简化类优化方法。",
        ],
    )

    add_compare_slide(
        prs,
        "九、结果实例 3：rewrite / ABC 逻辑重写",
        BASE_DIR / "opt_cse" / "out" / "builtin_before.png",
        BASE_DIR / "opt_cse" / "out" / "builtin_after.png",
        "优化前：局部逻辑结构存在冗余",
        "优化后：等价重写后结构更紧凑",
        [
            "该实验使用 Yosys 调用 ABC 完成 cut 枚举与局部模式重写。",
            "与公共子表达式复用不同，rewrite 更关注门级网络的等价替换与重构。",
            "通过 before/after 图可以展示逻辑结构收缩和门数量下降趋势。",
        ],
    )

    add_compare_slide(
        prs,
        "十、结果实例 4：opt_muxtree MUX 树优化",
        BASE_DIR / "opt_muxtree" / "out" / "yosys_before.png",
        BASE_DIR / "opt_muxtree" / "out" / "yosys_after.png",
        "优化前：嵌套 MUX 树包含不可达分支",
        "优化后：冗余分支被剪枝",
        [
            "`opt_muxtree` 主要面向控制路径优化，处理多级 `$mux` 级联结构。",
            "典型情况包括相同选择信号嵌套、`A == B` 退化 MUX、常量选择信号等。",
            "优化后不仅减少 Cell 数量，也让控制逻辑更清晰，更适合汇报展示。",
        ],
    )

    add_bullet_slide(
        prs,
        "十一、项目难点与解决方案",
        [
            "难点 1：表达式优先级与括号嵌套处理复杂。解决方法：拆分为 token 化和语法分析两阶段。",
            "难点 2：优化前后图像容易被通用 `opt` 提前抵消。解决方法：为不同实验设计独立脚本与专用示例。",
            "难点 3：Windows 下工具链兼容性不稳定。解决方法：采用 PowerShell 一键脚本并规避不兼容参数。",
            "难点 4：仅靠肉眼难以确认优化是否生效。解决方法：结合 before/after 图、统计输出和 `.dot` 差异综合判断。",
        ],
    )

    add_bullet_slide(
        prs,
        "十二、项目成果与总结",
        [
            "完成了从 Verilog 解析、网表生成、Dot 可视化到 Yosys 优化验证的完整实验链路。",
            "实现并验证了表达式化简、逻辑重写、MUX 树剪枝三类具有代表性的优化方法。",
            "形成了可复现的脚本、示例电路和可视化结果，满足课程期末汇报和演示需求。",
            "项目体现了对 EDA 前端流程、综合优化思想和可视化验证方法的综合掌握。",
        ],
    )

    add_bullet_slide(
        prs,
        "十三、后续展望",
        [
            "扩展 Verilog 语法支持范围，逐步覆盖 `always`、`case`、位宽切片与模块实例化。",
            "增强错误定位与提示信息，提高前端工具的工程可用性。",
            "进一步完善自动回归测试，提升优化结果的稳定性与可验证性。",
            "探索更多综合优化方法，如结构共享、布尔重写、时序相关优化等。",
        ],
    )

    add_bullet_slide(
        prs,
        "十四、致谢",
        [
            "感谢老师在 EDA 前端设计流程、Yosys 综合框架和实验方法上的指导。",
            "感谢项目成员在代码实现、实验验证、图像整理和汇报材料制作中的协作。",
            "欢迎老师和同学批评指正。",
        ],
    )

    beautify(prs)
    prs.save(str(OUT_FILE))
    print(str(OUT_FILE))


if __name__ == "__main__":
    main()

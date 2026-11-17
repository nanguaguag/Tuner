import os
from contextlib import chdir
import subprocess

class Transform:
    def __init__(self, xscreen, yscreen, xworld, yworld):
        self.xscreen = xscreen
        self.yscreen = yscreen
        self.xworld = xworld
        self.yworld = yworld

    def x_to_screen(self, xworld):
        return (
            (xworld - self.xworld[0]) / (self.xworld[1] - self.xworld[0])
            * (self.xscreen[1] - self.xscreen[0]) + self.xscreen[0]
        )

    def y_to_screen(self, yworld):
        return (
            (yworld - self.yworld[0]) / (self.yworld[1] - self.yworld[0])
            * (self.yscreen[1] - self.yscreen[0]) + self.yscreen[0]
        )

    def to_screen(self, xworld, yworld):
        return self.x_to_screen(xworld), self.y_to_screen(yworld)

    def x_to_world(self, xscreen):
        return (
            (xscreen - self.xscreen[0]) / (self.xscreen[1] - self.xscreen[0])
            * (self.xworld[1] - self.xworld[0]) + self.xworld[0]
        )

    def y_to_world(self, yscreen):
        return (
            (yscreen - self.yscreen[0]) / (self.yscreen[1] - self.yscreen[0])
            * (self.yworld[1] - self.yworld[0]) + self.yworld[0]
        )

    def to_world(self, xscreen, yscreen):
        return self.x_to_world(xscreen), self.y_to_world(yscreen)

class ColorScheme:
    def __init__(self):
        self.colors = []

    def add_color(self, r, g, b):
        self.colors.append((r, g, b))

    def color_name(self, i):
        if type(i) is int:
            return f"color{i}"
        else:
            return i

    def to_string(self):
        s = ""
        for i, c in enumerate(self.colors):
            s += f"\\definecolor{{color{i}}}{{RGB}}{{{c[0]},{c[1]},{c[2]}}}\n"
        return s

def get_qualitative_colors(num):
    colors = [
        [228,  26,  28],
        [ 55, 126, 184],
        [ 77, 175,  74],
        [152,  78, 163],
        [255, 127,   0],
        [255, 255,  51],
        [166,  86,  40],
        [247, 129, 191],
        [153, 153, 153],
    ]

    cs = ColorScheme()
    for i in range(num):
        c = colors[i % len(colors)]
        cs.add_color(c[0], c[1], c[2])
    return cs

class Line:
    def __init__(self, xs, ys, color="black", style=""):
        self.xs = xs
        self.ys = ys
        self.color = color
        self.style = style

    def to_string(self, transform, color_scheme):
        if transform.xscreen[0] < transform.xscreen[1]:
            xmin = float(transform.xscreen[0])
            xmax = float(transform.xscreen[1])
            xw_min = float(transform.xworld[0])
            xw_max = float(transform.xworld[1])
        else:
            xmin = float(transform.xscreen[1])
            xmax = float(transform.xscreen[0])
            xw_min = float(transform.xworld[1])
            xw_max = float(transform.xworld[0])

        if transform.yscreen[0] < transform.yscreen[1]:
            ymin = float(transform.yscreen[0])
            ymax = float(transform.yscreen[1])
            yw_min = float(transform.yworld[0])
            yw_max = float(transform.yworld[1])
        else:
            ymin = float(transform.yscreen[1])
            ymax = float(transform.yscreen[0])
            yw_min = float(transform.yworld[1])
            yw_max = float(transform.yworld[0])

        s = r"\begin{axis}[" + "\n"
        s += "  hide axis,\n"
        s += "  scale only axis,\n"
        s += f"  at={{({xmin:.3f}, {ymin:.3f})}},\n"
        s += f"  anchor={{south west}},\n"
        s += f"  width={xmax-xmin:.3f}cm,\n"
        s += f"  height={ymax-ymin:.3f}cm,\n"
        s += f"  xmin={xw_min:.4e}, xmax={xw_max:.4e},\n"
        s += f"  ymin={yw_min:.4e}, ymax={yw_max:.4e},\n"
        s += "]\n"
        color = color_scheme.color_name(self.color)
        style = "" if self.style == 0 or self.style is None else f", {self.style}"
        s += f"\\addplot[{color}{style}, no marks] table {{\n"

        for x, y in zip(self.xs, self.ys):
            s += f"  {x:.4e} {y:.4e}\n"
        s += "};\n"
        s += r"\end{axis}" + "\n"
        return s

class Points:
    def __init__(self, xs, ys, color="black", size=1, style=""):
        self.xs = xs
        self.ys = ys
        self.color = color
        self.style = style
        self.size = size

    def to_string(self, transform, color_scheme):
        if transform.xscreen[0] < transform.xscreen[1]:
            xmin = float(transform.xscreen[0])
            xmax = float(transform.xscreen[1])
            xw_min = float(transform.xworld[0])
            xw_max = float(transform.xworld[1])
        else:
            xmin = float(transform.xscreen[1])
            xmax = float(transform.xscreen[0])
            xw_min = float(transform.xworld[1])
            xw_max = float(transform.xworld[0])

        if transform.yscreen[0] < transform.yscreen[1]:
            ymin = float(transform.yscreen[0])
            ymax = float(transform.yscreen[1])
            yw_min = float(transform.yworld[0])
            yw_max = float(transform.yworld[1])
        else:
            ymin = float(transform.yscreen[1])
            ymax = float(transform.yscreen[0])
            yw_min = float(transform.yworld[1])
            yw_max = float(transform.yworld[0])

        s = r"\begin{axis}[" + "\n"
        s += "  hide axis,\n"
        s += "  scale only axis,\n"
        s += f"  at={{({xmin:.3f}, {ymin:.3f})}},\n"
        s += f"  anchor={{south west}},\n"
        s += f"  width={xmax-xmin:.3f}cm,\n"
        s += f"  height={ymax-ymin:.3f}cm,\n"
        s += f"  xmin={xw_min:.4e}, xmax={xw_max:.4e},\n"
        s += f"  ymin={yw_min:.4e}, ymax={yw_max:.4e},\n"
        s += "]\n"
        color = color_scheme.color_name(self.color)
        style = "" if self.style == 0 or self.style is None else f", {self.style}"
        s += f"\\addplot[{color}{style}, only marks, mark size={self.size}mm] table {{\n"

        for x, y in zip(self.xs, self.ys):
            s += f"  {x:.4e} {y:.4e}\n"
        s += "};\n"
        s += r"\end{axis}" + "\n"
        return s

class Surf:
    def __init__(self, xs, ys, data, colormap="BuPu"):
        self.xs = xs
        self.ys = ys
        self.data = data
        self.colormap = colormap

    def to_string(self, transform, color_scheme):
        if transform.xscreen[0] < transform.xscreen[1]:
            xmin = float(transform.xscreen[0])
            xmax = float(transform.xscreen[1])
            xw_min = float(transform.xworld[0])
            xw_max = float(transform.xworld[1])
        else:
            xmin = float(transform.xscreen[1])
            xmax = float(transform.xscreen[0])
            xw_min = float(transform.xworld[1])
            xw_max = float(transform.xworld[0])

        if transform.yscreen[0] < transform.yscreen[1]:
            ymin = float(transform.yscreen[0])
            ymax = float(transform.yscreen[1])
            yw_min = float(transform.yworld[0])
            yw_max = float(transform.yworld[1])
        else:
            ymin = float(transform.yscreen[1])
            ymax = float(transform.yscreen[0])
            yw_min = float(transform.yworld[1])
            yw_max = float(transform.yworld[0])

        s = r"\begin{axis}[" + "\n"
        s += "  hide axis,\n"
        s += "  scale only axis,\n"
        s += f"  at={{({xmin:.3f}, {ymin:.3f})}},\n"
        s += f"  anchor={{south west}},\n"
        s += f"  width={xmax-xmin:.3f}cm,\n"
        s += f"  height={ymax-ymin:.3f}cm,\n"
        s += f"  xmin={xw_min:.4e}, xmax={xw_max:.4e},\n"
        s += f"  ymin={yw_min:.4e}, ymax={yw_max:.4e},\n"
        s += f"  colormap/{self.colormap},\n"
        s += f"  view={{0}}{{90}}\n"
        s += "]\n"
        s += "\\addplot3[\n"
        s += "  surf,\n"
        s += "  mesh input=lattice,\n"
        s += "  shader=flat,\n"
        s += "  patch type=rectangle\n"
        s += "] table {\n"
        for iy in range(len(self.ys)):
            for ix in range(len(self.xs)):
                s += f"  {self.xs[ix]:.4e} {self.ys[iy]:.4e} {self.data[iy, ix]}\n"
            s += "\n"
        s += "};\n"
        s += r"\end{axis}" + "\n"
        return s

class Box:
    def __init__(self, color="black"):
        self.color = color

    def to_string(self, transform, color_scheme):
        color = color_scheme.color_name(self.color)
        s = f"\\draw [thick,{color}]\n"
        s += f"  ({transform.xscreen[0]:.3f},{transform.yscreen[0]:.3f})\n"
        s += f"  rectangle\n"
        s += f"  ({transform.xscreen[1]:.3f},{transform.yscreen[1]:.3f});\n"
        return s

class XTicks:
    def __init__(self, xs, names=[], ypos=0, anchor="north", fill_color=None, text_color="black", line_color="black", line_opacity=0.3,font_size="normalsize"):
        self.xs = xs
        self.names = names
        self.ypos = ypos
        self.anchor = anchor
        self.fill_color = fill_color
        self.text_color = text_color
        self.line_color = line_color
        self.line_opacity = line_opacity
        self.font_size = font_size

    def to_string(self, transform, color_scheme):
        s = ""

        y0 = min(transform.yscreen[0], transform.yscreen[1])
        y1 = max(transform.yscreen[0], transform.yscreen[1])
        y = y0 + self.ypos * (y1 - y0)

        fill = ""
        if self.fill_color is not None:
            fill_color = color_scheme.color_name(self.fill_color)
            fill = f", fill={fill_color}"

        for i,x in enumerate(self.xs):
            xsc = transform.x_to_screen(x)
            line_color = color_scheme.color_name(self.line_color)
            s += f"\\draw [{line_color}, opacity={self.line_opacity}] ({xsc:.4f}, {transform.yscreen[0]:.4f}) -- ({xsc:.4f}, {transform.yscreen[1]:.4f});\n"

            if i < len(self.names):
                n = self.names[i]
                text_color = color_scheme.color_name(self.text_color)
                s += f"\\node at ({xsc:.4f}, {y:.4f}) [anchor={self.anchor}, {text_color}{fill},font={{\\{self.font_size}}}] {{{n}}};\n"
        return s

class YTicks:
    def __init__(self, ys, names=[], xpos=0, anchor="east", fill_color=None, text_color="black", line_color="black", line_opacity=0.3, font_size="normalsize"):
        self.ys = ys
        self.names = names
        self.xpos = xpos
        self.anchor = anchor
        self.fill_color = fill_color
        self.text_color = text_color
        self.line_color = line_color
        self.line_opacity = line_opacity
        self.font_size = font_size

    def to_string(self, transform, color_scheme):
        s = ""

        x0 = min(transform.xscreen[0], transform.xscreen[1])
        x1 = max(transform.xscreen[0], transform.xscreen[1])
        x = x0 + self.xpos * (x1 - x0)

        fill = ""
        if self.fill_color is not None:
            fill_color = color_scheme.color_name(self.fill_color)
            fill = f", fill={fill_color}"

        for i, y in enumerate(self.ys):
            ysc = transform.y_to_screen(y)
            line_color = color_scheme.color_name(self.line_color)
            s += f"\\draw [{line_color},opacity={self.line_opacity}] ({transform.xscreen[0]:.4f}, {ysc:.4f}) -- ({transform.xscreen[1]:.4f}, {ysc:.4f});\n"

            if i < len(self.names):
                n = self.names[i]
                text_color = color_scheme.color_name(self.text_color)
                s += f"\\node at ({x:.4f}, {ysc:.4f}) [anchor={self.anchor}, {text_color}{fill},font={{\\{self.font_size}}}] {{{n}}};\n"
        return s

class Label:
    def __init__(self, pos, text, color="black", font_size="normalsize", coord_sys="rel", anchor="center", shift=[0,0], rotate=0):
        """Create label.

        Args:
        - pos: Where to place label. Can be in relative, screen or world coordinates (see coord_sys).
        - text: Label text.
        - font_size: Font size as used in latex (normalsize, small, tiny, ...).
        - coord_sys: One of the following options:
             "rel" -> Relative coordinates where 0,0 is left, bottom, 1,1 is right top.
             "screen" -> Screen coordinates in cm.
             "world" -> World coordinates.
        - anchor: Anchor as used in latex nodes.
        - shift: Move label after relative to position by the given values in cm.
        - rotate: Rotate label.
        """
        self.pos = pos
        self.text = text
        self.font_size = font_size
        self.color = color
        self.coord_sys = coord_sys
        self.anchor = anchor
        self.shift = shift
        self.rotate = rotate

    def to_string(self, transform, color_scheme):
        if self.coord_sys == "rel":
            xmin = min(transform.xscreen[0], transform.xscreen[1])
            xmax = max(transform.xscreen[0], transform.xscreen[1])
            ymin = min(transform.yscreen[0], transform.yscreen[1])
            ymax = max(transform.yscreen[0], transform.yscreen[1])
            xs = xmin + self.pos[0] * (xmax - xmin)
            ys = ymin + self.pos[1] * (ymax - ymin)
        elif self.coord_sys == "screen":
            xs = self.pos[0]
            ys = self.pos[1]
        elif self.coord_sys == "world":
            xs = transform.x_to_screen(self.pos[0])
            ys = transform.x_to_screen(self.pos[1])
        color = color_scheme.color_name(self.color)
        s = f"\\node at ({xs:.3f},{ys:.3f}) [xshift={self.shift[0]}cm,yshift={self.shift[1]}cm,rotate={self.rotate},{color},anchor={self.anchor},font={{\\{self.font_size}}}] {{{self.text}}};\n"
        return s

class XBoxes:
    def __init__(self, xs, box_color="black!40", opacity=0.3):
        self.xs = xs
        self.box_color = box_color
        self.opacity = opacity

    def to_string(self, transform, color_scheme):        
        s = ""
        box_color = color_scheme.color_name(self.box_color)

        for i,x in enumerate(self.xs):
            xsc1 = transform.x_to_screen(x[0])
            xsc2 = transform.x_to_screen(x[1])
            s += f"\\fill [{box_color}, opacity={self.opacity}] ({xsc1:.4f}, {transform.yscreen[0]:.4f}) rectangle ({xsc2:.4f}, {transform.yscreen[1]:.4f});\n"
        return s

class Legend:
    def __init__(self, entries, colors=[], position=[0,0], font_size="small", anchor="north west", coord_system="screen", style=""):
        self.entries = entries
        self.colors = colors
        self.position = position
        self.font_size = font_size
        self.anchor = anchor
        self.line_length_cm = 0.5
        self.line_width_mm = 2
        self.coord_system = coord_system
        self.style = style

    def to_string(self, transform, color_scheme):
        if self.coord_system == "screen":
            x = self.position[0]
            y = self.position[1]
        elif self.coord_system == "world":
            x, y = transform.to_screen(self.position[0], self.position[1])
        else:
            raise RuntimeError(f'Invalid coord_system: "{self.coord_system}".')

        style = self.style
        if style != "" and self.style[0] != ",":
            style = f",{style}"

        s = f"\\node [matrix, matrix anchor={self.anchor},anchor=west{style}] at ({x:.4f}, {y:.4f}) {{\n"

        for i, entry in enumerate(self.entries):
            if i < len(self.colors) and self.colors[i] is not None:
                c = color_scheme.color_name(self.colors[i])
                s += f"  \\node [font={{\\{self.font_size}}}] (l) at ({self.line_length_cm},0) {{{entry}}};\n"
                s += f"  \\draw [{c}, line width={self.line_width_mm}mm] (l.west) -- +(-{self.line_length_cm}, 0);" + r"\\" + "\n" 
            else:
                s += f"  \\node [font={{\\{self.font_size}}}] (l) at (0,0) {{{entry}}};" + r"\\" + "\n" 
        s += "};\n"

        return s

#class YTicks:
#    def __init__(self, ys, names):
#        self.ys = ys
#        self.names = names
#
#    def to_string(self, transform, color_scheme):
#        s = ""
#
#        for y,n in zip(self.ys, self.names):
#            ysc = transform.y_to_screen(y)
#            s += f"\\draw [black!40] ({transform.xscreen[0]:.4f}, {ysc:.4f}) -- ({transform.xscreen[1]:.4f},{ysc:.4f}) node [pos=0, anchor=east, black] {{{n}}};\n"
#        return s

class PlotElement:
    def __init__(self, element, transform_index):
        self.element = element
        self.transform_index = transform_index

class Plot:

    def __init__(self, xscreen, yscreen, xworld, yworld, xworld2=None, yworld2=None):
        self.transforms = [
            Transform(xscreen, yscreen, xworld, yworld)
        ]
        if xworld2 is not None and yworld2 is not None:
            self.transforms.append(
                 Transform(xscreen, yscreen, xworld2, yworld2)
            )
        self.elements = []

    def xmin(self, cs = 0):
        return min(self.transforms[cs].xworld[0], self.transforms[cs].xworld[1])
    
    def xmax(self, cs = 0):
        return max(self.transforms[cs].xworld[0], self.transforms[cs].xworld[1])
    
    def ymin(self, cs = 0):
        return min(self.transforms[cs].yworld[0], self.transforms[cs].yworld[1])
    
    def ymax(self, cs = 0):
        return max(self.transforms[cs].yworld[0], self.transforms[cs].yworld[1])

    def xmin_screen(self):
        return min(self.transforms[0].xscreen[0], self.transforms[0].xscreen[1])
    
    def xmax_screen(self):
        return max(self.transforms[0].xscreen[0], self.transforms[0].xscreen[1])

    def ymin_screen(self):
        return min(self.transforms[0].yscreen[0], self.transforms[0].yscreen[1])
    
    def ymax_screen(self):
        return max(self.transforms[0].yscreen[0], self.transforms[0].yscreen[1])

    def line(self, xs, ys, color="black", style="", cs = 0):
        self.elements.append(PlotElement(
            Line(xs, ys, color, style), cs
        ))

    def points(self, xs, ys, color="black", size=1, style="", cs = 0):
        self.elements.append(PlotElement(
            Points(xs, ys, color, size, style), cs
        ))

    def surf(self, xs, ys, data, cs = 0):
        self.elements.append(PlotElement(
            Surf(xs, ys, data), cs
        ))

    def outline(self, color="black"):
        self.elements.append(PlotElement(Box(color), 0))
        
    def xlabel(self, text, color="black", font_size="normalsize", yshift=-1):
        self.elements.append(PlotElement(
            Label(
                pos = [0.5, 0],
                text = text,
                color = color,
                font_size = font_size,
                coord_sys = "rel",
                anchor = "north",
                shift = [0, yshift],
                rotate = 0
            ),
            0
        ))

    def ylabel(self, text, color="black", font_size="normalsize", xshift=-2):
        self.elements.append(PlotElement(
            Label(
                pos = [0, 0.5],
                text = text,
                color = color,
                font_size = font_size,
                coord_sys = "rel",
                anchor = "south",
                shift = [xshift, 0],
                rotate = 90
            ),
            0
        ))

    def xticks(self, xs, names=[], ypos=0, anchor="north", fill_color=None, text_color="black", line_color="black", line_opacity=0.3, font_size="normalsize", cs = 0):
        self.elements.append(PlotElement(
            XTicks(xs, names, ypos, anchor, fill_color, text_color, line_color, line_opacity, font_size),
            cs
        ))

    def yticks(self, ys, names=[], xpos=0, anchor="east", fill_color=None, text_color="black", line_color="black", line_opacity=0.3, font_size="normalsize", cs = 0):
        self.elements.append(PlotElement(
            YTicks(ys, names, xpos, anchor, fill_color,text_color, line_color, line_opacity, font_size),
            cs
        ))

    def xboxes(self, xs, box_color="black!40", opacity=0.2, cs = 0):
        self.elements.append(PlotElement(
            XBoxes(xs, box_color, opacity),
            cs
        ))

    def legend(self, entries, colors=[], position=[0,0], font_size="small", anchor="north west", coord_system="screen", style="", cs = 0):
        self.elements.append(PlotElement(
            Legend(entries, colors, position, font_size, anchor, coord_system, style),
            cs
        ))

    def to_string(self, color_scheme):

        s = ""
        for e in self.elements:
            transform = self.transforms[e.transform_index]
            s += e.element.to_string(transform, color_scheme)

        return s

    def plot(self, filename, color_scheme_name="qualitative"):
        dirname = os.path.dirname(filename)
        filename2 = os.path.basename(filename)

        if color_scheme_name == "qualitative":
            # todo: count required colors
            color_scheme = get_qualitative_colors(9)
        else:
            raise RuntimeError(f"Unknown color scheme: {color_scheme_name}")
        if dirname not in ["", "."]:
            os.makedirs(dirname, exist_ok=True)

        with chdir(dirname):
            with open(filename2, "w") as f:
                f.write(r"\documentclass[tikz]{standalone}" + "\n")
                f.write(r"\usepackage{pgfplots}" + "\n")
                f.write(r"\usepgfplotslibrary{patchplots}" + "\n")
                f.write(r"\usepgfplotslibrary{colorbrewer}" + "\n")
                f.write(r"\pgfplotsset{compat=1.18}" + "\n")
                f.write(color_scheme.to_string())

                f.write(r"\begin{document}" + "\n")
                f.write(r"\begin{tikzpicture}" + "\n")
                f.write(self.to_string(color_scheme))
                f.write(r"\end{tikzpicture}" + "\n")
                f.write(r"\end{document}" + "\n")
            command = ["lualatex", filename2]
            print("Running latex: " + " ".join(command))
            subprocess.call(command, stdout=subprocess.DEVNULL)
            outfile = filename.rsplit(".", 1)[0] + ".pdf"
            print(f'Calling latex done, output file should be in "{outfile}".')

            
def plot_many(filename, plots: list, row_spacing_cm=1, column_spacing_cm=2, color_scheme_name="qualitative"):
    """ plots -> list of plot"""
    dirname = os.path.dirname(filename)
    filename2 = os.path.basename(filename)
    if dirname not in ["", "."]:
        os.makedirs(dirname, exist_ok=True)

    if color_scheme_name == "qualitative":
        # todo: count required colors
        color_scheme = get_qualitative_colors(9)
    else:
        raise RuntimeError(f"Unknown color scheme: {color_scheme_name}")

    plots_list = plots
    try:
        plots[0]
    except TypeError:
        plots_list = [plots]
    
    print(f'Changing into texfile folder "{dirname}".')
    with chdir(dirname):
        with open(filename2, "w") as f:
            f.write(r"\documentclass[tikz]{standalone}" + "\n")
            f.write(r"\usepackage{pgfplots}" + "\n")
            f.write(r"\pgfplotsset{compat=1.18}" + "\n")
            f.write(color_scheme.to_string())
            f.write(r"\begin{document}" + "\n")
            f.write(r"\begin{tikzpicture}" + "\n")
            xpos = 0
            ypos = 0

            for py in plots_list:
                px_list = py
                try:
                    py[0]
                except TypeError:
                    px_list = [py]

                xpos = 0
                for px in px_list:
                    f.write(f"\\begin{{scope}}[xshift={xpos:.3f}cm, yshift={ypos:.3f}cm]" + "\n")
                    f.write(px.to_string(color_scheme))
                    xpos += (px.xmax_screen() - px.xmin_screen()) + column_spacing_cm
                    f.write(r"\end{scope}" + "\n")
                    
                # minus since first should be at the top
                ypos -= (px.ymax_screen() - px.ymin_screen()) + row_spacing_cm

            f.write(r"\end{tikzpicture}" + "\n")
            f.write(r"\end{document}" + "\n")
            
        command = ["lualatex", filename2]
        print("Running latex: " + " ".join(command))
        subprocess.call(command, stdout=subprocess.DEVNULL)
        outfile = filename.rsplit(".", 1)[0] + ".pdf"
        print()
        print(f'Calling latex done, output file should be in "{outfile}".')
            
if __name__ == "__main__":

    plot = Plot([0, 10], [-2, 2], [-50, 50], [0,40])

    plot.line([-50, -30, 0, 20, 30, 50], [5, 35, 0, 40, 20, 25])
    plot.legend(["A", "B", "C", "D"], ["green", None, "blue"])

    plot.plot("textext/test.tex")

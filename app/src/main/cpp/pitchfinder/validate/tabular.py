
def green(text):
    return f"\033[92m{text}\033[0m"
def yellow(text):
    return f"\033[93m{text}\033[0m"
def red(text):
    return f"\033[91m{text}\033[0m"
def bold(text):
    return f"\033[1m{text}\033[0m"

class Tabular:

    def __init__(self, num_result):
        self.index_width = 3
        self.name_width = 20
        self.freq_width = 10
        count_width_single = 5
        self.count_width = 5 if num_result == 1 else 14
        self.perc_width = 5
        self.num_result = num_result

        self.perc_green = 99.9
        self.perc_yellow = 90.0
        # else red

        self.ctot_min = None
        self.ctot_min = None

    def title(self):
        r = f"| {'#':>{self.index_width}s} | {'Name':{self.name_width}s} | {'Frequency':>{self.freq_width}s} | {'Count':>{self.count_width}s}"
        for i in range(self.num_result):
            s = f"v{i}"
            r += f" | {s:>{self.perc_width}s}"
        r += " |"
        return r
    
    def line(self, index, name, freq, count_list, perc_list):
        count_min = count_list[0]
        count_max = count_list[0]
        for c in count_list:
            count_min = min(count_min, c)
            count_max = max(count_max, c)
            
        fc = self.freq_width - 3
        r = f"| {index:3d} | {name+' ':.<{self.name_width}s} | {freq:{fc}.1f} Hz | "
        if count_min == count_max:
            r += f"{count_min:{self.count_width}d} |"
        else:
            c = f"{count_min} .. {count_max}"
            r += f"{c:>{self.count_width}s} |"

        for p in perc_list:
            psg = f" {p:{self.perc_width-2}.0f} %"
            if p > 99.9:
                psc = green(psg)
            elif p > 90:
                psc = yellow(psg)
            else:
                psc = red(psg)
            r += psc + " |"

        return r

    def summary(self, count_list, perc_list):
        count_min = count_list[0]
        count_max = count_list[0]
        for c in count_list:
            count_min = min(count_min, c)
            count_max = max(count_max, c)

        r = "| "  + self.index_width * ' '+ " | "+ bold(f"{'Summary: ':{self.name_width}s}") + " | " + ' ' * self.freq_width + " | "
        if count_min == count_max:
            r += bold(f"{count_min:{self.count_width}d}") + " |"
        else:
            c = f"{count_min} .. {count_max}"
            r += bold(f"{c:>{self.count_width}s}") + " |"

        for p in perc_list:
            psg = f" {p:{self.perc_width-2}.0f} %"
            if p > 99.9:
                psc = green(psg)
            elif p > 90:
                psc = yellow(psg)
            else:
                psc = red(psg)
            r += bold(psc) + " |"

        return r
        
    def sep(self, c="-"):
        num = 4 + 3 * 3 + self.index_width + self.name_width + self.freq_width + self.count_width + self.num_result * (self.perc_width + 3)
        return num * c

if __name__ == "__main__":

    t = Tabular(3)

    print(t.sep())
    print(t.title())
    print(t.sep())

    print(t.line(1, "abc", 12345, [3,2,1], [54, 96, 100]))
    print(t.line(2, "kij", 123, [2,2,2], [59, 99, 100]))
    print(t.line(3, "kij", 123, [2,2,2], [99, 98, 89]))
    print(t.sep())
    print(t.summary([254,29,201], [43, 98, 100]))
    print(t.sep())

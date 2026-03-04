import matplotlib.pyplot as plt
import math

class Pnt:
    def __init__(self, vec: list[float]) -> None:
        self.vec = vec
    def x(self) -> float:
        return self.vec[0]
    def y(self) -> float:
        return self.vec[1]
    def z(self) -> float:
        return self.vec[2]
    def __sub__(self, other):
        return Pnt([self.vec[i] - other.vec[i] for i in range(len(self.vec))])
    def __add__(self, other):
        return Pnt([self.vec[i] + other.vec[i] for i in range(len(self.vec))])
    def __truediv__(self, other):
        return Pnt([i / other for i in self.vec])
    def length(self) -> float:
        return sum([i*i for i in self.vec]) ** 0.5

def factorial(n: int) -> int:
    ret = 1
    for i in range(1, n + 1):
        ret *= i
    return ret

def b(k: int, n: int, t: float) -> float:
    n_k_comb = factorial(n) / (factorial(k) * factorial(n - k))
    return n_k_comb * (t ** k) * ((1. - t) ** (n - k))

def gen_bezier_curve(curve: list[Pnt], cnt: int) -> list[Pnt]:
    m = len(curve[0].vec)
    t_step = 1.0 / float(cnt)
    ret: list[Pnt] = []
    t = 0
    n = len(curve) - 1
    while t <= 1.0:
        z: Pnt = Pnt([0 for _ in range(m)])
        for j in range(m):
            sum_ = 0.0
            for k in range(n + 1):
                x_j_k = curve[k].vec[j]
                b_k_n = b(k, n, t)
                sum_ += x_j_k * b_k_n
            z.vec[j] = sum_
        ret.append(z)
        t += t_step
    return ret

def normRect(rect: list[Pnt]) -> list[Pnt]:
    avg = Pnt([0.0, 0.0])
    for i in rect:
        avg += i
    avg = avg / len(rect)
    return [i - avg for i in rect]


def transformPoly(poly: list[Pnt], disp: Pnt, dir: Pnt) -> list[Pnt]:
    center = sum(poly[1:], poly[0]) / len(poly)
    centered_poly = [p - center for p in poly]
    top_edge = poly[1] - poly[0]
    top_edge_norm = top_edge / top_edge.length()
    dir_norm = dir / dir.length()
    target_top = Pnt([-dir_norm.y(), dir_norm.x()])
    dot_product = top_edge_norm.x() * target_top.x() + top_edge_norm.y() * target_top.y()
    cross_product = top_edge_norm.x() * target_top.y() - top_edge_norm.y() * target_top.x()
    angle = math.atan2(cross_product, dot_product)
    rotated_poly = []
    for p in centered_poly:
        x = p.x() * math.cos(angle) - p.y() * math.sin(angle)
        y = p.x() * math.sin(angle) + p.y() * math.cos(angle)
        rotated_poly.append(Pnt([x, y]))
    return [p + center + disp for p in rotated_poly]

def map_rect_to_curve(rect: list[Pnt], curve: list[Pnt]) -> list[list[Pnt]]:
    n = len(curve) - 1
    ret = []
    for i in range(n):
        d = curve[i]
        dir = curve[i + 1] - curve[i]
        ret.append(transformPoly(rect, d, dir))
    return ret

def add_plot(curve: list[Pnt]) -> None:
    x = [i.x() for i in curve]
    y = [i.y() for i in curve]
    plt.plot(x, y)

def printRectangles(rects: list[list[Pnt]]) -> None:
    for i, rect in enumerate(rects):
        temp = ",".join([f"[{p.x()}, {p.y()}]" for p in rect])
        print(f"{'{'} id: 'drone_{i}', coords: [{temp}] {'}'}", end = ',\n')

if __name__ == "__main__":
    poly = [[30.245295611517165,59.94950373962655],[30.297480670110915,60.00859263268694],[30.392924395696852,60.01545659160193],[30.410090533392165,60.05866677646169]]
    rect = [[30.285683726639505,59.96516039503958],[30.334435557694192,59.96516039503958],[30.334435557694192,59.979591990061714],[30.285683726639505,59.979591990061714],[30.285683726639505,59.96516039503958]]
    poly = [Pnt(i) for i in poly]
    rect_poly = normRect([Pnt(i) for i in rect])
    bc = gen_bezier_curve(poly, 20)
    add_plot(bc)
    mapped = map_rect_to_curve(rect_poly, bc)
    for i in mapped:
        add_plot(i)
    printRectangles(mapped)
    plt.show()
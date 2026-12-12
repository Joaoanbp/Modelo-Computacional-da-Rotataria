"""Gera figura-grade.tex (TikZ) a partir de um mapa .rmap, para o relatório.

Uso, nesta pasta: python3 gera_figura_grade.py ../../maps/rotatoria-df.rmap > figura-grade.tex
"""

import sys

CELL = 0.17  # cm por célula
ABBREVIATIONS = {"NORDESTE": "NE", "NOROESTE": "NO", "OESTE": "O", "SUDOESTE": "SO", "SUDESTE": "SE"}


def read_map(path):
    grid, accesses, reading = [], [], False
    for line in open(path, encoding="utf-8"):
        words = line.split("#")[0].split()
        if not words:
            continue
        if words[0] == "grade":
            reading = True
        elif words[0] == "fim":
            reading = False
        elif reading:
            grid.append(words[0])
        elif words[0] in ("entrada", "saida"):
            accesses.append((words[0], words[1], int(words[2]), int(words[3])))
    return grid, accesses


def main():
    grid, accesses = read_map(sys.argv[1])
    kind = {(row, col): word for word, _, row, col in accesses}
    rows, cols = len(grid), len(grid[0])

    print("% Gerado por gera_figura_grade.py; não editar à mão")
    print(f"\\begin{{tikzpicture}}[x={CELL}cm,y=-{CELL}cm]")
    print(f"\\draw[gray!40] (0,0) rectangle ({cols},{rows});")
    for row, line in enumerate(grid):
        for col, letter in enumerate(line):
            if letter == ".":
                continue
            color = {"entrada": "green!60!black", "saida": "red!70!black"}.get(kind.get((row, col)), "gray!60")
            print(f"\\fill[{color}] ({col},{row}) rectangle +(1,1);")

    # Um rótulo por acesso, entre a célula de entrada e a de saída, do lado de fora da grade
    names = {}
    for _, name, row, col in accesses:
        names.setdefault(name, []).append((row, col))
    for name, cells in names.items():
        row = sum(r for r, _ in cells) / len(cells) + 0.5
        col = sum(c for _, c in cells) / len(cells) + 0.5
        if row < 1:
            row -= 2
        elif row > rows - 1:
            row += 2
        elif col < 1:
            col -= 2.5
        else:
            col += 2.5
        print(f"\\node[font=\\sffamily\\bfseries\\footnotesize] at ({col:.1f},{row:.1f}) {{{ABBREVIATIONS.get(name, name)}}};")

    # Sentido de circulação no meio do anel. O eixo y é invertido, então ângulo negativo = anti-horário na tela
    center = rows / 2
    print(f"\\draw[-stealth,thick] ({center + 3},{center}) arc[start angle=0,end angle=-270,radius=3];")
    print("\\end{tikzpicture}")


main()

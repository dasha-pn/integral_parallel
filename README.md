# Lab work 3: Parallel integration
Authors (team): [Kyrylo Omelianchuk](github.com/kyrylo-om), [Daryna Shevchuk](github.com/dasha-pn)<br>
## Prerequisites

cmake\
GCC\
python 3.13.3

## Compilation

```
./compile.sh
```
for info:
```
./compile.sh -h
```

### Installation

```pip install -r requirements.txt```

### Usage

```
./bin/integrate_parallel <function_index> <config_file> <num_threads> to run the main program
python3 scripts/autolaunch.py <num of repeats> <num of threads> to run the python script
```

### Results

The result are written in the `report.md`. All grahics are in the folders `analysis_pc1`, `analysis_pc2`.

# Additional tasks
- Дослідити залежність часу виконання від кількості потоків на різних
комп’ютерах і з різними наборами параметрів. Порівняти результати
та проаналізувати їх.
- Провести порівняльний аналіз використання різних підходів до син-
хронізації – std::mutex, std::atomic тощо.
- Оцінити втрати продуктивності, від захоплення м’ютекса на кожній
ітерації внутрішніх циклів, та від накопичення у атомарній змінній,
видимій всім потокам

set terminal pngcairo size 1200,800 enhanced font 'DejaVu Sans,11'
set grid lw 1 lc rgb '#dddddd'
set rmargin 4
set xrange [0:210000]

# 1. Сравнения при замене корня (случайный и худший случаи)
set output 'comparisons.png'
set title 'Количество сравнений при замене корня (replace_root)' noenhanced font ',14'
set xlabel 'Количество элементов (n)'
set ylabel 'Среднее число сравнений на 1 операцию'
set key bottom right box opaque
set yrange [10:36]
plot 'replace_rand.dat'  using 1:2 with linespoints lw 2 pt 7  ps 1.2 lc rgb '#1f77b4' title 'Бинарная куча (случайный ключ)', \
     'replace_rand.dat'  using 1:3 with linespoints lw 2 pt 5  ps 1.2 lc rgb '#d62728' title 'Дерево турниров (случайный ключ)', \
     'replace_worst.dat' using 1:2 with linespoints lw 2 dt 2 pt 6  ps 1.2 lc rgb '#1f77b4' title 'Бинарная куча (худший случай)', \
     'replace_worst.dat' using 1:3 with linespoints lw 2 dt 2 pt 4  ps 1.2 lc rgb '#d62728' title 'Дерево турниров (худший случай)'

# 2. Обращения к памяти (чтения + записи)
set output 'memory_accesses.png'
set title 'Обращения к массивам в памяти при замене корня' noenhanced font ',14'
set xlabel 'Количество элементов (n)'
set ylabel 'Среднее число обращений к памяти на 1 операцию'
set key top left box opaque
set yrange [10:68]
plot 'replace_rand.dat'  using 1:8 with linespoints lw 2 pt 7 ps 1.2 lc rgb '#1f77b4' title 'Бинарная куча — всего (случ.)', \
     'replace_rand.dat'  using 1:9 with linespoints lw 2 pt 5 ps 1.2 lc rgb '#d62728' title 'Дерево турниров — всего (случ.)', \
     'replace_rand.dat'  using 1:4 with linespoints lw 2 dt 2 pt 6 ps 1.0 lc rgb '#2ca02c' title 'Бинарная куча — чтения (случ.)', \
     'replace_rand.dat'  using 1:5 with linespoints lw 2 dt 2 pt 4 ps 1.0 lc rgb '#ff7f0e' title 'Дерево турниров — чтения (случ.)', \
     'replace_rand.dat'  using 1:6 with linespoints lw 2 dt 3 pt 8 ps 1.0 lc rgb '#17becf' title 'Бинарная куча — записи (случ.)', \
     'replace_rand.dat'  using 1:7 with linespoints lw 2 dt 3 pt 10 ps 1.0 lc rgb '#9467bd' title 'Дерево турниров — записи (случ.)'

# 3. Время выполнения замены корня
set output 'time.png'
set title 'Среднее время одной операции замены корня' noenhanced font ',14'
set xlabel 'Количество элементов (n)'
set ylabel 'Время на 1 операцию, нс'
set key bottom right box opaque
set yrange [80:310]
plot 'replace_rand.dat'  using 1:10 with linespoints lw 2 pt 7 ps 1.2 lc rgb '#1f77b4' title 'Бинарная куча (случайный ключ)', \
     'replace_rand.dat'  using 1:11 with linespoints lw 2 pt 5 ps 1.2 lc rgb '#d62728' title 'Дерево турниров (случайный ключ)', \
     'replace_worst.dat' using 1:10 with linespoints lw 2 dt 2 pt 6 ps 1.2 lc rgb '#1f77b4' title 'Бинарная куча (худший случай)', \
     'replace_worst.dat' using 1:11 with linespoints lw 2 dt 2 pt 4 ps 1.2 lc rgb '#d62728' title 'Дерево турниров (худший случай)'

# 4. Потребляемая память
set output 'memory_bytes.png'
set title 'Занимаемая оперативная память структур данных' noenhanced font ',14'
set xlabel 'Количество элементов (n)'
set ylabel 'Объем памяти, КБ'
set key top left box opaque
set yrange [0:1700]
plot 'replace_rand.dat' using 1:($12/1024.0) with linespoints lw 2 pt 7 ps 1.2 lc rgb '#1f77b4' title 'Бинарная куча (keys[n])', \
     'replace_rand.dat' using 1:($13/1024.0) with linespoints lw 2 pt 5 ps 1.2 lc rgb '#d62728' title 'Дерево турниров (keys[n] + tree[n])'

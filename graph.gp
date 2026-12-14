set terminal pdfcairo
set output "graph.pdf"
set xrange [-10:10]
set grid
set xlabel "x"
set ylabel "y"
plot "graph.dat" using 1:2 with lines title "f(x)"

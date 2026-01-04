all : ready/report.pdf ready/app

ready :
	mkdir -p ready

code/app : code/main.c
	cd code && gcc -o app main.c

ready/app : ready code/app
	mv code/app ready/

ready/report.pdf : ready report/report.pdf
	cp report/report.pdf ready/report.pdf

report/report.pdf: report/report.tex report/lib.bib
	cd report && pdflatex report.tex
	cd report && biber report
	cd report && pdflatex report.tex
	cd report && pdflatex report.tex
	ls stuff/pdfcleaner.txt > /dev/null 2>/dev/null && stuff/pdfcleaner.txt report/report.pdf || echo "" > /dev/null

.PHONY : clean pdfcompress force

clean :
	rm -f report/*.aux report/*.bbl report/*.blg report/*.out report/*.toc report/*.log report/*.gz report/*.bcf report/*.xml || 1
	rm -rf ready 2>/dev/null 2>/dev/null || true
	rm code/app code/*.txt code/random_bits.bin 2>/dev/null || true

pdfcompress :
	which cleanpdf && find . -name "*.pdf" -exec cleanpdf {} \;

force :

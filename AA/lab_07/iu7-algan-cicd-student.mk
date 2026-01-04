all : ready/report.pdf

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
	rm -f  ready/* report/*.aux report/*.bbl report/*.blg report/*.out report/*.toc report/*.log report/*.gz report/*.bcf report/*.xml || ture
	rm -rf ready || true
	ninja clean -C code/apps/outdir || true
	ninja clean -C code/unit/outdir || true

pdfcompress :
	which cleanpdf && find . -name "*.pdf" -exec cleanpdf {} \;

force :

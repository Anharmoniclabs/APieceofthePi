.PHONY: paper check
paper:
	mkdir -p build
	pdflatex -no-shell-escape -halt-on-error -interaction=nonstopmode -output-directory=build main.tex
	pdflatex -no-shell-escape -halt-on-error -interaction=nonstopmode -output-directory=build main.tex
	cp build/main.pdf A-Piece-of-the-Pi.pdf
check:
	python3 -B validate.py

.PHONY: check-words
check-words:
	mkdir -p build
	$(CXX) -O2 -std=c++17 -Wall -Wextra pi/test_words.cpp -o build/test-words
	build/test-words

.PHONY: sources
sources:
	mkdir -p build
	pdflatex -no-shell-escape -halt-on-error -interaction=nonstopmode -output-directory=build sources.tex
	pdflatex -no-shell-escape -halt-on-error -interaction=nonstopmode -output-directory=build sources.tex
	cp build/sources.pdf A-Piece-of-the-Pi-Sources.pdf
